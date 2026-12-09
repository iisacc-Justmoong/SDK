#include <iiDocumentVariables>
#include <iostream>
using namespace ii::variables;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; ++failures; } } while (false)

int main() {
    Request request;
    request.revision = "document-7";
    request.definitions = {{"title", Type::text}, {"visible", Type::visibility}, {"image", Type::image_reference}};
    request.bindings = {{"title", "t1"}, {"title", "t2"}, {"visible", "v1"}, {"image", "i1"}};
    request.values = {{"title", std::string("Hello")}, {"visible", true}, {"image", ImageReference{"asset:1"}}};
    auto result = apply(request);
    CHECK(result.error == Error::none && result.revision == "document-7" && result.assignments.size() == 4);
    CHECK(request.values.size() == 3);
    auto duplicate = request;
    duplicate.values.push_back({"title", std::string("World")});
    CHECK(apply(duplicate).error == Error::duplicate_value);
    duplicate.duplicate = DuplicatePolicy::first;
    auto first = apply(duplicate);
    CHECK(first.error == Error::none && std::get<std::string>(first.assignments[0].value) == "Hello");
    duplicate.duplicate = DuplicatePolicy::last;
    auto last = apply(duplicate);
    CHECK(last.error == Error::none && std::get<std::string>(last.assignments[0].value) == "World");
    duplicate.values.back().value = true;
    CHECK(apply(duplicate).error == Error::type_mismatch);
    auto missing = request;
    missing.values.pop_back();
    CHECK(apply(missing).error == Error::missing_value);
    missing.missing = MissingPolicy::keep_existing;
    auto kept = apply(missing);
    CHECK(kept.error == Error::none && kept.assignments.size() == 3 && kept.missing.size() == 1 && kept.missing[0] == "image");
    auto bad = request;
    bad.definitions.push_back({"title", Type::text});
    CHECK(apply(bad).error == Error::duplicate_definition);
    bad = request;
    bad.bindings.push_back({"visible", "t1"});
    CHECK(apply(bad).error == Error::duplicate_target);
    bad = request;
    bad.values.push_back({"unknown", std::string("X")});
    CHECK(apply(bad).error == Error::unknown_variable);
    bad = request;
    bad.values[2].value = ImageReference{""};
    CHECK(apply(bad).error == Error::invalid_input);
    bad = request;
    bad.bindings[0].variable = "unknown";
    CHECK(apply(bad).error == Error::unknown_variable);
    bad = request;
    bad.values[0].value = std::string("\xff", 1);
    CHECK(apply(bad).error == Error::invalid_input);
    return failures ? 1 : 0;
}
