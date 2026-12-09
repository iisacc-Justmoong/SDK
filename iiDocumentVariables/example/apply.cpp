#include <iiDocumentVariables>
// The application validates the revision and commits these assignments itself.
int main() {
    ii::variables::Request request;
    request.definitions = {{"title", ii::variables::Type::text}};
    request.bindings = {{"title", "layer:1"}};
    request.values = {{"title", std::string("Example")}};
    return ii::variables::apply(request).error == ii::variables::Error::none ? 0 : 1;
}
