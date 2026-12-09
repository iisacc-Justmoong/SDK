#include <iiPrint>
#include <cmath>
#include <iostream>
#include <limits>
using namespace ii::print;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; ++failures; } } while (false)
bool near(double a, double b) { return std::abs(a-b) < 1e-8; }
int main() {
    Ticket ticket;
    ticket.paper = {210, 297}; ticket.orientation = Orientation::landscape;
    ticket.margins = {10, 10, 10, 10}; ticket.columns = 2; ticket.horizontal_gap = 7;
    ticket.pages = {{100, 100}, {100, 100}, {50, 100}}; ticket.copies = 2;
    auto plan = layout(ticket);
    CHECK(plan.error == Error::none && plan.sheets.size() == 4 && near(plan.paper.width, 297));
    if (plan.sheets.size() == 4) {
        CHECK(plan.sheets[0].placements.size() == 2 && plan.sheets[1].placements.size() == 1);
        CHECK(plan.sheets[2].copy == 1 && plan.sheets[2].original_sheet == 0);
        CHECK(near(plan.sheets[0].placements[0].scale, 1.35));
    }
    ticket.collate = false;
    plan = layout(ticket);
    CHECK(plan.error == Error::none && plan.sheets[1].copy == 1 && plan.sheets[1].original_sheet == 0);
    ticket.scaling = Scaling::percent; ticket.percent = 300;
    auto enlarged = layout(ticket);
    CHECK(enlarged.error == Error::none && !enlarged.sheets.empty() && enlarged.sheets[0].placements[0].clipped);
    if (!enlarged.sheets.empty()) {
        const auto& placement = enlarged.sheets[0].placements[0];
        CHECK(near(placement.clip_x, 10) && near(placement.clip_y, 10));
        CHECK(near(placement.clip_width, 135) && near(placement.clip_height, 190));
    }
    ticket.margins.left = -1;
    CHECK(layout(ticket).error == Error::invalid_ticket);
    ticket.margins.left = 10; ticket.percent = std::numeric_limits<double>::infinity();
    CHECK(layout(ticket).error == Error::invalid_ticket);
    State state;
    auto begun = transition(state, Event::begin);
    CHECK(begun.error == Error::none && begun.state.phase == Phase::submitting);
    auto accepted = transition(begun.state, Event::accepted, "job:1");
    CHECK(accepted.error == Error::none && accepted.state.phase == Phase::submitted);
    auto pending = transition(accepted.state, Event::cancel);
    CHECK(pending.error == Error::none && pending.state.phase == Phase::cancel_pending);
    auto won_race = transition(pending.state, Event::completed);
    CHECK(won_race.error == Error::none && won_race.state.phase == Phase::completed);
    CHECK(transition(won_race.state, Event::cancel).error == Error::invalid_transition);
    auto early = transition(begun.state, Event::cancel);
    auto late_accept = transition(early.state, Event::accepted, "job:2");
    CHECK(late_accept.error == Error::none && late_accept.state.phase == Phase::cancel_pending && late_accept.state.job_id == "job:2");
    CHECK(transition(late_accept.state, Event::cancel_confirmed).state.phase == Phase::cancelled);
    CHECK(transition(begun.state, Event::accepted).error == Error::invalid_transition);
    return failures ? 1 : 0;
}
