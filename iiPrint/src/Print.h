#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace ii::print {
enum class Orientation { portrait, landscape };
enum class Scaling { fit, actual, percent };
enum class Error { none, invalid_ticket, capacity, invalid_transition };

// A caller-owned physical size in millimeters; layout requires finite positive dimensions.
struct Size { double width = 0; double height = 0; };
// Insets in oriented sheet coordinates; each value must be finite and nonnegative.
struct Margins { double left = 0; double top = 0; double right = 0; double bottom = 0; };
// A self-contained layout request; no field is read from a device or system dialog.
struct Ticket {
    Size paper;
    Orientation orientation = Orientation::portrait;
    Margins margins;
    Scaling scaling = Scaling::fit;
    double percent = 100;
    std::size_t rows = 1;
    std::size_t columns = 1;
    double horizontal_gap = 0;
    double vertical_gap = 0;
    std::size_t copies = 1;
    bool collate = true;
    std::vector<Size> pages;
};

// Coordinates refer to the top-left of the oriented sheet. Page and copy indexes start at zero.
struct Placement {
    std::size_t page = 0;
    double x = 0;
    double y = 0;
    double width = 0;
    double height = 0;
    double scale = 0;
    // The host clips this page to its cell; the rectangle is in oriented sheet millimeters.
    double clip_x = 0;
    double clip_y = 0;
    double clip_width = 0;
    double clip_height = 0;
    bool clipped = false;
};
// One physical sheet instance; original_sheet identifies its document order before copying.
struct Sheet { std::size_t original_sheet = 0; std::size_t copy = 0; std::vector<Placement> placements; };
// A failed plan contains no sheets; a successful plan owns its oriented paper and sheets.
struct LayoutResult { Error error = Error::none; std::string message; Size paper; std::vector<Sheet> sheets; };

// This state describes adapter responses, not ownership of an OS printer job.
enum class Phase { ready, submitting, submitted, cancel_pending, cancelled, completed, failed };
enum class Event { begin, accepted, rejected, cancel, cancel_confirmed, completed, failed };
struct State { Phase phase = Phase::ready; std::string job_id; std::string message; };
// Failed transitions preserve the input state and report an error to the external orchestrator.
struct TransitionResult { Error error = Error::none; std::string message; State state; };

// Computes immutable sheet placements and copy order without accessing a printer or dialog.
// Invalid numbers, excessive counts and impossible margins produce an empty result.
[[nodiscard]] LayoutResult layout(const Ticket& ticket);

// Applies one explicit adapter event. Accepted requires a nonempty adapter job ID.
// Terminal states reject further events; a completion can win a pending cancellation race.
[[nodiscard]] TransitionResult transition(const State& state, Event event,
                                          const std::string& job_id = {}, const std::string& message = {});
} // namespace ii::print
