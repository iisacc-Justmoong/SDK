#include "WhisperBackend.h"
#include <whisper.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace iiSpeechRecognition {
namespace {
// C callback reads only explicitly supplied cancellation data. whisper.cpp
// decides when to poll; no bounded cancellation latency is promised.
bool abort_requested(void* data) {
    return static_cast<const WhisperCancellation*>(data)->requested.load(std::memory_order_relaxed);
}
struct ContextDeleter {
    void operator()(whisper_context* context) const noexcept { if (context) whisper_free(context); }
};
BackendResponse failure(const Job& job, const char* message) {
    return {job.request.job, job.request.backend, false, false, {}, message};
}
}
void request_cancel(WhisperCancellation& cancellation) noexcept {
    cancellation.requested.store(true, std::memory_order_relaxed);
}
BackendResponse recognize_whisper(const Job& job, std::vector<std::uint8_t> model,
                                   const WhisperOptions& options, const WhisperCancellation& cancellation) {
    if (job.status != Status::pending || !job.segments.empty() || !job.error.empty())
        throw std::invalid_argument("whisper needs a pending job");
    const auto& request = job.request;
    if (request.job.empty() || request.backend.empty() || request.language.empty() ||
        request.audio.channels != 1 || request.audio.sample_rate != WHISPER_SAMPLE_RATE ||
        request.audio.samples.empty() || request.audio.samples.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::invalid_argument("whisper needs nonempty mono 16 kHz PCM and job identifiers");
    for (float sample : request.audio.samples)
        if (!std::isfinite(sample)) throw std::invalid_argument("audio samples must be finite");
    if (model.empty() || options.threads <= 0) throw std::invalid_argument("model and positive thread count are required");
    if (request.language != "auto" && whisper_lang_id(request.language.c_str()) < 0)
        throw std::invalid_argument("unsupported whisper language");
    if (cancellation.requested.load(std::memory_order_relaxed)) return failure(job, "cancelled");

    // Exact PCM zeros contain no signal. Removing only these boundary frames
    // avoids assigning leading silence to the first inferred segment; offsets
    // are restored below, preserving the original audio coordinate system.
    const auto& samples = request.audio.samples;
    const auto first = std::find_if(samples.begin(), samples.end(), [](float value) { return value != 0.0f; });
    if (cancellation.requested.load(std::memory_order_relaxed)) return failure(job, "cancelled");
    if (first == samples.end()) return {request.job, request.backend, true, true, {}, {}};
    const auto last = std::find_if(samples.rbegin(), samples.rend(), [](float value) { return value != 0.0f; }).base();
    const auto leading_frames = static_cast<std::size_t>(std::distance(samples.begin(), first));
    const auto active_frames = static_cast<int>(std::distance(first, last));
    const double time_offset = static_cast<double>(leading_frames) / request.audio.sample_rate;

    auto context_options = whisper_context_default_params();
    context_options.use_gpu = options.use_gpu;
    // The mutable buffer belongs exclusively to this invocation until the
    // context is freed; this does not grant access to the caller's buffer.
    std::unique_ptr<whisper_context, ContextDeleter> context{
        whisper_init_from_buffer_with_params(model.data(), model.size(), context_options)};
    if (!context) return failure(job, "whisper model initialization failed");
    if (cancellation.requested.load(std::memory_order_relaxed)) return failure(job, "cancelled");
    auto parameters = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
    parameters.n_threads = options.threads;
    parameters.language = request.language.c_str();
    parameters.no_timestamps = false;
    parameters.translate = false;
    parameters.single_segment = false;
    parameters.print_realtime = false;
    parameters.print_progress = false;
    parameters.print_timestamps = false;
    parameters.print_special = false;
    parameters.abort_callback = abort_requested;
    parameters.abort_callback_user_data = const_cast<WhisperCancellation*>(&cancellation);
    const int result = whisper_full(context.get(), parameters, samples.data() + leading_frames, active_frames);
    if (cancellation.requested.load(std::memory_order_relaxed)) return failure(job, "cancelled");
    if (result != 0) return failure(job, "whisper inference failed");
    const auto count = whisper_full_n_segments(context.get());
    if (count < 0) return failure(job, "whisper returned an invalid segment count");
    BackendResponse output{request.job, request.backend, true, true, {}, {}};
    output.segments.reserve(static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index) {
        const auto* text = whisper_full_get_segment_text(context.get(), index);
        if (!text) return failure(job, "whisper returned null segment text");
        const double start = time_offset + static_cast<double>(whisper_full_get_segment_t0(context.get(), index)) / 100.0;
        const double end = time_offset + static_cast<double>(whisper_full_get_segment_t1(context.get(), index)) / 100.0;
        output.segments.push_back({start, end, text});
    }
    return output;
}
}
