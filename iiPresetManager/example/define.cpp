#include <iiPresetManager>
// Definition is a proposal; the host persists its returned catalog atomically.
int main() {
    auto result = ii::preset::define({}, {"grid", ii::preset::Kind::pattern, "Grid", "Pattern", "asset:grid"});
    return result.error == ii::preset::Error::none ? 0 : 1;
}
