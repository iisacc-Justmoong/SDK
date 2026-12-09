#include "TextServices.h"

#include <iiSDKCore/Core/Text/Utf8.h>
#include <unicode/ubrk.h>
#include <unicode/uchar.h>
#include <unicode/ucol.h>
#include <unicode/uloc.h>
#include <unicode/unorm2.h>
#include <unicode/usearch.h>
#include <unicode/ustring.h>
#include <unicode/utf16.h>
#include <unicode/utf8.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <numeric>
#include <set>
#include <string_view>
#include <utility>

namespace ii::text {
namespace {

// ICU handles are local to one request. Their deleters release only that request's resources.
using Collator = std::unique_ptr<UCollator, decltype(&ucol_close)>;
using Searcher = std::unique_ptr<UStringSearch, decltype(&usearch_close)>;
using Breaks = std::unique_ptr<UBreakIterator, decltype(&ubrk_close)>;

// Convert only a complete BCP 47 tag; do not consult the process default locale.
bool locale_id(const std::string& tag, std::string& result) {
    if (tag.empty() || tag.find('\0') != std::string::npos || tag.size() > INT32_MAX) return false;
    std::array<char, ULOC_FULLNAME_CAPACITY> buffer{};
    UErrorCode status = U_ZERO_ERROR;
    int32_t parsed = 0;
    const int32_t length = uloc_forLanguageTag(tag.c_str(), buffer.data(),
                                               static_cast<int32_t>(buffer.size()), &parsed, &status);
    if (U_FAILURE(status) || parsed != static_cast<int32_t>(tag.size()) || length < 0 ||
        length >= static_cast<int32_t>(buffer.size())) return false;
    result.assign(buffer.data(), static_cast<std::size_t>(length));
    // ICU represents the root locale as an empty ID. Passing "root" keeps it explicit.
    if (result.empty()) result = "root";
    return true;
}

// Maps UTF-16 boundaries back to source UTF-8 bytes; surrogate interiors are marked invalid.
struct ConvertedText {
    std::vector<UChar> utf16;
    std::vector<std::size_t> byte_offsets;
};
constexpr auto invalid_offset = std::numeric_limits<std::size_t>::max();

bool convert(std::string_view text, ConvertedText& result) {
    if (text.size() > INT32_MAX || !ii::core::valid_utf8(text)) return false;
    UErrorCode status = U_ZERO_ERROR;
    int32_t length = 0;
    u_strFromUTF8(nullptr, 0, &length, text.data(), static_cast<int32_t>(text.size()), &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status)) return false;
    status = U_ZERO_ERROR;
    result.utf16.resize(static_cast<std::size_t>(length) + 1);
    u_strFromUTF8(result.utf16.data(), length + 1, nullptr, text.data(),
                  static_cast<int32_t>(text.size()), &status);
    if (U_FAILURE(status)) return false;
    result.utf16.resize(static_cast<std::size_t>(length));
    result.byte_offsets.clear();
    result.byte_offsets.reserve(static_cast<std::size_t>(length) + 1);
    result.byte_offsets.push_back(0);
    int32_t index = 0;
    while (index < static_cast<int32_t>(text.size())) {
        UChar32 scalar = 0;
        U8_NEXT(text.data(), index, static_cast<int32_t>(text.size()), scalar);
        if (scalar < 0) return false;
        if (U16_LENGTH(scalar) == 2) result.byte_offsets.push_back(invalid_offset);
        result.byte_offsets.push_back(static_cast<std::size_t>(index));
    }
    return true;
}

bool byte_boundary(const std::string& text, std::size_t position) {
    return position <= text.size() && (position == text.size() ||
           (static_cast<unsigned char>(text[position]) & 0xc0U) != 0x80U);
}

// Lowercase with the requested language before folding; NFD makes equivalent spellings comparable.
bool normalized_word(const ConvertedText& input, const std::string& locale, bool strip_marks,
                     std::vector<UChar32>& output) {
    UErrorCode status = U_ZERO_ERROR;
    const int32_t size = static_cast<int32_t>(input.utf16.size());
    int32_t n = u_strToLower(nullptr, 0, input.utf16.data(), size, locale.c_str(), &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status)) return false;
    status = U_ZERO_ERROR;
    std::vector<UChar> lowered(static_cast<std::size_t>(n) + 1);
    u_strToLower(lowered.data(), n + 1, input.utf16.data(), size, locale.c_str(), &status);
    if (U_FAILURE(status)) return false;
    status = U_ZERO_ERROR;
    int32_t folded_size = u_strFoldCase(nullptr, 0, lowered.data(), n, U_FOLD_CASE_DEFAULT, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status)) return false;
    status = U_ZERO_ERROR;
    std::vector<UChar> folded(static_cast<std::size_t>(folded_size) + 1);
    u_strFoldCase(folded.data(), folded_size + 1, lowered.data(), n, U_FOLD_CASE_DEFAULT, &status);
    if (U_FAILURE(status)) return false;
    const UNormalizer2* normalizer = unorm2_getNFDInstance(&status);
    if (U_FAILURE(status)) return false;
    status = U_ZERO_ERROR;
    int32_t normalized_size = unorm2_normalize(normalizer, folded.data(), folded_size, nullptr, 0, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status)) return false;
    status = U_ZERO_ERROR;
    std::vector<UChar> normalized(static_cast<std::size_t>(normalized_size) + 1);
    unorm2_normalize(normalizer, folded.data(), folded_size, normalized.data(), normalized_size + 1, &status);
    if (U_FAILURE(status)) return false;
    output.clear();
    for (int32_t index = 0; index < normalized_size;) {
        UChar32 scalar = 0;
        U16_NEXT(normalized.data(), index, normalized_size, scalar);
        const auto category = u_charType(scalar);
        if (strip_marks && (category == U_NON_SPACING_MARK || category == U_COMBINING_SPACING_MARK ||
                            category == U_ENCLOSING_MARK)) continue;
        output.push_back(scalar);
    }
    return true;
}

