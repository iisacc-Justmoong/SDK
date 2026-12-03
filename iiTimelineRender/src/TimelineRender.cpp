#include "TimelineRender.h"

#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace iiTimelineRender {
namespace {
using Key = std::tuple<std::string, std::string, std::string, std::int64_t>;
using Identity = std::tuple<std::string, std::string, std::int64_t>;

void require_id(const std::string& id) {
    if (id.empty()) throw std::invalid_argument("identifier must not be empty");
}
void require_range(const FrameRange& range) {
    if (range.begin < 0 || range.end <= range.begin)
        throw std::invalid_argument("frame range must be nonempty and nonnegative");
}
void validate_cache(const Cache& cache) {
    std::set<Key> keys;
    std::map<std::string, Identity> identities;
    for (const auto& entry : cache.entries) {
        require_id(entry.document); require_id(entry.revision); require_id(entry.profile); require_id(entry.artifact);
        if (entry.frame < 0 || !keys.emplace(entry.document, entry.revision, entry.profile, entry.frame).second)
            throw std::invalid_argument("invalid or duplicate cache entry");
        const auto identity = Identity{entry.document, entry.profile, entry.frame};
        auto [it, inserted] = identities.emplace(entry.artifact, identity);
        if (!inserted && it->second != identity)
            throw std::invalid_argument("derived token identifies different frames");
    }
}
void validate_request(const RenderRequest& request) {
    require_id(request.job); require_id(request.document); require_id(request.revision); require_id(request.profile);
    require_range(request.range);
    if (request.parent_revision) {
        require_id(*request.parent_revision);
        if (*request.parent_revision == request.revision) throw std::invalid_argument("parent equals revision");
    }
    if (request.changed_ranges) {
        if (!request.parent_revision) throw std::invalid_argument("changed ranges need a parent revision");
        for (const auto& range : *request.changed_ranges) require_range(range);
    }
}
void next_generation(Cache& cache) {
    if (cache.generation == std::numeric_limits<std::uint64_t>::max())
        throw std::overflow_error("cache generation exhausted");
    ++cache.generation;
}
std::set<std::string> live_artifacts(const Cache& cache) {
    std::set<std::string> live;
    for (const auto& entry : cache.entries) live.insert(entry.artifact);
    return live;
}
void validate_produced(const Cache& cache, const RenderPlan& work,
                       const std::vector<FrameArtifact>& produced, bool complete_set) {
    std::set<std::int64_t> frames;
    std::set<std::string> tokens;
    const auto live = live_artifacts(cache);
    const std::set<std::int64_t> expected(work.frames_to_render.begin(), work.frames_to_render.end());
    for (const auto& item : produced) {
        require_id(item.artifact);
        if (!expected.contains(item.frame) || !frames.insert(item.frame).second ||
            !tokens.insert(item.artifact).second || live.contains(item.artifact))
            throw std::invalid_argument("unexpected frame or non-unique derived token");
    }
    if (complete_set && frames != expected) throw std::invalid_argument("incomplete render result");
}
}

RenderPlan plan(const Cache& cache, const RenderRequest& request) {
    validate_cache(cache);
    validate_request(request);
    std::map<std::int64_t, std::string> current, parent;
    for (const auto& entry : cache.entries) {
        if (entry.document != request.document || entry.profile != request.profile) continue;
        if (entry.revision == request.revision) current.emplace(entry.frame, entry.artifact);
        if (request.parent_revision && entry.revision == *request.parent_revision)
            parent.emplace(entry.frame, entry.artifact);
    }
    std::vector<FrameRange> changes = request.changed_ranges.value_or(std::vector<FrameRange>{});
    std::sort(changes.begin(), changes.end(), [](auto a, auto b) {
        return std::tie(a.begin, a.end) < std::tie(b.begin, b.end);
    });
    std::vector<FrameRange> merged;
    for (const auto range : changes) {
        if (!merged.empty() && range.begin <= merged.back().end)
            merged.back().end = std::max(merged.back().end, range.end);
        else merged.push_back(range);
    }
    RenderPlan output{request, cache.generation, {}, {}, false};
    std::size_t change_index = 0;
    for (auto frame = request.range.begin; frame < request.range.end; ++frame) {
        while (change_index < merged.size() && merged[change_index].end <= frame) ++change_index;
        const bool changed = change_index < merged.size() && merged[change_index].begin <= frame;
        if (auto it = current.find(frame); it != current.end()) {
            output.reused.push_back({frame, it->second});
        } else if (request.parent_revision && request.changed_ranges && !changed && parent.contains(frame)) {
            output.reused.push_back({frame, parent.at(frame)});
        } else {
            output.frames_to_render.push_back(frame);
        }
    }
    return output;
}

