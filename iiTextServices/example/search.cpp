#include <iiTextServices>

// A host can read the returned ranges without passing ownership of its document.
int main() {
    const ii::text::SearchRequest request{"One two one", "one"};
    const auto result = ii::text::search(request);
    return result.error == ii::text::Error::none && result.matches.size() == 2 ? 0 : 1;
}
