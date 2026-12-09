import sys

sys.path[:0] = sys.argv[1:3]
import iiTextServices as text


def main():
    found = text.search("😀 Café cafe\u0301", "CAFÉ", locale="fr")
    assert [(m["begin"], m["end"]) for m in found] == [(5, 10), (11, 17)]
    assert found[1]["original"] == "cafe\u0301"
    assert len(text.search("cat scatter CAT", "cat", locale="en", whole_word=True)) == 2
    plan = text.plan_replacements("one ONE", "one", "two", "r1", locale="en")
    assert plan["revision"] == "r1" and len(plan["replacements"]) == 2
    assert plan["replacements"][1]["original"] == "ONE"
    assert plan["replacements"][1]["replacement"] == "two"
    candidates = text.suggest("speling", ["spelling", "other"], locale="en")
    assert not candidates["correct"] and candidates["suggestions"][0]["word"] == "spelling"
    assert text.suggest("CAFÉ", ["cafe\u0301"], locale="fr")["correct"]
    try:
        text.search("😀", "x", start=1)
    except ValueError:
        pass
    else:
        raise AssertionError("byte offsets inside UTF-8 characters must be rejected")


if __name__ == "__main__":
    main()
