"""Document-scoped text services. All ranges use UTF-8 byte offsets."""

import _iitextservices as _native


def search(text, query, *, locale="und", case_sensitive=False,
           diacritic_sensitive=True, whole_word=False, start=0, end=None, limit=0):
    """Return non-overlapping matches within the snapshot and optional byte range."""
    return _native.search(text, query, locale, case_sensitive, diacritic_sensitive,
                          whole_word, start, -1 if end is None else end, limit)


def plan_replacements(text, query, replacement, revision, *, locale="und",
                      case_sensitive=False, diacritic_sensitive=True,
                      whole_word=False, start=0, end=None, limit=0):
    """Return one unapplied edit plan; the host checks revision and original bytes."""
    return _native.plan_replacements(text, query, replacement, revision, locale,
                                     case_sensitive, diacritic_sensitive, whole_word,
                                     start, -1 if end is None else end, limit)


def suggest(word, dictionary, *, locale="und", max_distance=2, limit=8,
            ignore_diacritics=False):
    """Rank candidates from the supplied dictionary without changing the document."""
    if isinstance(dictionary, (str, bytes)):
        raise TypeError("dictionary must be a sequence of words")
    return _native.suggest(word, dictionary, locale, max_distance, limit, ignore_diacritics)
