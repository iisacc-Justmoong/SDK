#include <iiAudioProcessing>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace iiAudioProcessing;
namespace {
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
void near(double actual, double expected, const char* message) { require(std::abs(actual - expected) < 1e-12, message); }
template<class F> void rejects(F f) { bool failed = false; try { f(); } catch (const std::exception&) { failed = true; } require(failed, "expected rejection"); }
}
int main() {
    // Overlapping four-frame fades preserve a constant signal at each endpoint.
    MixRequest cross{4, 1, {{std::vector<double>(4, 1.0), 0, 1.0, 0, 4},
                            {std::vector<double>(4, 1.0), 0, 1.0, 4, 0}}};
    auto result = mix(cross);
    require(result.frames == 4 && result.channels == 1 && result.samples.size() == 4, "shape");
    for (double sample : result.samples) near(sample, 1.0, "crossfade");
    require(mix(cross).samples == result.samples, "determinism");

    // Negative and right-edge placement crop by frame, never by raw sample.
    MixRequest stereo{3, 2, {{{1, 2, 3, 4, 5, 6}, -1, .5, 0, 0},
                              {{10, 20, 30, 40}, 2, .1, 0, 0}}};
    require(mix(stereo).samples == std::vector<double>({1.5, 2.0, 2.5, 3.0, 1.0, 2.0}), "crop and gain");
    require(stereo.clips[0].samples.front() == 1, "input ownership");

    MixRequest overlap{3, 1, {{{1,1,1}, 0, 1, 3, 3}}};
    const auto faded = mix(overlap).samples;
    near(faded[0], 0, "overlap start"); near(faded[1], .25, "overlap middle"); near(faded[2], 0, "overlap end");
    auto norm = normalize_peak({-.25, .5, 0}, .8);
    near(norm.gain, 1.6, "gain"); near(norm.samples[0], -.4, "normalized negative");
    near(norm.input_peak, .5, "input peak"); near(norm.output_peak, .8, "output peak");
    auto silent = normalize_peak({0, 0}, .5);
    require(silent.samples == std::vector<double>({0, 0}) && silent.gain == 1, "silence");
    rejects([] { mix({1, 0, {}}); });
    rejects([] { mix({1, 2, {{{1}, 0, 1, 0, 0}}}); });
    rejects([] { mix({1, 1, {{{1}, 0, 1, 2, 0}}}); });
    rejects([] { mix({1, 1, {{{std::numeric_limits<double>::quiet_NaN()}, 0, 1, 0, 0}}}); });
    rejects([] { mix({1, 1, {{{1}, 0, std::numeric_limits<double>::infinity(), 0, 0}}}); });
    rejects([] { normalize_peak({1}, 0); });
    rejects([] { normalize_peak({1}, 1.1); });
    rejects([] { normalize_peak({std::numeric_limits<double>::infinity()}, .5); });
}