// Two rows bound auxiliary memory; callers own the input and receive a scalar distance.
std::size_t distance(const std::vector<UChar32>& left, const std::vector<UChar32>& right) {
    const auto* a = &left;
    const auto* b = &right;
    if (b->size() > a->size()) std::swap(a, b);
    std::vector<std::size_t> previous(b->size() + 1), current(b->size() + 1);
    std::iota(previous.begin(), previous.end(), 0);
    for (std::size_t i = 0; i < a->size(); ++i) {
        current[0] = i + 1;
        for (std::size_t j = 0; j < b->size(); ++j) {
            current[j + 1] = std::min({current[j] + 1, previous[j + 1] + 1,
                                       previous[j] + ((*a)[i] == (*b)[j] ? 0U : 1U)});
        }
        previous.swap(current);
    }
    return previous.back();
}
} // namespace

SearchResult search(const SearchRequest& request) {
    if (request.query.empty()) return {Error::empty_query, "query must not be empty", {}};
    ConvertedText text, query;
    if (!convert(request.text, text) || !convert(request.query, query))
        return {Error::invalid_utf8, "text or query is not valid UTF-8 or exceeds ICU limits", {}};
    const auto range = request.range.value_or(Range{0, request.text.size()});
    if (range.begin > range.end || !byte_boundary(request.text, range.begin) ||
        !byte_boundary(request.text, range.end))
        return {Error::invalid_range, "range must use ordered UTF-8 character boundaries", {}};
    std::string locale;
    if (!locale_id(request.options.locale, locale)) return {Error::invalid_locale, "invalid BCP 47 locale", {}};
    if (text.utf16.empty() || range.begin == range.end) return {};

    UErrorCode status = U_ZERO_ERROR;
    Collator collator(ucol_open(locale.c_str(), &status), &ucol_close);
    if (U_FAILURE(status) || !collator) return {Error::backend, "unable to create ICU collator", {}};
    const auto strength = request.options.diacritic_sensitive
        ? (request.options.case_sensitive ? UCOL_TERTIARY : UCOL_SECONDARY) : UCOL_PRIMARY;
    ucol_setStrength(collator.get(), strength);
    status = U_ZERO_ERROR;
    ucol_setAttribute(collator.get(), UCOL_NORMALIZATION_MODE, UCOL_ON, &status);
    ucol_setAttribute(collator.get(), UCOL_CASE_LEVEL,
                      request.options.case_sensitive && !request.options.diacritic_sensitive ? UCOL_ON : UCOL_OFF,
                      &status);
    if (U_FAILURE(status)) return {Error::backend, "unable to configure ICU collation", {}};
    Breaks breaks(nullptr, &ubrk_close);
    if (request.options.whole_word) {
        breaks.reset(ubrk_open(UBRK_WORD, locale.c_str(), text.utf16.data(),
                               static_cast<int32_t>(text.utf16.size()), &status));
        if (U_FAILURE(status) || !breaks) return {Error::backend, "unable to create word iterator", {}};
    }
    Searcher finder(usearch_openFromCollator(query.utf16.data(), static_cast<int32_t>(query.utf16.size()),
                                            text.utf16.data(), static_cast<int32_t>(text.utf16.size()),
                                            collator.get(), nullptr, &status), &usearch_close);
    if (U_FAILURE(status) || !finder) return {Error::backend, "unable to create ICU search", {}};
    // Examine overlapping candidates so a rejected candidate cannot hide the next valid one.
    // Only accepted results are non-overlapping, relative to the selected byte range.
    usearch_setAttribute(finder.get(), USEARCH_OVERLAP, USEARCH_ON, &status);
    const auto boundary = std::find(text.byte_offsets.begin(), text.byte_offsets.end(), range.begin);
    if (boundary == text.byte_offsets.end()) return {Error::invalid_range, "range is not a scalar boundary", {}};
    const auto start16 = static_cast<int32_t>(std::distance(text.byte_offsets.begin(), boundary));
    SearchResult result;
    for (int32_t pos = usearch_following(finder.get(), start16, &status); pos != USEARCH_DONE && U_SUCCESS(status);
         pos = usearch_next(finder.get(), &status)) {
        const int32_t end = pos + usearch_getMatchedLength(finder.get());
        if (pos < 0 || end <= pos || static_cast<std::size_t>(end) >= text.byte_offsets.size())
            return {Error::backend, "ICU returned an invalid match", {}};
        const auto begin_byte = text.byte_offsets[static_cast<std::size_t>(pos)];
        const auto end_byte = text.byte_offsets[static_cast<std::size_t>(end)];
        if (begin_byte == invalid_offset || end_byte == invalid_offset)
            return {Error::backend, "ICU returned a partial Unicode scalar", {}};
        if (begin_byte < range.begin || end_byte > range.end) continue;
        if (!result.matches.empty() && begin_byte < result.matches.back().range.end) continue;
        if (breaks && (!ubrk_isBoundary(breaks.get(), pos) || !ubrk_isBoundary(breaks.get(), end))) continue;
        // ICU string search can return primary-strength candidates that differ at
        // CASE_LEVEL; verify the complete candidate with the configured collator.
        if (ucol_strcoll(collator.get(), query.utf16.data(), static_cast<int32_t>(query.utf16.size()),
                         text.utf16.data() + pos, end - pos) != UCOL_EQUAL) continue;
        result.matches.push_back({{begin_byte, end_byte}, request.text.substr(begin_byte, end_byte - begin_byte)});
        if (request.options.limit && result.matches.size() >= request.options.limit) break;
    }
    if (U_FAILURE(status)) return {Error::backend, "ICU search failed", {}};
    return result;
}

