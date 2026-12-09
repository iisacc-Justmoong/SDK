#include <iiTextServices>
#include <iostream>
#include <string>

using namespace ii::text;
static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::cerr << __LINE__ << ": " #condition "\n"; ++failures; } } while (false)

int main() {
    SearchRequest request{"Caf\xC3\xA9 cafe\xCC\x81 CAF\xC3\x89", "caf\xC3\xA9", {}, {"fr", false, true, false, 0}};
    auto found = search(request);
    CHECK(found.error == Error::none);
    CHECK(found.matches.size() == 3);
    if (found.matches.size() == 3) {
        CHECK(found.matches[0].range.begin == 0 && found.matches[0].range.end == 5);
        CHECK(found.matches[1].original == "cafe\xCC\x81");
    }

    request = {"I \xC4\xB1 i \xC4\xB0", "i", {}, {"tr", false, true, false, 0}};
    found = search(request);
    CHECK(found.error == Error::none && found.matches.size() == 2);
    if (found.matches.size() == 2) CHECK(found.matches[0].original == "i" && found.matches[1].original == "\xC4\xB0");

    request = {"\xF0\x9F\x98\x80 cat scatter CAT", "cat", {}, {"en", false, true, true, 0}};
    found = search(request);
    CHECK(found.error == Error::none && found.matches.size() == 2);
    if (found.matches.size() == 2) CHECK(found.matches[0].range.begin == 5 && found.matches[1].original == "CAT");
    request.range = Range{6, request.text.size()};
    found = search(request);
    CHECK(found.error == Error::none && found.matches.size() == 1 && found.matches[0].original == "CAT");
    request.range = Range{1, request.text.size()};
    CHECK(search(request).error == Error::invalid_range);
    request.range.reset();
    request.options.limit = 1;
    CHECK(search(request).matches.size() == 1);
    auto plan = plan_replacements(request, "dog", "rev-42");
    CHECK(plan.error == Error::none && plan.revision == "rev-42" && plan.replacements.size() == 1);
    if (!plan.replacements.empty()) CHECK(plan.replacements[0].original == "cat" && plan.replacements[0].replacement == "dog");
    CHECK(plan_replacements(request, std::string("\xff", 1), "r").error == Error::invalid_utf8);

    request.query.clear();
    CHECK(search(request).error == Error::empty_query);
    request.query = "a";
    request.text = std::string("\xff", 1);
    CHECK(search(request).error == Error::invalid_utf8);

    request = {"resume r\xC3\xA9sum\xC3\xA9", "resume", {}, {"en", false, false, false, 0}};
    CHECK(search(request).matches.size() == 2);
    request.options.diacritic_sensitive = true;
    CHECK(search(request).matches.size() == 1);

    // A match starting at the selected range must not be hidden by an overlapping
    // match that began outside it; word boundaries still use the full snapshot.
    request = {"aaa", "aa", Range{1, 3}, {"en", false, true, false, 0}};
    found = search(request);
    CHECK(found.error == Error::none && found.matches.size() == 1 && found.matches[0].range.begin == 1);
    request = {"Cafe CAFÉ café", "cafe", {}, {"fr", true, false, false, 0}};
    found = search(request);
    CHECK(found.error == Error::none && found.matches.size() == 1 && found.matches[0].original == "café");
    request.options.locale = "en_US";
    CHECK(search(request).error == Error::invalid_locale);
    request = {"가 가 각", "가", {}, {"ko", false, true, false, 0}};
    found = search(request);
    CHECK(found.error == Error::none && found.matches.size() == 2);
    if (found.matches.size() == 2) CHECK(found.matches[0].range.begin == 0 && found.matches[1].original == "가");
    request = {"Aaa", "aa", {}, {"en", true, true, false, 0}};
    found = search(request);
    CHECK(found.error == Error::none && found.matches.size() == 1 && found.matches[0].range.begin == 1);

    SuggestRequest words{"speling", {"spieling", "spelling", "selling", "other"}, "en", 2, 8, false};
    auto suggestions = suggest(words);
    CHECK(suggestions.error == Error::none && !suggestions.correct && !suggestions.suggestions.empty());
    if (!suggestions.suggestions.empty()) CHECK(suggestions.suggestions[0].word == "spelling" && suggestions.suggestions[0].distance == 1);
    words.word = "CAF\xC3\x89";
    words.dictionary = {"cafe\xCC\x81"};
    suggestions = suggest(words);
    CHECK(suggestions.error == Error::none && suggestions.correct && suggestions.suggestions.empty());
    words.word = "i";
    words.dictionary = {"\xC4\xB0", "I"};
    words.locale = "tr";
    CHECK(suggest(words).correct);
    words.dictionary = {std::string("\xff", 1)};
    CHECK(suggest(words).error == Error::invalid_utf8);
    return failures ? 1 : 0;
}
