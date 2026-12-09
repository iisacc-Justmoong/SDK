#include "PresetManager.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

// The Python boundary converts owned values; it does not retain caller-owned catalogs.
namespace py = pybind11;
using namespace ii::preset;
PYBIND11_MODULE(iiPresetManager, m) {
    m.doc() = "Non-persistent pattern and custom-shape preset metadata";
    py::enum_<Kind>(m, "Kind").value("pattern", Kind::pattern).value("custom_shape", Kind::custom_shape)
        .value("brush", Kind::brush);
    py::enum_<CollisionPolicy>(m, "CollisionPolicy").value("reject", CollisionPolicy::reject).value("replace", CollisionPolicy::replace);
    py::enum_<Error>(m, "Error").value("none", Error::none).value("invalid_input", Error::invalid_input)
        .value("invalid_catalog", Error::invalid_catalog).value("id_conflict", Error::id_conflict)
        .value("name_conflict", Error::name_conflict).value("stale_version", Error::stale_version).value("overflow", Error::overflow);
    py::class_<Preset>(m, "Preset").def(py::init<>()).def_readwrite("id", &Preset::id)
        .def_readwrite("kind", &Preset::kind).def_readwrite("name", &Preset::name)
        .def_readwrite("category", &Preset::category).def_readwrite("version", &Preset::version)
        .def_readwrite("payload_ref", &Preset::payload_ref);
    py::class_<DefineRequest>(m, "DefineRequest").def(py::init<>()).def_readwrite("id", &DefineRequest::id)
        .def_readwrite("kind", &DefineRequest::kind).def_readwrite("name", &DefineRequest::name)
        .def_readwrite("category", &DefineRequest::category).def_readwrite("payload_ref", &DefineRequest::payload_ref)
        .def_readwrite("policy", &DefineRequest::policy).def_readwrite("replace_id", &DefineRequest::replace_id)
        .def_readwrite("expected_version", &DefineRequest::expected_version);
    py::class_<UpdateRequest>(m, "UpdateRequest").def(py::init<>()).def_readwrite("id", &UpdateRequest::id)
        .def_readwrite("expected_version", &UpdateRequest::expected_version).def_readwrite("name", &UpdateRequest::name)
        .def_readwrite("category", &UpdateRequest::category).def_readwrite("payload_ref", &UpdateRequest::payload_ref);
    py::class_<Result>(m, "Result").def_readonly("error", &Result::error).def_readonly("message", &Result::message)
        .def_readonly("catalog", &Result::catalog).def_readonly("preset", &Result::preset).def_readonly("replaced", &Result::replaced);
    m.def("define", &define, py::arg("catalog"), py::arg("request"));
    m.def("update", &update, py::arg("catalog"), py::arg("request"));
}
