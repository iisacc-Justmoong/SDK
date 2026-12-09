#include <iiAudioProcessing>
#include <stdexcept>
int main() {
    iiAudioProcessing::MixRequest input{2,1,{{{.25,.5},0,1,0,0}}};
    auto normalized=iiAudioProcessing::normalize_peak(iiAudioProcessing::mix(input).samples,1.0);
    if (normalized.samples != std::vector<double>({.5,1.0})) throw std::runtime_error("installed audio API failed");
}
