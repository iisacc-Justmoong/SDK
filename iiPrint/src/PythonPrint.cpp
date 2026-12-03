#include "Print.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

// Python receives owned plans and state values, never a printer or OS resource handle.
namespace py = pybind11;
using namespace ii::print;
PYBIND11_MODULE(iiPrint, m) {
    m.doc() = "2D print layout and adapter result state";
    py::enum_<Orientation>(m, "Orientation").value("portrait", Orientation::portrait).value("landscape", Orientation::landscape);
    py::enum_<Scaling>(m, "Scaling").value("fit", Scaling::fit).value("actual", Scaling::actual).value("percent", Scaling::percent);
    py::enum_<Error>(m, "Error").value("none", Error::none).value("invalid_ticket", Error::invalid_ticket)
        .value("capacity", Error::capacity).value("invalid_transition", Error::invalid_transition);
    py::class_<Size>(m, "Size").def(py::init<>()).def_readwrite("width", &Size::width).def_readwrite("height", &Size::height);
    py::class_<Margins>(m, "Margins").def(py::init<>()).def_readwrite("left", &Margins::left).def_readwrite("right", &Margins::right)
        .def_readwrite("top", &Margins::top).def_readwrite("bottom", &Margins::bottom);
    py::class_<Ticket>(m, "Ticket").def(py::init<>()).def_readwrite("paper", &Ticket::paper).def_readwrite("orientation", &Ticket::orientation)
        .def_readwrite("margins", &Ticket::margins).def_readwrite("scaling", &Ticket::scaling).def_readwrite("percent", &Ticket::percent)
        .def_readwrite("rows", &Ticket::rows).def_readwrite("columns", &Ticket::columns).def_readwrite("horizontal_gap", &Ticket::horizontal_gap)
        .def_readwrite("vertical_gap", &Ticket::vertical_gap).def_readwrite("copies", &Ticket::copies).def_readwrite("collate", &Ticket::collate)
        .def_readwrite("pages", &Ticket::pages);
    py::class_<Placement>(m, "Placement").def_readonly("page", &Placement::page).def_readonly("x", &Placement::x).def_readonly("y", &Placement::y)
        .def_readonly("width", &Placement::width).def_readonly("height", &Placement::height).def_readonly("scale", &Placement::scale)
        .def_readonly("clip_x", &Placement::clip_x).def_readonly("clip_y", &Placement::clip_y)
        .def_readonly("clip_width", &Placement::clip_width).def_readonly("clip_height", &Placement::clip_height)
        .def_readonly("clipped", &Placement::clipped);
    py::class_<Sheet>(m, "Sheet").def_readonly("original_sheet", &Sheet::original_sheet).def_readonly("copy", &Sheet::copy).def_readonly("placements", &Sheet::placements);
    py::class_<LayoutResult>(m, "LayoutResult").def_readonly("error", &LayoutResult::error).def_readonly("message", &LayoutResult::message)
        .def_readonly("paper", &LayoutResult::paper).def_readonly("sheets", &LayoutResult::sheets);
    py::enum_<Phase>(m, "Phase").value("ready", Phase::ready).value("submitting", Phase::submitting).value("submitted", Phase::submitted)
        .value("cancel_pending", Phase::cancel_pending).value("cancelled", Phase::cancelled).value("completed", Phase::completed).value("failed", Phase::failed);
    py::enum_<Event>(m, "Event").value("begin", Event::begin).value("accepted", Event::accepted).value("rejected", Event::rejected)
        .value("cancel", Event::cancel).value("cancel_confirmed", Event::cancel_confirmed).value("completed", Event::completed).value("failed", Event::failed);
    py::class_<State>(m, "State").def(py::init<>()).def_readwrite("phase", &State::phase).def_readwrite("job_id", &State::job_id).def_readwrite("message", &State::message);
    py::class_<TransitionResult>(m, "TransitionResult").def_readonly("error", &TransitionResult::error).def_readonly("message", &TransitionResult::message).def_readonly("state", &TransitionResult::state);
    m.def("layout", &layout, py::arg("ticket"));
    m.def("transition", &transition, py::arg("state"), py::arg("event"), py::arg("job_id") = "", py::arg("message") = "");
}
