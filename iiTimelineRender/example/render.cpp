#include <iiTimelineRender>
#include <iostream>
int main() {
    using namespace iiTimelineRender;
    Cache cache;
    RenderRequest request{"example-job", "document", "revision-1", "profile", {0, 3}, {}, {}};
    const auto work = plan(cache, request);
    std::vector<FrameArtifact> outputs;
    // The application calls its renderer here and owns the derived storage.
    for (auto frame : work.frames_to_render) outputs.push_back({frame, "frame-" + std::to_string(frame)});
    cache = complete(cache, work, outputs);
    std::cout << cache.entries.size() << " frames registered\n";
}
