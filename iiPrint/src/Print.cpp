#include "Print.h"

#include <iiSDKCore/Core/Text/Utf8.h>
#include <algorithm>
#include <cmath>
#include <utility>

namespace ii::print {
namespace {
constexpr std::size_t max_cells = 4096;
constexpr std::size_t max_placements = 1000000;
bool positive(double value) { return std::isfinite(value) && value > 0; }
bool nonnegative(double value) { return std::isfinite(value) && value >= 0; }
bool valid_size(Size value) { return positive(value.width) && positive(value.height); }
bool valid_key(const std::string& value) {
    return !value.empty() && value.find('\0') == std::string::npos && ii::core::valid_utf8(value);
}
LayoutResult bad_layout(Error error, const char* message) { return {error, message, {}, {}}; }
TransitionResult bad_transition(const State& state) { return {Error::invalid_transition, "invalid print event or state", state}; }
} // namespace

LayoutResult layout(const Ticket& ticket) {
    if (!valid_size(ticket.paper) || ticket.pages.empty() || !ticket.rows || !ticket.columns || !ticket.copies ||
        !nonnegative(ticket.margins.left) || !nonnegative(ticket.margins.right) ||
        !nonnegative(ticket.margins.top) || !nonnegative(ticket.margins.bottom) ||
        !nonnegative(ticket.horizontal_gap) || !nonnegative(ticket.vertical_gap) ||
        (ticket.orientation != Orientation::portrait && ticket.orientation != Orientation::landscape) ||
        (ticket.scaling != Scaling::fit && ticket.scaling != Scaling::actual && ticket.scaling != Scaling::percent) ||
        (ticket.scaling == Scaling::percent && !positive(ticket.percent)))
        return bad_layout(Error::invalid_ticket, "invalid paper, layout, scaling, or copy count");
    if (ticket.columns > max_cells || ticket.rows > max_cells / ticket.columns ||
        ticket.pages.size() > max_placements || ticket.copies > max_placements / ticket.pages.size())
        return bad_layout(Error::capacity, "layout exceeds placement capacity");
    if (!std::all_of(ticket.pages.begin(), ticket.pages.end(), valid_size))
        return bad_layout(Error::invalid_ticket, "page sizes must be finite and positive");
    const double short_side = std::min(ticket.paper.width, ticket.paper.height);
    const double long_side = std::max(ticket.paper.width, ticket.paper.height);
    const Size paper = ticket.orientation == Orientation::portrait ? Size{short_side, long_side} : Size{long_side, short_side};
    const double cell_width = (paper.width - ticket.margins.left - ticket.margins.right -
                               ticket.horizontal_gap * static_cast<double>(ticket.columns - 1)) / static_cast<double>(ticket.columns);
    const double cell_height = (paper.height - ticket.margins.top - ticket.margins.bottom -
                                ticket.vertical_gap * static_cast<double>(ticket.rows - 1)) / static_cast<double>(ticket.rows);
    if (!positive(cell_width) || !positive(cell_height)) return bad_layout(Error::invalid_ticket, "margins or gaps leave no printable cells");
    const std::size_t per_sheet = ticket.rows * ticket.columns;
    const std::size_t sheet_count = 1 + (ticket.pages.size() - 1) / per_sheet;
    std::vector<Sheet> originals;
    originals.reserve(sheet_count);
    for (std::size_t sheet_index = 0; sheet_index < sheet_count; ++sheet_index) {
        Sheet sheet;
        sheet.original_sheet = sheet_index;
        const std::size_t first = sheet_index * per_sheet;
        const std::size_t count = std::min(per_sheet, ticket.pages.size() - first);
        sheet.placements.reserve(count);
        for (std::size_t cell = 0; cell < count; ++cell) {
            const auto page = ticket.pages[first + cell];
            const double scale = ticket.scaling == Scaling::fit ? std::min(cell_width / page.width, cell_height / page.height)
                                : ticket.scaling == Scaling::actual ? 1.0 : ticket.percent / 100.0;
            const double width = page.width * scale;
            const double height = page.height * scale;
            const double clip_x = ticket.margins.left + static_cast<double>(cell % ticket.columns) * (cell_width + ticket.horizontal_gap);
            const double clip_y = ticket.margins.top + static_cast<double>(cell / ticket.columns) * (cell_height + ticket.vertical_gap);
            const double x = clip_x + (cell_width - width) / 2.0;
            const double y = clip_y + (cell_height - height) / 2.0;
            if (!positive(scale) || !positive(width) || !positive(height) || !std::isfinite(x) || !std::isfinite(y))
                return bad_layout(Error::invalid_ticket, "layout arithmetic exceeds finite range");
            sheet.placements.push_back({first + cell, x, y, width, height, scale, clip_x, clip_y, cell_width, cell_height,
                                        ticket.scaling != Scaling::fit && (width > cell_width || height > cell_height)});
        }
        originals.push_back(std::move(sheet));
    }
    LayoutResult result;
    result.paper = paper;
    result.sheets.reserve(sheet_count * ticket.copies);
    // Collated output repeats the entire document; uncollated output repeats each sheet.
    if (ticket.collate) {
        for (std::size_t copy = 0; copy < ticket.copies; ++copy)
            for (const auto& original : originals) { auto sheet = original; sheet.copy = copy; result.sheets.push_back(std::move(sheet)); }
    } else {
        for (const auto& original : originals)
            for (std::size_t copy = 0; copy < ticket.copies; ++copy) { auto sheet = original; sheet.copy = copy; result.sheets.push_back(std::move(sheet)); }
    }
    return result;
}

TransitionResult transition(const State& state, Event event, const std::string& job_id, const std::string& message) {
    if (!ii::core::valid_utf8(message) || (!state.job_id.empty() && !valid_key(state.job_id)) ||
        !ii::core::valid_utf8(state.message) || (event != Event::accepted && !job_id.empty())) return bad_transition(state);
    if ((state.phase == Phase::ready || state.phase == Phase::submitting) && !state.job_id.empty()) return bad_transition(state);
    if (state.phase == Phase::submitted && state.job_id.empty()) return bad_transition(state);
    State next = state;
    switch (state.phase) {
        case Phase::ready:
            if (event == Event::begin) next.phase = Phase::submitting;
            else if (event == Event::cancel) next.phase = Phase::cancelled;
            else return bad_transition(state);
            break;
        case Phase::submitting:
            if (event == Event::accepted && valid_key(job_id)) { next.phase = Phase::submitted; next.job_id = job_id; }
            else if (event == Event::cancel) next.phase = Phase::cancel_pending;
            else if (event == Event::rejected || event == Event::failed) next.phase = Phase::failed;
            else return bad_transition(state);
            break;
        case Phase::submitted:
            if (event == Event::cancel) next.phase = Phase::cancel_pending;
            else if (event == Event::completed) next.phase = Phase::completed;
            else if (event == Event::failed) next.phase = Phase::failed;
            else return bad_transition(state);
            break;
        case Phase::cancel_pending:
            if (event == Event::accepted && next.job_id.empty() && valid_key(job_id)) next.job_id = job_id;
            else if (event == Event::cancel_confirmed) next.phase = Phase::cancelled;
            else if (event == Event::completed && !state.job_id.empty()) next.phase = Phase::completed;
            else if (event == Event::failed || (event == Event::rejected && state.job_id.empty())) next.phase = Phase::failed;
            else return bad_transition(state);
            break;
        case Phase::cancelled:
        case Phase::completed:
        case Phase::failed:
        default: return bad_transition(state);
    }
    next.message = message;
    return {Error::none, {}, std::move(next)};
}
} // namespace ii::print
