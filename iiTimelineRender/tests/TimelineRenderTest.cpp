#include <iiTimelineRender>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>
using namespace iiTimelineRender;
namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
template<class F> void rejects(F f) { bool failed = false; try { f(); } catch (const std::exception&) { failed = true; } require(failed, "expected rejection"); }
bool has(const std::vector<std::string>& xs, const std::string& x) { return std::find(xs.begin(), xs.end(), x) != xs.end(); }
}
int main() {
    Cache cache;
    RenderRequest first{"job-1", "document-1", "revision-a", "profile", {5,10}, {}, {}};
    auto p1 = plan(cache, first);
    require(p1.frames_to_render == std::vector<std::int64_t>({5,6,7,8,9}) && p1.reused.empty(), "initial range");
    auto stale = p1;
    rejects([&] { complete(cache, p1, {{5,"a5"}}); });
    require(cache.entries.empty(), "failed commit cannot modify cache");
    cache = complete(cache, p1, {{5,"a5"},{6,"a6"},{7,"a7"},{8,"a8"},{9,"a9"}});
    rejects([&] { complete(cache, stale, {{5,"x5"},{6,"x6"},{7,"x7"},{8,"x8"},{9,"x9"}}); });
    auto selection = first;
    selection.job = "selection";
    selection.range = {6,8};
    auto selected = plan(cache, selection);
    require(selected.frames_to_render.empty() && selected.reused == std::vector<FrameArtifact>({{6,"a6"},{7,"a7"}}),
            "selection must reuse only its requested frames");

    RenderRequest second{"job-2", "document-1", "revision-b", "profile", {5,10}, "revision-a", std::vector<FrameRange>{{7,9}}};
    auto p2 = plan(cache, second);
    require(p2.frames_to_render == std::vector<std::int64_t>({7,8}), "only revised frames");
    require(p2.reused == std::vector<FrameArtifact>({{5,"a5"},{6,"a6"},{9,"a9"}}), "unchanged reuse");
    rejects([&] { complete(cache, p2, {{7,"a5"},{8,"b8"}}); });
    rejects([&] { complete(cache, p2, {{7,"b7"},{7,"b8"}}); });
    auto cancelled = cancel(cache, p2, {{7,"temporary"}});
    require(cancelled.plan.cancelled && cancelled.discard == std::vector<std::string>({"temporary"}), "cancel and discard");
    require(cancelled.cache.generation > cache.generation, "cancel must invalidate earlier plan copies");
    cache = cancelled.cache;
    rejects([&] { complete(cache, p2, {{7,"b7"},{8,"b8"}}); });
    rejects([&] { complete(cache, cancelled.plan, {{7,"b7"},{8,"b8"}}); });
    require(cancel(cache, cancelled.plan, {{8,"late"}}).discard == std::vector<std::string>({"late"}), "late cleanup");
    rejects([&] { cancel(cache, p2, {{7,"a5"}}); });
    second.job = "job-3";
    p2 = plan(cache, second);
    cache = complete(cache, p2, {{7,"b7"},{8,"b8"}});

    auto inv = invalidate(cache, {"document-1", "revision-a", "profile", FrameRange{5,10}});
    require(inv.discard.size() == 2 && has(inv.discard,"a7") && has(inv.discard,"a8"), "only unshared outputs discarded");
    auto cleared = clear(inv.cache);
    require(cleared.cache.entries.empty() && cleared.discard.size() == 5, "clear all derived outputs");
    require(has(cleared.discard,"a5") && has(cleared.discard,"b7"), "shared output retained until final reference");

    second.changed_ranges.reset();
    require(plan(cache, second).frames_to_render.empty(), "current revision reused without change list");
    second.revision = "revision-c";
    require(plan(cache, second).frames_to_render.size() == 5, "unknown changes cannot reuse parent");
    second.profile = "different-profile";
    second.changed_ranges = std::vector<FrameRange>{};
    require(plan(cache, second).frames_to_render.size() == 5, "profiles isolated");
    second.range = {2,2};
    rejects([&] { plan(cache, second); });
    rejects([&] { invalidate(cache, {"", {}, {}, {}}); });
}
