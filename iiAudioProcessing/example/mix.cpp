#include <iiAudioProcessing>
#include <iostream>

int main() {
    iiAudioProcessing::MixRequest request{3, 1, {{{1.0, 1.0, 1.0}, 0, 0.5, 3, 0}}};
    const auto mixed = iiAudioProcessing::mix(request);
    const auto normalized = iiAudioProcessing::normalize_peak(mixed.samples, 0.8);
    for (double sample : normalized.samples) std::cout << sample << '\n';
}
