#include "WhisperBackend.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;
using namespace iiSpeechRecognition;
// The application chooses this separate backend and its execution environment.
PYBIND11_MODULE(iiWhisperBackend, module) {
    py::module_::import("iiSpeechRecognition");
    py::class_<WhisperCancellation>(module, "WhisperCancellation").def(py::init<>());
    py::class_<WhisperOptions>(module, "WhisperOptions").def(py::init<>())
        .def_readwrite("threads", &WhisperOptions::threads).def_readwrite("use_gpu", &WhisperOptions::use_gpu);
    module.def("request_cancel", &request_cancel);
    module.def("recognize", [](const Job& job, const py::bytes& model_bytes,
                                const WhisperOptions& options, const WhisperCancellation& cancellation) {
        char* data = nullptr;
        Py_ssize_t size = 0;
        if (PyBytes_AsStringAndSize(model_bytes.ptr(), &data, &size) != 0)
            throw py::error_already_set();
        const auto* first = reinterpret_cast<const std::uint8_t*>(data);
        std::vector<std::uint8_t> model(first, first + size);
        py::gil_scoped_release release;
        return recognize_whisper(job, std::move(model), options, cancellation);
    });
}
