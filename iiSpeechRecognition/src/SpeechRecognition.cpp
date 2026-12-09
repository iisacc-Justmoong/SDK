#include "SpeechRecognition.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace iiSpeechRecognition {
namespace {
// Reject overlong encodings, surrogates and code points above U+10FFFF. Text is
// borrowed only for this check; no locale or process-global state is consulted.
bool valid_utf8(const std::string& text) {
    for (std::size_t i = 0; i < text.size();) {
        const auto first = static_cast<unsigned char>(text[i]);
        if (first <= 0x7f) { ++i; continue; }
        std::size_t count = 0;
        std::uint32_t value = 0;
        if (first >= 0xc2 && first <= 0xdf) { count = 2; value = first & 0x1f; }
        else if (first >= 0xe0 && first <= 0xef) { count = 3; value = first & 0x0f; }
        else if (first >= 0xf0 && first <= 0xf4) { count = 4; value = first & 0x07; }
        else return false;
        if (count > text.size() - i) return false;
        for (std::size_t j = 1; j < count; ++j) {
            const auto next = static_cast<unsigned char>(text[i + j]);
            if ((next & 0xc0) != 0x80) return false;
            value = (value << 6) | (next & 0x3f);
        }
        if ((count == 2 && value < 0x80) || (count == 3 && value < 0x800) ||
            (count == 4 && value < 0x10000) || value > 0x10ffff ||
            (value >= 0xd800 && value <= 0xdfff)) return false;
        i += count;
    }
    return true;
}
void require_text(const std::string& value, const char* message) {
    if (value.empty() || !valid_utf8(value)) throw std::invalid_argument(message);
}
void validate_request(const Request& request) {
    require_text(request.job, "invalid job identifier");
    require_text(request.backend, "invalid backend identifier");
    require_text(request.language, "invalid language");
    const auto& audio = request.audio;
    if (audio.sample_rate == 0 || audio.channels == 0 || audio.samples.empty() ||
        audio.samples.size() % audio.channels != 0)
        throw std::invalid_argument("invalid PCM shape");
    for (float sample : audio.samples)
        if (!std::isfinite(sample)) throw std::invalid_argument("audio must be finite");
}
void require_pending(const Job& job) {
    validate_request(job.request);
    if (job.status != Status::pending || !job.segments.empty() || !job.error.empty())
        throw std::invalid_argument("job is not pending");
}
}

Job start(const Request& request) {
    validate_request(request);
    return {request, Status::pending, {}, {}};
}

Job finish(const Job& job, const BackendResponse& response) {
    require_pending(job);
    if (response.job != job.request.job || response.backend != job.request.backend)
        throw std::invalid_argument("backend response identity mismatch");
    if (!response.success) {
        require_text(response.error, "backend failure needs a valid message");
        if (!response.segments.empty()) throw std::invalid_argument("failed response contains segments");
        return {job.request, Status::failed, {}, response.error};
    }
    if (!response.time_aligned) throw std::invalid_argument("backend did not provide time alignment");
    if (!response.error.empty()) throw std::invalid_argument("successful response contains an error");
    const auto& audio = job.request.audio;
    const double duration = static_cast<double>(audio.samples.size() / audio.channels) / audio.sample_rate;
    double previous = 0.0;
    for (const auto& segment : response.segments) {
        require_text(segment.text, "segment text must be nonempty UTF-8");
        if (!std::isfinite(segment.start) || !std::isfinite(segment.end) ||
            segment.start < previous || segment.start < 0 || segment.start >= segment.end || segment.end > duration)
            throw std::invalid_argument("invalid or unordered segment times");
        previous = segment.start;
    }
    return {job.request, Status::completed, response.segments, {}};
}

Job cancel(const Job& job) {
    if (job.status == Status::cancelled) {
        validate_request(job.request);
        if (!job.segments.empty() || !job.error.empty()) throw std::invalid_argument("invalid cancelled job");
        return job;
    }
    require_pending(job);
    return {job.request, Status::cancelled, {}, {}};
}
}
