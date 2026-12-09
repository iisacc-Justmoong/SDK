#pragma once
#include <iiSpeechRecognition>
#include <atomic>
#include <cstdint>
#include <vector>

#if defined(_WIN32) && !defined(IIWHISPERADAPTER_STATIC)
#  if defined(IIWHISPERADAPTER_BUILDING)
#    define IIWHISPERADAPTER_EXPORT __declspec(dllexport)
#  else
#    define IIWHISPERADAPTER_EXPORT __declspec(dllimport)
#  endif
#else
#  define IIWHISPERADAPTER_EXPORT
#endif

namespace iiSpeechRecognition {
/// Caller-owned cooperative cancellation data. The flag is safe to set from a
/// separate thread and must outlive any invocation reading it.
struct WhisperCancellation { std::atomic<bool> requested{false}; };
/// Explicit execution limits; the caller selects GPU use and worker count.
struct WhisperOptions { int threads = 1; bool use_gpu = false; };
/// Signals the caller-owned flag; a backend may observe it at computation boundaries.
IIWHISPERADAPTER_EXPORT void request_cancel(WhisperCancellation& cancellation) noexcept;
/// Runs a pending job with explicit model bytes and mono 16 kHz audio. Exact
/// digital silence at the edges is removed and timestamps are shifted back to
/// the original audio. An all-silent input returns no segments without inference.
/// Model bytes are owned by value; caller orchestrates finish and cancellation.
IIWHISPERADAPTER_EXPORT BackendResponse recognize_whisper(
    const Job& job, std::vector<std::uint8_t> model,
    const WhisperOptions& options, const WhisperCancellation& cancellation);
}
