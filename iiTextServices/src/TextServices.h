#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace ii::text {

// Errors are values: malformed input or unavailable ICU data never changes a document.
enum class Error { none, invalid_utf8, invalid_range, invalid_locale, empty_query, invalid_argument, backend };

// Half-open offsets into the exact UTF-8 snapshot supplied by the caller.
struct Range { std::size_t begin = 0; std::size_t end = 0; };

// All options are explicit and independent of the process locale. Zero limit means unlimited.
struct SearchOptions {
    std::string locale = "und";
    bool case_sensitive = false;
    bool diacritic_sensitive = true;
    bool whole_word = false;
    std::size_t limit = 0;
};

// Owns a snapshot and optional UTF-8 byte range; omitted range selects the whole snapshot.
struct SearchRequest {
    std::string text;
    std::string query;
    std::optional<Range> range;
    SearchOptions options;
};

// Owns the exact matched bytes so a host can validate a later edit.
struct Match { Range range; std::string original; };
// Successful results own ordered matches; on failure the list is empty and message explains why.
struct SearchResult { Error error = Error::none; std::string message; std::vector<Match> matches; };

// A replacement is only a proposal; no operation in this module applies it.
struct Replacement { Range range; std::string original; std::string replacement; };
// Revision and edits describe one snapshot. The host verifies them before its atomic transaction.
struct PlanResult {
    Error error = Error::none;
    std::string message;
    std::string revision;
    std::vector<Replacement> replacements;
};

// The caller owns and supplies the dictionary; the service performs no file or network access.
struct SuggestRequest {
    std::string word;
    std::vector<std::string> dictionary;
    std::string locale = "und";
    std::size_t max_distance = 2;
    std::size_t limit = 8;
    bool ignore_diacritics = false;
};
// Distance counts normalized Unicode scalar edits; word is an owned original dictionary entry.
struct Suggestion { std::string word; std::size_t distance = 0; };
// Correct words produce no suggestions; an error never returns partial candidates.
struct SuggestResult {
    Error error = Error::none;
    std::string message;
    bool correct = false;
    std::vector<Suggestion> suggestions;
};

// Searches without mutating the snapshot. Results and errors are owned values; no callbacks run.
// The supplied locale determines linguistic comparison and word boundaries. Calls are thread-safe.
[[nodiscard]] SearchResult search(const SearchRequest& request);

// Plans one atomic host transaction against revision and original bytes; the host applies it.
// Invalid replacement UTF-8 fails the complete request; partial plans are never returned.
[[nodiscard]] PlanResult plan_replacements(const SearchRequest& request,
                                           const std::string& replacement,
                                           const std::string& revision);

// Ranks the supplied lexicon by normalized Unicode scalar edit distance, without auto-correction.
// A correct word returns no alternatives. Invalid input yields an error and no partial results.
[[nodiscard]] SuggestResult suggest(const SuggestRequest& request);
} // namespace ii::text
