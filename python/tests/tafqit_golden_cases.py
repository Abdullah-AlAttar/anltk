"""Numbers and option sets whose tafqit output is pinned in data/tafqit_golden.tsv.

Regenerate after an intended change, then review the diff:
    .venv/bin/python python/tests/tafqit_golden_cases.py > python/tests/data/tafqit_golden.tsv
"""
import anltk

NOUNS = {"book": ["كتاب", "كتابان", "كتب", "كتابًا"],
         "girl": ["بنت", "بنتان", "بنات", "بنتًا"]}
OPTION_SETS = {
    "plain": {}, "feminine": {"is_feminine": True},
    "genitive": {"is_genitive": True},
    "followup": {"has_followup_text": True}, "miah": {"use_miah": True},
    "split": {"split_hundred": True}, "comma": {"use_comma": True},
    "legal": {"use_legal_form": True}, "billion": {"use_billion": True},
    "book": {"subjects": NOUNS["book"]},
    "girl": {"subjects": NOUNS["girl"], "is_feminine": True},
}


def numbers():
    values = set(range(131)) | set(range(198, 213)) | {800, 801, 808, 818, 999}
    for k in (3, 6, 9, 12, 15, 18):
        p = 10**k
        values.update({p - 1, p, p + 1, p + 2, p + 18, 2 * p, 2 * p + 1, 2 * p + 2,
                       8 * p, 11 * p, 101 * p, 102 * p, 201 * p, 205 * p})
    values.update({2200, 8008, 18018, 101101, 102010, 200005, 800800, 15000120,
                   123456789, 1101101000})
    return sorted(v for v in values if v < 2**63)


def lines():
    for name, kwargs in OPTION_SETS.items():
        opts = anltk.TafqitOptions(**kwargs)
        for number in numbers():
            yield f"{name}\t{number}\t{anltk.tafqit(number, opts)}"


if __name__ == "__main__":
    print("\n".join(lines()))