Cache complete(const Cache& cache, const RenderPlan& work, const std::vector<FrameArtifact>& produced) {
    if (work.cancelled) throw std::invalid_argument("cancelled work cannot be completed");
    if (cache.generation != work.cache_generation || plan(cache, work.request) != work)
        throw std::invalid_argument("stale or altered render plan");
    validate_produced(cache, work, produced, true);
    Cache output = cache;
    // Reuse can already have a reference at this revision. Add only missing ones.
    std::set<std::int64_t> existing;
    for (const auto& entry : cache.entries)
        if (entry.document == work.request.document && entry.revision == work.request.revision && entry.profile == work.request.profile)
            existing.insert(entry.frame);
    auto add = [&](const FrameArtifact& item) {
        output.entries.push_back({work.request.document, work.request.revision, work.request.profile, item.frame, item.artifact});
    };
    for (const auto& item : work.reused) if (!existing.contains(item.frame)) add(item);
    for (const auto& item : produced) add(item);
    next_generation(output);
    return output;
}

CancelResult cancel(const Cache& cache, const RenderPlan& work, const std::vector<FrameArtifact>& produced) {
    validate_cache(cache);
    validate_request(work.request);
    if (work.cache_generation == cache.generation) {
        auto active = work;
        active.cancelled = false;
        if (active != plan(cache, work.request)) throw std::invalid_argument("altered render plan");
    }
    validate_produced(cache, work, produced, false);
    CancelResult output{cache, work, {}};
    if (!work.cancelled && work.cache_generation == cache.generation) {
        // The caller adopts this snapshot, making all older copies of the
        // active plan stale even if an external renderer finishes later.
        next_generation(output.cache);
        output.plan.cache_generation = output.cache.generation;
    }
    output.plan.cancelled = true;
    for (const auto& item : produced) output.discard.push_back(item.artifact);
    return output;
}

InvalidationResult invalidate(const Cache& cache, const InvalidationRequest& request) {
    validate_cache(cache);
    require_id(request.document);
    if (request.revision) require_id(*request.revision);
    if (request.profile) require_id(*request.profile);
    if (request.range) require_range(*request.range);
    InvalidationResult output{cache, {}};
    output.cache.entries.clear();
    std::vector<std::string> removed;
    for (const auto& entry : cache.entries) {
        const bool matches = entry.document == request.document &&
            (!request.revision || entry.revision == *request.revision) &&
            (!request.profile || entry.profile == *request.profile) &&
            (!request.range || (entry.frame >= request.range->begin && entry.frame < request.range->end));
        if (matches) removed.push_back(entry.artifact);
        else output.cache.entries.push_back(entry);
    }
    if (!removed.empty()) next_generation(output.cache);
    const auto live = live_artifacts(output.cache);
    std::set<std::string> emitted;
    for (const auto& token : removed)
        if (!live.contains(token) && emitted.insert(token).second) output.discard.push_back(token);
    return output;
}

InvalidationResult clear(const Cache& cache) {
    validate_cache(cache);
    InvalidationResult output{cache, {}};
    std::set<std::string> emitted;
    for (const auto& entry : cache.entries)
        if (emitted.insert(entry.artifact).second) output.discard.push_back(entry.artifact);
    output.cache.entries.clear();
    if (!cache.entries.empty()) next_generation(output.cache);
    return output;
}
}
