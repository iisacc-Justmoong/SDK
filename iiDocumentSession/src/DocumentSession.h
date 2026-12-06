#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ii::document {
// A host-owned document's identity and session metadata. Empty path means untitled.
struct Document { std::string id, path; bool dirty = false; std::uint64_t revision = 0; };
// The one operation performed by a request.
enum class Operation { open, activate, mark_dirty, snapshot, close, close_all, close_others, decide, complete, save_copy, revert, restore_recent, mark_saved };
// Decisions are provided by the host after a prompt; discard confirms revert.
enum class Decision { save, discard, cancel };
// External effect outcomes must reflect the actual write or atomic reload.
enum class Outcome { success, failure, cancelled };
// A pending effect directs the host; it does not execute I/O or hold callbacks.
enum class EffectKind { none, decide_close, decide_revert, save, save_copy, revert };
// Completed is distinct from cancellation and failure; stale tokens cannot advance work.
enum class Status { ok, pending, completed, cancelled, failed, invalid, not_found, duplicate, busy, stale, changed };
// Opaque effect token and inputs. The host retains ownership of actual document data.
struct Effect { EffectKind kind = EffectKind::none; std::uint64_t token = 0; std::string document_id, path; std::uint64_t revision = 0; };
// Value input. For successful untitled saves path supplies the newly chosen
// destination. mark_saved uses path and document.revision as the saved path
// and expected session revision reported by the host after successful I/O.
struct Request {
    Operation operation = Operation::snapshot;
    Document document;
    std::string id, path;
    std::vector<std::string> recent;
    Decision decision = Decision::cancel;
    Outcome outcome = Outcome::cancelled;
    std::uint64_t token = 0;
};
// Snapshot plus effects and document IDs closed by this call, in closure order.
struct Result {
    Status status = Status::ok;
    std::vector<Document> documents;
    std::string active;
    std::vector<std::string> recent, closed;
    Effect effect;
};
// Session owns metadata only. The host serializes calls and reports every edit.
class Session final {
public:
    // recent_limit bounds host-supplied and subsequently recorded recent paths.
    explicit Session(std::size_t recent_limit = 20) : recent_limit_(recent_limit) {}
    // Applies one transition; no external object is called and no I/O is performed.
    [[nodiscard]] Result execute(const Request& request);
private:
    std::vector<Document> documents_;
    std::string active_;
    std::vector<std::string> recent_;
    std::size_t recent_limit_;
    Effect pending_;
    std::uint64_t next_token_ = 0, pending_revision_ = 0;
    std::vector<std::string> close_queue_;
    std::size_t close_index_ = 0;
};
}
