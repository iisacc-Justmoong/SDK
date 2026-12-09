#include "WhisperBackend.h"
#include <whisper.h>
#include <stdexcept>
#include <string>
#include <vector>
using namespace iiSpeechRecognition;
namespace {
int init_calls=0, sample_count=0, thread_count=0; bool no_timestamps=true, gpu_used=false, invalid_model=false;
std::string chosen_language;
whisper_context fake_context;
WhisperCancellation* cancellation_during_call=nullptr;
void require(bool b, const char* m) { if (!b) throw std::runtime_error(m); }
template<class F> void rejects(F f) { bool bad=false; try { f(); } catch (const std::exception&) { bad=true; } require(bad, "expected rejection"); }
}
whisper_context_params whisper_context_default_params() { return {false}; }
whisper_context* whisper_init_from_buffer_with_params(void* data, std::size_t size, whisper_context_params p) {
    ++init_calls; gpu_used=p.use_gpu; return (!data || !size || invalid_model) ? nullptr : &fake_context;
}
void whisper_free(whisper_context*) {}
whisper_full_params whisper_full_default_params(whisper_sampling_strategy) { return {}; }
int whisper_lang_id(const char* s) { return std::string(s)=="en" ? 1 : -1; }
int whisper_full(whisper_context*, whisper_full_params p, const float* samples, int n) {
    sample_count=n; thread_count=p.n_threads; no_timestamps=p.no_timestamps; chosen_language=p.language;
    require(samples && samples[0] == .25f, "audio not forwarded");
    if (cancellation_during_call) { request_cancel(*cancellation_during_call); require(p.abort_callback(p.abort_callback_user_data), "abort flag not forwarded"); return -1; }
    return 0;
}
int whisper_full_n_segments(whisper_context*) { return 1; }
std::int64_t whisper_full_get_segment_t0(whisper_context*, int) { return 25; }
std::int64_t whisper_full_get_segment_t1(whisper_context*, int) { return 100; }
const char* whisper_full_get_segment_text(whisper_context*, int) { return "hello"; }
int main() {
    auto job = start({"job", "whisper", "en", {16000,1,std::vector<float>(32000,.25f)}});
    WhisperCancellation token;
    auto result = recognize_whisper(job, {1,2,3}, {2,true}, token);
    require(result.success && result.time_aligned && result.segments == std::vector<Segment>({{.25,1,"hello"}}), "aligned result");
    require(sample_count==32000 && thread_count==2 && gpu_used && !no_timestamps && chosen_language=="en", "inference settings");
    require(finish(job,result).status == Status::completed, "validated result");
    auto padded=job;
    padded.request.audio.samples = std::vector<float>(16000,0.0f);
    padded.request.audio.samples.insert(padded.request.audio.samples.end(), 32000, .25f);
    padded.request.audio.samples.insert(padded.request.audio.samples.end(), 8000, 0.0f);
    auto shifted=recognize_whisper(padded, {1}, {1,false}, token);
    require(sample_count==32000 && shifted.segments==std::vector<Segment>({{1.25,2.0,"hello"}}),
            "trim exact silence and restore audio-relative timestamps");
    require(finish(padded,shifted).status == Status::completed, "padded result validates");
    auto silent=job; silent.request.audio.samples=std::vector<float>(16000,0.0f);
    const int before_silence=init_calls;
    auto empty=recognize_whisper(silent,{1},{1,false},token);
    require(empty.success && empty.time_aligned && empty.segments.empty() && init_calls==before_silence,
            "digital silence has no speech and requires no model");
    WhisperCancellation cancelled; request_cancel(cancelled); const int before=init_calls;
    auto skipped=recognize_whisper(job, {1}, {1,false}, cancelled);
    require(!skipped.success && init_calls==before, "pre-cancel before model loading");
    WhisperCancellation mid; cancellation_during_call=&mid;
    auto stopped=recognize_whisper(job, {1}, {1,false}, mid);
    require(!stopped.success, "mid-run cancellation"); cancellation_during_call=nullptr;
    invalid_model=true; require(!recognize_whisper(job, {1}, {1,false}, token).success, "bad model error"); invalid_model=false;
    auto bad=job; bad.request.audio.sample_rate=44100; rejects([&]{ recognize_whisper(bad,{1},{1,false},token); });
    bad=job; bad.request.audio.channels=2; rejects([&]{ recognize_whisper(bad,{1},{1,false},token); });
    rejects([&]{ recognize_whisper(job,{}, {1,false}, token); });
    rejects([&]{ recognize_whisper(job,{1}, {0,false}, token); });
}
