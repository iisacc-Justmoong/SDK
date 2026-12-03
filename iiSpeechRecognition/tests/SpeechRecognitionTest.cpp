#include <iiSpeechRecognition>
#include <limits>
#include <stdexcept>
#include <string>
using namespace iiSpeechRecognition;
namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
template<class F> void rejects(F f) { bool failed = false; try { f(); } catch (const std::exception&) { failed = true; } require(failed, "expected rejection"); }
}
int main() {
    Request input{"job", "backend-a", "ko", {4,1,{0,0,0,0,0,0,0,0}}};
    auto pending = start(input);
    require(pending.status == Status::pending && pending.request.audio.samples.size() == 8, "audio command");
    BackendResponse good{"job", "backend-a", true, true, {{0,.5,"안녕"},{.4,2,"world"}}, {}};
    const auto done = finish(pending, good);
    require(done.status == Status::completed && done.segments == good.segments, "aligned transcription");
    require(pending.status == Status::pending && pending.segments.empty(), "immutable transition");
    rejects([&] { finish(done, good); });
    auto wrong = good; wrong.backend = "backend-b"; rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.job = "another"; rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.time_aligned = false; rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.segments[0].end = 2.1; rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.segments[0].start = -1; rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.segments[0].end = 0; rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.segments[0].start = std::numeric_limits<double>::quiet_NaN(); rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.segments[0].text = ""; rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.segments[0].text = std::string("\xc0\x80",2); rejects([&] { finish(pending, wrong); });
    wrong = good; wrong.segments = {{1, 1.5, "a"}, {.5,1,"b"}}; rejects([&] { finish(pending, wrong); });
    auto silence = good; silence.segments.clear(); require(finish(pending, silence).segments.empty(), "silence");
    BackendResponse failure{"job", "backend-a", false, false, {}, "backend failed"};
    require(finish(pending, failure).status == Status::failed, "backend failure");
    failure.error.clear(); rejects([&] { finish(pending, failure); });
    auto stopped = cancel(pending);
    require(stopped.status == Status::cancelled && cancel(stopped).status == Status::cancelled, "cancel idempotent");
    rejects([&] { finish(stopped, good); });
    rejects([&] { cancel(done); });
    auto bad_input = input; bad_input.audio.channels = 0; rejects([&] { start(bad_input); });
    bad_input = input; bad_input.audio.samples.pop_back(); bad_input.audio.channels=2; rejects([&] { start(bad_input); });
    bad_input = input; bad_input.audio.samples[0] = std::numeric_limits<float>::infinity(); rejects([&] { start(bad_input); });
    bad_input = input; bad_input.language = ""; rejects([&] { start(bad_input); });
}
