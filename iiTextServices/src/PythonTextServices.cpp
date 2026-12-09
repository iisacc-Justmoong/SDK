#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include "TextServices.h"

#include <exception>
#include <memory>
#include <string>

namespace {
using PyRef = std::unique_ptr<PyObject, decltype(&Py_DecRef)>;

// Each bridge owns temporary references until Python accepts them. No borrowed reference escapes.
PyObject* failure(ii::text::Error error, const std::string& message) {
    PyErr_Format(error == ii::text::Error::backend ? PyExc_RuntimeError : PyExc_ValueError,
                 "%s (error %d)", message.c_str(), static_cast<int>(error));
    return nullptr;
}

bool options(ii::text::SearchRequest& request, const char* locale, int case_sensitive,
             int diacritics, int whole, Py_ssize_t begin, Py_ssize_t end, Py_ssize_t limit) {
    if (begin < 0 || end < -1 || limit < 0) {
        PyErr_SetString(PyExc_ValueError, "range and limit must be nonnegative");
        return false;
    }
    request.options = {locale, case_sensitive != 0, diacritics != 0, whole != 0,
                       static_cast<std::size_t>(limit)};
    request.range = ii::text::Range{static_cast<std::size_t>(begin),
        end == -1 ? request.text.size() : static_cast<std::size_t>(end)};
    return true;
}

PyObject* matches(const std::vector<ii::text::Match>& items) {
    PyRef list(PyList_New(static_cast<Py_ssize_t>(items.size())), &Py_DecRef);
    if (!list) return nullptr;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto& item = items[i];
        PyObject* row = Py_BuildValue("{s:n,s:n,s:s#}", "begin", static_cast<Py_ssize_t>(item.range.begin),
                                      "end", static_cast<Py_ssize_t>(item.range.end), "original",
                                      item.original.data(), static_cast<Py_ssize_t>(item.original.size()));
        if (!row) return nullptr;
        PyList_SET_ITEM(list.get(), static_cast<Py_ssize_t>(i), row);
    }
    return list.release();
}

// Python supplies all arguments; the C++ service owns the resulting snapshot copies.
PyObject* search(PyObject*, PyObject* args) {
    const char *text, *query, *locale;
    Py_ssize_t text_size, query_size, begin, end, limit;
    int cs, ds, whole;
    if (!PyArg_ParseTuple(args, "s#s#spppnnn", &text, &text_size, &query, &query_size,
                          &locale, &cs, &ds, &whole, &begin, &end, &limit)) return nullptr;
    try {
        ii::text::SearchRequest request{std::string(text, text_size), std::string(query, query_size), {}, {}};
        if (!options(request, locale, cs, ds, whole, begin, end, limit)) return nullptr;
        auto result = ii::text::search(request);
        if (result.error != ii::text::Error::none) return failure(result.error, result.message);
        return matches(result.matches);
    } catch (const std::exception& error) { PyErr_SetString(PyExc_RuntimeError, error.what()); return nullptr; }
}

PyObject* plan(PyObject*, PyObject* args) {
    const char *text, *query, *replacement, *revision, *locale;
    Py_ssize_t text_size, query_size, replacement_size, revision_size, begin, end, limit;
    int cs, ds, whole;
    if (!PyArg_ParseTuple(args, "s#s#s#s#spppnnn", &text, &text_size, &query, &query_size,
                          &replacement, &replacement_size, &revision, &revision_size, &locale,
                          &cs, &ds, &whole, &begin, &end, &limit)) return nullptr;
    try {
        ii::text::SearchRequest request{std::string(text, text_size), std::string(query, query_size), {}, {}};
        if (!options(request, locale, cs, ds, whole, begin, end, limit)) return nullptr;
        auto result = ii::text::plan_replacements(request, std::string(replacement, replacement_size),
                                                  std::string(revision, revision_size));
        if (result.error != ii::text::Error::none) return failure(result.error, result.message);
        PyRef list(PyList_New(static_cast<Py_ssize_t>(result.replacements.size())), &Py_DecRef);
        if (!list) return nullptr;
        for (std::size_t i = 0; i < result.replacements.size(); ++i) {
            const auto& item = result.replacements[i];
            PyObject* row = Py_BuildValue("{s:n,s:n,s:s#,s:s#}",
                "begin", static_cast<Py_ssize_t>(item.range.begin), "end", static_cast<Py_ssize_t>(item.range.end),
                "original", item.original.data(), static_cast<Py_ssize_t>(item.original.size()),
                "replacement", item.replacement.data(), static_cast<Py_ssize_t>(item.replacement.size()));
            if (!row) return nullptr;
            PyList_SET_ITEM(list.get(), static_cast<Py_ssize_t>(i), row);
        }
        return Py_BuildValue("{s:s#,s:N}", "revision", result.revision.data(),
                             static_cast<Py_ssize_t>(result.revision.size()), "replacements", list.release());
    } catch (const std::exception& error) { PyErr_SetString(PyExc_RuntimeError, error.what()); return nullptr; }
}

