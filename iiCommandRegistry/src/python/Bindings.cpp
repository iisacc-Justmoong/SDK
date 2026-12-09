#include "../CommandRegistry.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;
using namespace ii::command;
// Python transfers owned values to the same native registry; it never executes host callbacks.
PYBIND11_MODULE(ii_command_registry, module) {
    py::enum_<Operation>(module,"Operation").value("ADD",Operation::add).value("UPDATE",Operation::update).value("REMOVE",Operation::remove)
      .value("RESOLVE",Operation::resolve).value("RESOLVE_SHORTCUT",Operation::resolve_shortcut)
      .value("SEARCH",Operation::search).value("PLACEMENTS",Operation::placements).value("CONFLICTS",Operation::conflicts);
    py::enum_<Status>(module,"Status").value("OK",Status::ok).value("INVALID",Status::invalid)
      .value("DUPLICATE",Status::duplicate).value("NOT_FOUND",Status::not_found).value("DISABLED",Status::disabled)
      .value("NO_TARGET",Status::no_target).value("CONFLICT",Status::conflict);
    py::class_<Condition>(module,"Condition").def(py::init<>()).def_readwrite("fact",&Condition::fact).def_readwrite("value",&Condition::value);
    py::class_<Shortcut>(module,"Shortcut").def(py::init<>()).def_readwrite("key",&Shortcut::key)
      .def_readwrite("control",&Shortcut::control).def_readwrite("alt",&Shortcut::alt).def_readwrite("shift",&Shortcut::shift).def_readwrite("meta",&Shortcut::meta);
    py::class_<Route>(module,"Route").def(py::init<>()).def_readwrite("scope",&Route::scope).def_readwrite("target",&Route::target).def_readwrite("conditions",&Route::conditions);
    py::class_<Placement>(module,"Placement").def(py::init<>()).def_readwrite("surface",&Placement::surface).def_readwrite("container",&Placement::container).def_readwrite("order",&Placement::order);
    py::class_<Command>(module,"Command").def(py::init<>()).def_readwrite("id",&Command::id).def_readwrite("title",&Command::title)
      .def_readwrite("keywords",&Command::keywords).def_readwrite("conditions",&Command::conditions).def_readwrite("routes",&Command::routes)
      .def_readwrite("shortcuts",&Command::shortcuts).def_readwrite("placements",&Command::placements);
    py::class_<Context>(module,"Context").def(py::init<>()).def_readwrite("focus",&Context::focus).def_readwrite("facts",&Context::facts).def_readwrite("focus_targets",&Context::focus_targets);
    py::class_<Match>(module,"Match").def_readonly("command_id",&Match::command_id).def_readonly("target",&Match::target);
    py::class_<LocatedPlacement>(module,"LocatedPlacement").def_readonly("command_id",&LocatedPlacement::command_id).def_readonly("placement",&LocatedPlacement::placement);
    py::class_<Conflict>(module,"Conflict").def_readonly("shortcut",&Conflict::shortcut).def_readonly("command_ids",&Conflict::command_ids);
    py::class_<Request>(module,"Request").def(py::init<>()).def_readwrite("operation",&Request::operation).def_readwrite("command",&Request::command)
      .def_readwrite("id",&Request::id).def_readwrite("query",&Request::query).def_readwrite("surface",&Request::surface)
      .def_readwrite("shortcut",&Request::shortcut).def_readwrite("context",&Request::context);
    py::class_<Result>(module,"Result").def_readonly("status",&Result::status).def_readonly("matches",&Result::matches)
      .def_readonly("commands",&Result::commands).def_readonly("placements",&Result::placements).def_readonly("conflicts",&Result::conflicts);
    py::class_<Registry>(module,"Registry").def(py::init<>()).def("execute",&Registry::execute);
}
