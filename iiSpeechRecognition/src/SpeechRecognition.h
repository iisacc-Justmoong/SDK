#pragma once

#include <iiSpeechRecognition/Export.h>
#include <cstdint>
#include <string>
#include <vector>

namespace iiSpeechRecognition {
/// Caller-supplied interleaved PCM. Duration derives from complete sample frames.
struct Audio {
    std::uint32_t sample_rate = 0;
    std::uint32_t channels = 0;
    std::vector<float> samples;
};
/// Input is owned by value. The app selects and invokes the named backend.
struct Request {
    std::string job;
    std::string backend;
    std::string language;
    Audio audio;
};
/// A UTF-8 text interval in seconds relative to the provided audio, not a sequence.
struct Segment {
    double start = 0;
    double end = 0;
    std::string text;
    bool operator==(const Segment&) const = default;
};
/// An app-owned lifecycle; cancellation is forwarded to the external backend.
enum class Status { pending, completed, failed, cancelled };
/// Replacement state returned by each transition. Treat older copies as stale.
struct Job {
    Request request;
    Status status = Status::pending;
    std::vector<Segment> segments;
    std::string error;
};
/// Backend response explicitly attests to timestamp support. An audio-capable
/// backend alone is insufficient. Failed responses carry an error and no segments.
struct BackendResponse {
    std::string job;
    std::string backend;
    bool success = false;
    bool time_aligned = false;
    std::vector<Segment> segments;
    std::string error;
};

/// Validates input and returns a pending job containing the backend command data.
/// No backend, model, I/O or global state is accessed; caller owns scheduling.
IISPEECHRECOGNITION_EXPORT Job start(const Request& request);
/// Validates backend identity, timestamps, text and duration; returns completed or
/// failed state. Cancelled or terminal jobs reject late results without mutation.
IISPEECHRECOGNITION_EXPORT Job finish(const Job& job, const BackendResponse& response);
/// Returns a cancelled replacement state. The app forwards cancellation using
/// its job/backend identifiers and must discard results received afterwards.
IISPEECHRECOGNITION_EXPORT Job cancel(const Job& job);
}
