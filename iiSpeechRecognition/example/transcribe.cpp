#include <iiSpeechRecognition>
#include <iostream>
int main() {
    using namespace iiSpeechRecognition;
    const auto job = start({"example", "application-backend", "en", {4, 1, {0, 0, 0, 0}}});
    // Replace this response with the selected backend's verified aligned output.
    const auto result = finish(job, {"example", "application-backend", true, true, {{0, .5, "example"}}, {}});
    std::cout << result.segments.front().text << '\n';
}
