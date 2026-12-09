#pragma once
#include <cstddef>
#include <cstdint>
#define WHISPER_SAMPLE_RATE 16000
struct whisper_context {};
struct whisper_context_params { bool use_gpu; };
enum whisper_sampling_strategy { WHISPER_SAMPLING_GREEDY };
struct whisper_full_params {
    int n_threads; const char* language; bool no_timestamps;
    bool print_realtime; bool print_progress; bool print_timestamps; bool print_special;
    bool translate; bool single_segment;
    bool (*abort_callback)(void*); void* abort_callback_user_data;
};
whisper_context_params whisper_context_default_params();
whisper_context* whisper_init_from_buffer_with_params(void*, std::size_t, whisper_context_params);
void whisper_free(whisper_context*);
whisper_full_params whisper_full_default_params(whisper_sampling_strategy);
int whisper_lang_id(const char*);
int whisper_full(whisper_context*, whisper_full_params, const float*, int);
int whisper_full_n_segments(whisper_context*);
std::int64_t whisper_full_get_segment_t0(whisper_context*, int);
std::int64_t whisper_full_get_segment_t1(whisper_context*, int);
const char* whisper_full_get_segment_text(whisper_context*, int);