PlanResult plan_replacements(const SearchRequest& request, const std::string& replacement,
                             const std::string& revision) {
    if (!ii::core::valid_utf8(replacement)) return {Error::invalid_utf8, "replacement is not valid UTF-8", {}, {}};
    auto found = search(request);
    if (found.error != Error::none) return {found.error, std::move(found.message), {}, {}};
    PlanResult plan;
    plan.revision = revision;
    plan.replacements.reserve(found.matches.size());
    for (auto& match : found.matches)
        plan.replacements.push_back({match.range, std::move(match.original), replacement});
    return plan;
}

SuggestResult suggest(const SuggestRequest& request) {
    if (request.word.empty()) return {Error::invalid_argument, "word must not be empty", false, {}};
    std::string locale;
    if (!locale_id(request.locale, locale)) return {Error::invalid_locale, "invalid BCP 47 locale", false, {}};
    ConvertedText word;
    if (!convert(request.word, word)) return {Error::invalid_utf8, "word is not valid UTF-8", false, {}};
    std::vector<UChar32> normalized;
    if (!normalized_word(word, locale, request.ignore_diacritics, normalized))
        return {Error::backend, "unable to normalize word", false, {}};
    SuggestResult result;
    std::set<std::string> seen;
    for (const auto& entry : request.dictionary) {
        if (entry.empty()) return {Error::invalid_argument, "dictionary entry must not be empty", false, {}};
        ConvertedText candidate;
        if (!convert(entry, candidate)) return {Error::invalid_utf8, "dictionary entry is not valid UTF-8", false, {}};
        std::vector<UChar32> comparable;
        if (!normalized_word(candidate, locale, request.ignore_diacritics, comparable))
            return {Error::backend, "unable to normalize dictionary entry", false, {}};
        const auto d = distance(normalized, comparable);
        if (d == 0) result.correct = true;
        else if (d <= request.max_distance && seen.insert(entry).second) result.suggestions.push_back({entry, d});
    }
    if (result.correct) { result.suggestions.clear(); return result; }
    std::sort(result.suggestions.begin(), result.suggestions.end(), [](const auto& a, const auto& b) {
        return a.distance != b.distance ? a.distance < b.distance : a.word < b.word;
    });
    if (request.limit && result.suggestions.size() > request.limit) result.suggestions.resize(request.limit);
    return result;
}
} // namespace ii::text