PyObject* suggest(PyObject*, PyObject* args) {
    const char *word, *locale;
    Py_ssize_t word_size, max_distance, limit;
    int strip;
    PyObject* dictionary;
    if (!PyArg_ParseTuple(args, "s#Osnnp", &word, &word_size, &dictionary, &locale,
                          &max_distance, &limit, &strip)) return nullptr;
    if (max_distance < 0 || limit < 0) { PyErr_SetString(PyExc_ValueError, "distance and limit must be nonnegative"); return nullptr; }
    PyRef entries(PySequence_Fast(dictionary, "dictionary must be a sequence"), &Py_DecRef);
    if (!entries) return nullptr;
    try {
        ii::text::SuggestRequest request;
        request.word.assign(word, word_size);
        request.locale = locale;
        request.max_distance = static_cast<std::size_t>(max_distance);
        request.limit = static_cast<std::size_t>(limit);
        request.ignore_diacritics = strip != 0;
        const auto count = PySequence_Fast_GET_SIZE(entries.get());
        request.dictionary.reserve(static_cast<std::size_t>(count));
        for (Py_ssize_t i = 0; i < count; ++i) {
            Py_ssize_t size = 0;
            const char* entry = PyUnicode_AsUTF8AndSize(PySequence_Fast_GET_ITEM(entries.get(), i), &size);
            if (!entry) return nullptr;
            request.dictionary.emplace_back(entry, static_cast<std::size_t>(size));
        }
        auto result = ii::text::suggest(request);
        if (result.error != ii::text::Error::none) return failure(result.error, result.message);
        PyRef list(PyList_New(static_cast<Py_ssize_t>(result.suggestions.size())), &Py_DecRef);
        if (!list) return nullptr;
        for (std::size_t i = 0; i < result.suggestions.size(); ++i) {
            const auto& candidate = result.suggestions[i];
            PyObject* row = Py_BuildValue("{s:s#,s:n}", "word", candidate.word.data(),
                static_cast<Py_ssize_t>(candidate.word.size()), "distance", static_cast<Py_ssize_t>(candidate.distance));
            if (!row) return nullptr;
            PyList_SET_ITEM(list.get(), static_cast<Py_ssize_t>(i), row);
        }
        return Py_BuildValue("{s:O,s:N}", "correct", result.correct ? Py_True : Py_False, "suggestions", list.release());
    } catch (const std::exception& error) { PyErr_SetString(PyExc_RuntimeError, error.what()); return nullptr; }
}

PyMethodDef methods[] = {
    {"search", search, METH_VARARGS, "Search a snapshot."},
    {"plan_replacements", plan, METH_VARARGS, "Create an unapplied replacement plan."},
    {"suggest", suggest, METH_VARARGS, "Suggest from the supplied dictionary."},
    {nullptr, nullptr, 0, nullptr}
};
PyModuleDef module = {PyModuleDef_HEAD_INIT, "_iitextservices", nullptr, -1, methods, nullptr, nullptr, nullptr, nullptr};
} // namespace

PyMODINIT_FUNC PyInit__iitextservices() { return PyModule_Create(&module); }
