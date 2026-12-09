#include "DocumentVariables.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

// The bridge converts value snapshots; it never retains or edits host document objects.
namespace py = pybind11;
using namespace ii::variables;
PYBIND11_MODULE(iiDocumentVariables, m) {
    m.doc() = "Validate one dataset and propose document assignments";
    py::enum_<Type>(m, "Type").value("text", Type::text).value("visibility", Type::visibility).value("image_reference", Type::image_reference);
    py::enum_<MissingPolicy>(m, "MissingPolicy").value("reject", MissingPolicy::reject).value("keep_existing", MissingPolicy::keep_existing);
    py::enum_<DuplicatePolicy>(m, "DuplicatePolicy").value("reject", DuplicatePolicy::reject).value("first", DuplicatePolicy::first).value("last", DuplicatePolicy::last);
    py::enum_<Error>(m, "Error").value("none", Error::none).value("invalid_input", Error::invalid_input)
        .value("duplicate_definition", Error::duplicate_definition).value("duplicate_target", Error::duplicate_target)
        .value("duplicate_value", Error::duplicate_value).value("unknown_variable", Error::unknown_variable)
        .value("type_mismatch", Error::type_mismatch).value("missing_value", Error::missing_value);
    py::class_<ImageReference>(m, "ImageReference").def(py::init<>()).def_readwrite("id", &ImageReference::id);
    py::class_<Definition>(m, "Definition").def(py::init<>()).def_readwrite("name", &Definition::name).def_readwrite("type", &Definition::type);
    py::class_<Binding>(m, "Binding").def(py::init<>()).def_readwrite("variable", &Binding::variable).def_readwrite("target", &Binding::target);
    py::class_<Entry>(m, "Entry").def(py::init<>()).def_readwrite("variable", &Entry::variable).def_readwrite("value", &Entry::value);
    py::class_<Request>(m, "Request").def(py::init<>()).def_readwrite("revision", &Request::revision)
        .def_readwrite("definitions", &Request::definitions).def_readwrite("bindings", &Request::bindings)
        .def_readwrite("values", &Request::values).def_readwrite("missing", &Request::missing).def_readwrite("duplicate", &Request::duplicate);
    py::class_<Assignment>(m, "Assignment").def_readonly("variable", &Assignment::variable)
        .def_readonly("target", &Assignment::target).def_readonly("value", &Assignment::value);
    py::class_<Result>(m, "Result").def_readonly("error", &Result::error).def_readonly("message", &Result::message)
        .def_readonly("revision", &Result::revision).def_readonly("assignments", &Result::assignments).def_readonly("missing", &Result::missing);
    m.def("apply", &apply, py::arg("request"));
}
