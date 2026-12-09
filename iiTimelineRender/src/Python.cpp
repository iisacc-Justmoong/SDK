#include "TimelineRender.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;
using namespace iiTimelineRender;
// All exposed values are owned copies; callers control cache/job serialization.
PYBIND11_MODULE(iiTimelineRender, module) {
    py::class_<FrameRange>(module, "FrameRange").def(py::init<>()).def(py::init<std::int64_t,std::int64_t>())
        .def_readwrite("begin", &FrameRange::begin).def_readwrite("end", &FrameRange::end);
    py::class_<FrameArtifact>(module, "FrameArtifact").def(py::init<>()).def(py::init<std::int64_t,std::string>())
        .def_readwrite("frame", &FrameArtifact::frame).def_readwrite("artifact", &FrameArtifact::artifact);
    py::class_<CacheEntry>(module, "CacheEntry").def(py::init<>())
        .def_readwrite("document", &CacheEntry::document).def_readwrite("revision", &CacheEntry::revision)
        .def_readwrite("profile", &CacheEntry::profile).def_readwrite("frame", &CacheEntry::frame)
        .def_readwrite("artifact", &CacheEntry::artifact);
    py::class_<Cache>(module, "Cache").def(py::init<>())
        .def_readwrite("generation", &Cache::generation).def_readwrite("entries", &Cache::entries);
    py::class_<RenderRequest>(module, "RenderRequest").def(py::init<>())
        .def_readwrite("job", &RenderRequest::job).def_readwrite("document", &RenderRequest::document)
        .def_readwrite("revision", &RenderRequest::revision).def_readwrite("profile", &RenderRequest::profile)
        .def_readwrite("range", &RenderRequest::range).def_readwrite("parent_revision", &RenderRequest::parent_revision)
        .def_readwrite("changed_ranges", &RenderRequest::changed_ranges);
    py::class_<RenderPlan>(module, "RenderPlan")
        .def_readonly("request", &RenderPlan::request).def_readonly("cache_generation", &RenderPlan::cache_generation)
        .def_readonly("reused", &RenderPlan::reused).def_readonly("frames_to_render", &RenderPlan::frames_to_render)
        .def_readonly("cancelled", &RenderPlan::cancelled);
    py::class_<CancelResult>(module, "CancelResult")
        .def_readonly("cache", &CancelResult::cache).def_readonly("plan", &CancelResult::plan)
        .def_readonly("discard", &CancelResult::discard);
    py::class_<InvalidationRequest>(module, "InvalidationRequest").def(py::init<>())
        .def_readwrite("document", &InvalidationRequest::document).def_readwrite("revision", &InvalidationRequest::revision)
        .def_readwrite("profile", &InvalidationRequest::profile).def_readwrite("range", &InvalidationRequest::range);
    py::class_<InvalidationResult>(module, "InvalidationResult")
        .def_readonly("cache", &InvalidationResult::cache).def_readonly("discard", &InvalidationResult::discard);
    module.def("plan", &plan); module.def("complete", &complete); module.def("cancel", &cancel);
    module.def("invalidate", &invalidate); module.def("clear", &clear);
}
