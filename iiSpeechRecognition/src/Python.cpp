#include "SpeechRecognition.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;
using namespace iiSpeechRecognition;
// Python values copy PCM and transcript data; no backend object is retained.
PYBIND11_MODULE(iiSpeechRecognition, module) {
    py::class_<Audio>(module, "Audio").def(py::init<>())
        .def_readwrite("sample_rate", &Audio::sample_rate).def_readwrite("channels", &Audio::channels)
        .def_readwrite("samples", &Audio::samples);
    py::class_<Request>(module, "Request").def(py::init<>())
        .def_readwrite("job", &Request::job).def_readwrite("backend", &Request::backend)
        .def_readwrite("language", &Request::language).def_readwrite("audio", &Request::audio);
    py::class_<Segment>(module, "Segment").def(py::init<>()).def(py::init<double,double,std::string>())
        .def_readwrite("start", &Segment::start).def_readwrite("end", &Segment::end).def_readwrite("text", &Segment::text);
    py::enum_<Status>(module, "Status").value("pending", Status::pending).value("completed", Status::completed)
        .value("failed", Status::failed).value("cancelled", Status::cancelled);
    py::class_<Job>(module, "Job").def_readonly("request", &Job::request).def_readonly("status", &Job::status)
        .def_readonly("segments", &Job::segments).def_readonly("error", &Job::error);
    py::class_<BackendResponse>(module, "BackendResponse").def(py::init<>())
        .def_readwrite("job", &BackendResponse::job).def_readwrite("backend", &BackendResponse::backend)
        .def_readwrite("success", &BackendResponse::success).def_readwrite("time_aligned", &BackendResponse::time_aligned)
        .def_readwrite("segments", &BackendResponse::segments).def_readwrite("error", &BackendResponse::error);
    module.def("start", &start); module.def("finish", &finish); module.def("cancel", &cancel);
}
