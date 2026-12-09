#include "AudioProcessing.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace iiAudioProcessing {
namespace {
// Boundary samples meet at exactly zero and one. A one-frame fade is an
// identity because two distinct endpoint values cannot occupy one frame.
double envelope(std::size_t frame, std::size_t frames, std::size_t fade_in, std::size_t fade_out) {
    double value = 1.0;
    if (fade_in > 1 && frame < fade_in)
        value *= static_cast<double>(frame) / static_cast<double>(fade_in - 1);
    const auto remaining = frames - 1 - frame;
    if (fade_out > 1 && remaining < fade_out)
        value *= static_cast<double>(remaining) / static_cast<double>(fade_out - 1);
    return value;
}

void require_finite(double value, const char* message) {
    if (!std::isfinite(value)) throw std::invalid_argument(message);
}
}

MixResult mix(const MixRequest& request) {
    if (request.channels == 0) throw std::invalid_argument("channel count must be positive");
    const auto max_samples = std::vector<double>{}.max_size();
    if (request.frames > max_samples / request.channels)
        throw std::length_error("output sample count is too large");

    // Validate the entire request before allocating or producing an output.
    for (const auto& clip : request.clips) {
        if (clip.samples.size() % request.channels != 0)
            throw std::invalid_argument("clip samples do not contain whole frames");
        const auto clip_frames = clip.samples.size() / request.channels;
        if (clip.fade_in_frames > clip_frames || clip.fade_out_frames > clip_frames)
            throw std::invalid_argument("fade exceeds clip duration");
        require_finite(clip.gain, "clip gain must be finite");
        for (const auto sample : clip.samples) require_finite(sample, "clip samples must be finite");
    }

    MixResult result{request.frames, request.channels,
                     std::vector<double>(request.frames * request.channels, 0.0)};
    for (const auto& clip : request.clips) {
        const auto clip_frames = clip.samples.size() / request.channels;
        // Unsigned subtraction handles INT64_MIN without signed overflow.
        const std::uint64_t skipped = clip.start_frame < 0
            ? std::uint64_t{0} - static_cast<std::uint64_t>(clip.start_frame) : 0;
        const std::uint64_t destination = clip.start_frame > 0
            ? static_cast<std::uint64_t>(clip.start_frame) : 0;
        if (skipped >= clip_frames || destination >= request.frames) continue;
        const auto first = static_cast<std::size_t>(skipped);
        const auto output_first = static_cast<std::size_t>(destination);
        const auto count = std::min(clip_frames - first, request.frames - output_first);
        for (std::size_t i = 0; i < count; ++i) {
            const auto source_frame = first + i;
            const auto output_frame = output_first + i;
            const double level = clip.gain * envelope(source_frame, clip_frames,
                                                       clip.fade_in_frames, clip.fade_out_frames);
            for (std::size_t channel = 0; channel < request.channels; ++channel) {
                auto& sample = result.samples[output_frame * request.channels + channel];
                sample += clip.samples[source_frame * request.channels + channel] * level;
                if (!std::isfinite(sample)) throw std::overflow_error("non-finite mixed sample");
            }
        }
    }
    return result;
}

NormalizationResult normalize_peak(const std::vector<double>& samples, double target_peak) {
    if (!std::isfinite(target_peak) || target_peak <= 0.0 || target_peak > 1.0)
        throw std::invalid_argument("target peak must be finite and in (0, 1]");
    double peak = 0.0;
    for (const auto sample : samples) {
        require_finite(sample, "samples must be finite");
        peak = std::max(peak, std::abs(sample));
    }
    const auto gain = peak == 0.0 ? 1.0 : target_peak / peak;
    if (!std::isfinite(gain) || gain <= 0.0)
        throw std::overflow_error("normalization gain is not representable");
    NormalizationResult result{samples, gain, peak, 0.0};
    for (auto& sample : result.samples) {
        sample *= gain;
        if (!std::isfinite(sample)) throw std::overflow_error("non-finite normalized sample");
        result.output_peak = std::max(result.output_peak, std::abs(sample));
    }
    return result;
}
}
