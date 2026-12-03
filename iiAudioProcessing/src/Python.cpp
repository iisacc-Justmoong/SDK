#include "AudioProcessing.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

namespace py = pybind11;
using namespace iiAudioProcessing;

// Python owns copied value types; processing calls never retain Python buffers.
PYBIND11_MODULE(iiAudioProcessing, module) {
    module.doc() = "PCM mixdown and peak normalization";
    py::class_<Clip>(module, "Clip")
        .def(py::init<>())
        .def_readwrite("samples", &Clip::samples)
        .def_readwrite("start_frame", &Clip::start_frame)
        .def_readwrite("gain", &Clip::gain)
        .def_readwrite("fade_in_frames", &Clip::fade_in_frames)
        .def_readwrite("fade_out_frames", &Clip::fade_out_frames);
    py::class_<MixRequest>(module, "MixRequest")
        .def(py::init<>())
        .def_readwrite("frames", &MixRequest::frames)
        .def_readwrite("channels", &MixRequest::channels)
        .def_readwrite("clips", &MixRequest::clips);
    py::class_<MixResult>(module, "MixResult")
        .def_readonly("frames", &MixResult::frames)
        .def_readonly("channels", &MixResult::channels)
        .def_readonly("samples", &MixResult::samples);
    py::class_<NormalizationResult>(module, "NormalizationResult")
        .def_readonly("samples", &NormalizationResult::samples)
        .def_readonly("gain", &NormalizationResult::gain)
        .def_readonly("input_peak", &NormalizationResult::input_peak)
        .def_readonly("output_peak", &NormalizationResult::output_peak);
    module.def("mix", &mix, py::arg("request"));
    module.def("normalize_peak", &normalize_peak, py::arg("samples"), py::arg("target_peak"));
}
