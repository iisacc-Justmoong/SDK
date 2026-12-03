#include "Automation.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

// Python passes owned command descriptions and receives dispatch decisions as values.
namespace py = pybind11;
using namespace ii::automation;
PYBIND11_MODULE(iiAutomation, m) {
    m.doc() = "Validate and orchestrate explicit command sequences";
    py::enum_<ValueType>(m, "ValueType").value("boolean", ValueType::boolean).value("integer", ValueType::integer)
        .value("real", ValueType::real).value("text", ValueType::text);
    py::enum_<FailurePolicy>(m, "FailurePolicy").value("stop", FailurePolicy::stop).value("proceed", FailurePolicy::proceed);
    py::enum_<Error>(m, "Error").value("none", Error::none).value("invalid_input", Error::invalid_input)
        .value("duplicate_command", Error::duplicate_command).value("duplicate_argument", Error::duplicate_argument)
        .value("unknown_command", Error::unknown_command).value("unknown_argument", Error::unknown_argument)
        .value("missing_argument", Error::missing_argument).value("type_mismatch", Error::type_mismatch)
        .value("version_mismatch", Error::version_mismatch).value("invalid_state", Error::invalid_state).value("invalid_event", Error::invalid_event);
    py::class_<ArgumentSpec>(m, "ArgumentSpec").def(py::init<>()).def_readwrite("name", &ArgumentSpec::name)
        .def_readwrite("type", &ArgumentSpec::type).def_readwrite("required", &ArgumentSpec::required);
    py::class_<CommandSpec>(m, "CommandSpec").def(py::init<>()).def_readwrite("id", &CommandSpec::id)
        .def_readwrite("version", &CommandSpec::version).def_readwrite("arguments", &CommandSpec::arguments);
    py::class_<Argument>(m, "Argument").def(py::init<>()).def_readwrite("name", &Argument::name).def_readwrite("value", &Argument::value);
    py::class_<Step>(m, "Step").def(py::init<>()).def_readwrite("command_id", &Step::command_id)
        .def_readwrite("command_version", &Step::command_version).def_readwrite("arguments", &Step::arguments);
    py::class_<Plan>(m, "Plan").def(py::init<>()).def_readwrite("registry", &Plan::registry)
        .def_readwrite("steps", &Plan::steps).def_readwrite("failure", &Plan::failure);
    py::class_<PrepareResult>(m, "PrepareResult").def_readonly("error", &PrepareResult::error)
        .def_readonly("message", &PrepareResult::message).def_readonly("plan", &PrepareResult::plan);
    py::enum_<ItemStatus>(m, "ItemStatus").value("pending", ItemStatus::pending).value("running", ItemStatus::running)
        .value("succeeded", ItemStatus::succeeded).value("failed", ItemStatus::failed).value("cancelled", ItemStatus::cancelled).value("skipped", ItemStatus::skipped);
    py::enum_<Phase>(m, "Phase").value("ready", Phase::ready).value("running", Phase::running).value("cancel_pending", Phase::cancel_pending)
        .value("completed", Phase::completed).value("completed_with_failures", Phase::completed_with_failures).value("failed", Phase::failed).value("cancelled", Phase::cancelled);
    py::enum_<EventKind>(m, "EventKind").value("proceed", EventKind::proceed).value("succeeded", EventKind::succeeded)
        .value("failed", EventKind::failed).value("cancel", EventKind::cancel).value("cancel_confirmed", EventKind::cancel_confirmed);
    py::enum_<Action>(m, "Action").value("none", Action::none).value("dispatch", Action::dispatch)
        .value("cancel_in_flight", Action::cancel_in_flight).value("finished", Action::finished);
    py::class_<ItemResult>(m, "ItemResult").def_readonly("status", &ItemResult::status).def_readonly("message", &ItemResult::message);
    py::class_<State>(m, "State").def_readonly("plan", &State::plan).def_readonly("current", &State::current)
        .def_readonly("phase", &State::phase).def_readonly("items", &State::items);
    py::class_<Event>(m, "Event").def(py::init<>()).def_readwrite("kind", &Event::kind)
        .def_readwrite("index", &Event::index).def_readwrite("message", &Event::message);
    py::class_<StartResult>(m, "StartResult").def_readonly("error", &StartResult::error).def_readonly("message", &StartResult::message).def_readonly("state", &StartResult::state);
    py::class_<AdvanceResult>(m, "AdvanceResult").def_readonly("error", &AdvanceResult::error).def_readonly("message", &AdvanceResult::message)
        .def_readonly("state", &AdvanceResult::state).def_readonly("action", &AdvanceResult::action)
        .def_readonly("dispatch", &AdvanceResult::dispatch).def_readonly("index", &AdvanceResult::index);
    m.def("prepare", &prepare, py::arg("registry"), py::arg("steps"), py::arg("failure"));
    m.def("start", &start, py::arg("plan"));
    m.def("advance", &advance, py::arg("state"), py::arg("event"));
}
