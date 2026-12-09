#include <iiAutomation>
// The host receives dispatch requests and calls the separately registered commands.
int main() {
    const auto plan = ii::automation::prepare({{"save", "1", {}}}, {{"save", "1", {}}}, ii::automation::FailurePolicy::stop);
    return plan.error == ii::automation::Error::none ? 0 : 1;
}
