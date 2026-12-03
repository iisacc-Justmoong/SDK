#include <iiTimelineRender>
#include <iiSharedCanvasNative.h>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace canvas = iiSharedCanvas;
namespace render = iiTimelineRender;
namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
}
int main() {
    // This separate application combines the SDKs; the render module does not
    // depend on the canvas model, renderer or any file provider.
    canvas::TimelineSequence sequence;
    sequence.id = "sequence";
    sequence.timeBase = {1, 24};
    sequence.editingFrameRate = {24, 1};
    sequence.workArea = canvas::TimelineTickRange{0, 4};
    require(sequence.timeBase.numerator == 1 && sequence.timeBase.denominator == 24 &&
            sequence.editingFrameRate.numerator == 24 && sequence.editingFrameRate.denominator == 1,
            "this consumer fixture requires one tick per frame");

    canvas::Document first;
    first.extent = {2, 1}; first.timeline = {{24, 1}, 4};
    first.assets.emplace_back(canvas::RasterAsset{"red", makeRasterLayer(2,1,0xffff0000U)});
    first.assets.emplace_back(canvas::RasterAsset{"green", makeRasterLayer(2,1,0xff00ff00U)});
    canvas::DynamicBitmapLayer layer;
    layer.properties.id = "art"; layer.properties.name = "art";
    layer.content = canvas::KeyframedSource{{0,2}};
    first.layers.emplace_back(layer);
    first.frames = {{0,{{"art","red"}}}, {2,{{"art","green"}}}};
    auto second = first;
    std::get<canvas::RasterAsset>(second.assets[1]).pixels.pixels.assign(2, 0xff0000ffU);

    const auto area = *sequence.workArea;
    render::RenderRequest request{"job-a", sequence.id, "revision-a", "default",
                                  {area.start, area.start + area.duration}, {}, {}};
    render::Cache cache;
    std::map<std::string, std::vector<std::uint32_t>> derived;
    auto work = render::plan(cache, request);
    std::vector<render::FrameArtifact> fresh;
    for (auto frame : work.frames_to_render) {
        auto image = canvas::renderFrame(first, static_cast<canvas::FrameIndex>(frame));
        require(image.ok(), "first revision frame failed");
        auto token = "a-" + std::to_string(frame);
        derived.emplace(token, image.pixels.pixels);
        fresh.push_back({frame,token});
    }
    require(fresh.size() == 4 && derived.at("a-0")[0] == 0xffff0000U &&
            derived.at("a-2")[0] == 0xff00ff00U, "work area pixels");
    cache = render::complete(cache, work, fresh);

    request.job="job-b"; request.revision="revision-b"; request.parent_revision="revision-a";
    request.changed_ranges=std::vector<render::FrameRange>{{2,4}};
    work = render::plan(cache, request);
    require(work.frames_to_render == std::vector<std::int64_t>({2,3}) && work.reused.size()==2,
            "only changed frames must be rendered again");
    fresh.clear();
    for (auto frame : work.frames_to_render) {
        auto image = canvas::renderFrame(second, static_cast<canvas::FrameIndex>(frame));
        require(image.ok(), "second revision frame failed");
        auto token = "b-" + std::to_string(frame);
        derived.emplace(token, image.pixels.pixels);
        fresh.push_back({frame,token});
    }
    cache=render::complete(cache, work, fresh);
    require(derived.at("b-2")[0] == 0xff0000ffU && derived.at("a-2")[0] == 0xff00ff00U,
            "new pixels and old derived output are distinct");
    const auto obsolete = render::invalidate(cache, {sequence.id, "revision-a", "default", {}});
    require(obsolete.discard.size()==2, "only unshared revision-a artifacts may be deleted");
    for (const auto& token : obsolete.discard) derived.erase(token);
    require(derived.contains("a-0") && derived.contains("a-1"), "shared results must survive");
    require(canvas::renderFrame(first, 2).pixels.pixels[0] == 0xff00ff00U,
            "the original document must be unchanged");
}
