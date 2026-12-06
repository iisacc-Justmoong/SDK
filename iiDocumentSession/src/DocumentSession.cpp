#include "DocumentSession.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace ii::document {
Result Session::execute(const Request& request) {
    Result result;
    // Each response carries an owned snapshot; the host decides how to observe it.
    auto finish = [&](Status status) {
        result.status = status;
        result.documents = documents_;
        result.active = active_;
        result.recent = recent_;
        result.effect = pending_;
        return result;
    };
    auto find_document = [&](const std::string& id) {
        return std::ranges::find(documents_, id, &Document::id);
    };
    auto remember = [&](const std::string& path) {
        if (path.empty() || recent_limit_ == 0) return;
        std::erase(recent_, path);
        recent_.insert(recent_.begin(), path);
        if (recent_.size() > recent_limit_) recent_.resize(recent_limit_);
    };
    auto cancel_work = [&] {
        pending_ = {};
        close_queue_.clear();
        close_index_ = 0;
    };
    auto issue = [&](EffectKind kind, const Document& document, std::string path) {
        // Zero is reserved for no effect. Exhaustion fails closed rather than reusing a token.
        if (next_token_ == std::numeric_limits<std::uint64_t>::max()) return false;
        pending_ = {kind, ++next_token_, document.id, std::move(path), document.revision};
        pending_revision_ = document.revision;
        return true;
    };
    auto close_document = [&](const std::string& id) {
        const auto document = find_document(id);
        if (document == documents_.end()) return;
        result.closed.push_back(id);
        documents_.erase(document);
        if (active_ == id) active_ = documents_.empty() ? std::string{} : documents_.back().id;
    };
    // The queue is fixed when closing begins; each transition reports closed IDs exactly once.
    auto advance_close = [&]() {
        pending_ = {};
        while (close_index_ < close_queue_.size()) {
            const auto document = find_document(close_queue_[close_index_]);
            if (document == documents_.end()) { cancel_work(); return Status::invalid; }
            if (document->dirty) {
                if (!issue(EffectKind::decide_close, *document, document->path)) { cancel_work(); return Status::invalid; }
                return Status::pending;
            }
            const auto id = document->id;
            close_document(id);
            ++close_index_;
        }
        cancel_work();
        return Status::completed;
    };

    if (request.operation == Operation::snapshot) return finish(Status::ok);
    if (request.operation == Operation::mark_dirty) {
        const auto document = find_document(request.id);
        if (document == documents_.end()) return finish(Status::not_found);
        if (document->revision == std::numeric_limits<std::uint64_t>::max()) return finish(Status::invalid);
        document->dirty = request.document.dirty;
        ++document->revision;
        return finish(Status::ok);
    }
    const bool response = request.operation == Operation::decide || request.operation == Operation::complete;
    if (response && (pending_.kind == EffectKind::none || request.token != pending_.token)) return finish(Status::stale);
    if (!response && pending_.kind != EffectKind::none) return finish(Status::busy);

    switch (request.operation) {
    case Operation::open: {
        if (request.document.id.empty()) return finish(Status::invalid);
        if (find_document(request.document.id) != documents_.end()) return finish(Status::duplicate);
        documents_.push_back(request.document);
        active_ = request.document.id;
        remember(request.document.path);
        return finish(Status::ok);
    }
    case Operation::activate:
        if (find_document(request.id) == documents_.end()) return finish(Status::not_found);
        active_ = request.id;
        return finish(Status::ok);
    case Operation::restore_recent:
        recent_.clear();
        for (const auto& path : request.recent) {
            if (path.empty() || std::ranges::find(recent_, path) != recent_.end()) continue;
            if (recent_.size() == recent_limit_) break;
            recent_.push_back(path);
        }
        return finish(Status::ok);
    case Operation::mark_saved: {
        const auto document = find_document(request.id);
        if (document == documents_.end()) return finish(Status::not_found);
        if (request.path.empty()) return finish(Status::invalid);
        if (document->revision != request.document.revision) return finish(Status::changed);
        if (std::ranges::any_of(documents_, [&](const Document& other) {
                return other.id != request.id && other.path == request.path;
            })) return finish(Status::duplicate);

        // Construct the complete next state and response before committing.
        // Allocation failure therefore cannot publish only the source path,
        // dirty flag or recent-list update. The host owns actual file I/O.
        auto next_documents = documents_;
        auto next_recent = recent_;
        auto next = std::ranges::find(next_documents, request.id, &Document::id);
        next->path = request.path;
        next->dirty = false;
        if (recent_limit_) {
            std::erase(next_recent, request.path);
            next_recent.insert(next_recent.begin(), request.path);
            if (next_recent.size() > recent_limit_) next_recent.resize(recent_limit_);
        }
        result.status = Status::completed;
        result.documents = next_documents;
        result.active = active_;
        result.recent = next_recent;
        result.effect = pending_;
        documents_.swap(next_documents);
        recent_.swap(next_recent);
        return result;
    }
    case Operation::close:
        if (find_document(request.id) == documents_.end()) return finish(Status::not_found);
        close_queue_ = {request.id};
        close_index_ = 0;
        return finish(advance_close());
    case Operation::close_all:
    case Operation::close_others:
        if (request.operation == Operation::close_others && active_.empty()) return finish(Status::invalid);
        close_queue_.clear();
        for (const auto& document : documents_)
            if (request.operation == Operation::close_all || document.id != active_) close_queue_.push_back(document.id);
        close_index_ = 0;
        return finish(advance_close());
    case Operation::save_copy: {
        const auto document = find_document(request.id);
        if (document == documents_.end()) return finish(Status::not_found);
        if (request.path.empty() || request.path == document->path) return finish(Status::invalid);
        if (!issue(EffectKind::save_copy, *document, request.path)) return finish(Status::invalid);
        return finish(Status::pending);
    }
    case Operation::revert: {
        const auto document = find_document(request.id);
        if (document == documents_.end()) return finish(Status::not_found);
        if (document->path.empty()) return finish(Status::invalid);
        if (!issue(document->dirty ? EffectKind::decide_revert : EffectKind::revert, *document, document->path))
            return finish(Status::invalid);
        return finish(Status::pending);
    }
    case Operation::decide: {
        const auto kind = pending_.kind;
        if (kind != EffectKind::decide_close && kind != EffectKind::decide_revert) return finish(Status::invalid);
        if (request.decision != Decision::save && request.decision != Decision::discard && request.decision != Decision::cancel)
            return finish(Status::invalid);
        if (request.decision == Decision::cancel) { cancel_work(); return finish(Status::cancelled); }
        if (kind == EffectKind::decide_revert && request.decision != Decision::discard) return finish(Status::invalid);
        const auto document = find_document(pending_.document_id);
        if (document == documents_.end()) { cancel_work(); return finish(Status::invalid); }
        if (request.decision == Decision::discard && document->revision != pending_revision_) { cancel_work(); return finish(Status::changed); }
        if (kind == EffectKind::decide_close && request.decision == Decision::discard) {
            const auto id = document->id;
            close_document(id);
            ++close_index_;
            return finish(advance_close());
        }
        const auto new_kind = kind == EffectKind::decide_revert ? EffectKind::revert : EffectKind::save;
        const auto path = document->path;
        if (!issue(new_kind, *document, path)) { cancel_work(); return finish(Status::invalid); }
        return finish(Status::pending);
    }
    case Operation::complete: {
        const auto kind = pending_.kind;
        if (kind != EffectKind::save && kind != EffectKind::save_copy && kind != EffectKind::revert) return finish(Status::invalid);
        if (request.outcome != Outcome::success && request.outcome != Outcome::failure && request.outcome != Outcome::cancelled)
            return finish(Status::invalid);
        const auto document = find_document(pending_.document_id);
        if (document == documents_.end()) { cancel_work(); return finish(Status::invalid); }
        if (request.outcome != Outcome::success) {
            const auto status = request.outcome == Outcome::cancelled ? Status::cancelled : Status::failed;
            cancel_work();
            return finish(status);
        }
        if (document->revision != pending_revision_) { cancel_work(); return finish(Status::changed); }
        if (kind == EffectKind::save) {
            const auto path = request.path.empty() ? document->path : request.path;
            if (path.empty()) return finish(Status::invalid);
            document->path = path;
            document->dirty = false;
            remember(path);
            const auto id = document->id;
            close_document(id);
            ++close_index_;
            return finish(advance_close());
        }
        if (kind == EffectKind::revert) document->dirty = false;
        cancel_work();
        return finish(Status::completed);
    }
    case Operation::snapshot:
    case Operation::mark_dirty:
        break;
    }
    return finish(Status::invalid);
}
}
