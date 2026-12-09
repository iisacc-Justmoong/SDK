#include "../DocumentSession.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;
using namespace ii::document;
// The Python interface preserves the host-driven native transition protocol.
PYBIND11_MODULE(ii_document_session, module) {
    py::enum_<Operation>(module,"Operation").value("OPEN",Operation::open).value("ACTIVATE",Operation::activate)
      .value("MARK_DIRTY",Operation::mark_dirty).value("SNAPSHOT",Operation::snapshot).value("CLOSE",Operation::close)
      .value("CLOSE_ALL",Operation::close_all).value("CLOSE_OTHERS",Operation::close_others).value("DECIDE",Operation::decide)
      .value("COMPLETE",Operation::complete).value("SAVE_COPY",Operation::save_copy).value("REVERT",Operation::revert).value("RESTORE_RECENT",Operation::restore_recent).value("MARK_SAVED",Operation::mark_saved);
    py::enum_<Decision>(module,"Decision").value("SAVE",Decision::save).value("DISCARD",Decision::discard).value("CANCEL",Decision::cancel);
    py::enum_<Outcome>(module,"Outcome").value("SUCCESS",Outcome::success).value("FAILURE",Outcome::failure).value("CANCELLED",Outcome::cancelled);
    py::enum_<EffectKind>(module,"EffectKind").value("NONE",EffectKind::none).value("DECIDE_CLOSE",EffectKind::decide_close)
      .value("DECIDE_REVERT",EffectKind::decide_revert).value("SAVE",EffectKind::save).value("SAVE_COPY",EffectKind::save_copy).value("REVERT",EffectKind::revert);
    py::enum_<Status>(module,"Status").value("OK",Status::ok).value("PENDING",Status::pending).value("COMPLETED",Status::completed)
      .value("CANCELLED",Status::cancelled).value("FAILED",Status::failed).value("INVALID",Status::invalid).value("NOT_FOUND",Status::not_found)
      .value("DUPLICATE",Status::duplicate).value("BUSY",Status::busy).value("STALE",Status::stale).value("CHANGED",Status::changed);
    py::class_<Document>(module,"Document").def(py::init<>()).def_readwrite("id",&Document::id).def_readwrite("path",&Document::path)
      .def_readwrite("dirty",&Document::dirty).def_readwrite("revision",&Document::revision);
    py::class_<Effect>(module,"Effect").def_readonly("kind",&Effect::kind).def_readonly("token",&Effect::token)
      .def_readonly("document_id",&Effect::document_id).def_readonly("path",&Effect::path).def_readonly("revision",&Effect::revision);
    py::class_<Request>(module,"Request").def(py::init<>()).def_readwrite("operation",&Request::operation).def_readwrite("document",&Request::document)
      .def_readwrite("id",&Request::id).def_readwrite("path",&Request::path).def_readwrite("recent",&Request::recent)
      .def_readwrite("decision",&Request::decision).def_readwrite("outcome",&Request::outcome).def_readwrite("token",&Request::token);
    py::class_<Result>(module,"Result").def_readonly("status",&Result::status).def_readonly("documents",&Result::documents)
      .def_readonly("active",&Result::active).def_readonly("recent",&Result::recent).def_readonly("closed",&Result::closed).def_readonly("effect",&Result::effect);
    py::class_<Session>(module,"Session").def(py::init<std::size_t>(),py::arg("recent_limit")=20).def("execute",&Session::execute);
}
