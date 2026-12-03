#pragma once

#include <iiAudioProcessing/Export.h>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace iiAudioProcessing {

/// A caller-owned interleaved PCM clip. start_frame addresses the output timeline;
/// samples outside it are ignored. Fades are measured in source frames.
struct Clip {
    std::vector<double> samples;
    std::int64_t start_frame = 0;
    double gain = 1.0;
    std::size_t fade_in_frames = 0;
    std::size_t fade_out_frames = 0;
};

/// Describes a complete mix. All clips use the same channel count; the caller
/// must perform any resampling or channel conversion before invoking the mixer.
struct MixRequest {
    std::size_t frames = 0;
    std::size_t channels = 0;
    std::vector<Clip> clips;
};

/// The output owns its interleaved samples and is independent of the request.
struct MixResult {
    std::size_t frames = 0;
    std::size_t channels = 0;
    std::vector<double> samples;
};

/// The owned result includes the applied gain and measured absolute peaks.
struct NormalizationResult {
    std::vector<double> samples;
    double gain = 1.0;
    double input_peak = 0.0;
    double output_peak = 0.0;
};

/// Sums clips in request order with linear fades; throws on invalid input or
/// non-finite results. No file, device, global state or caller data is modified.
/// Independent calls are thread-safe; synchronization of inputs is caller-owned.
IIAUDIOPROCESSING_EXPORT MixResult mix(const MixRequest& request);

/// Scales all finite samples to target_peak in (0, 1]; silence stays silent.
/// Throws on invalid input or unrepresentable gain and has no external effects.
IIAUDIOPROCESSING_EXPORT NormalizationResult normalize_peak(
    const std::vector<double>& samples, double target_peak);

} // namespace iiAudioProcessing
