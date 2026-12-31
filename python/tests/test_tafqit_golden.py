from pathlib import Path

import tafqit_golden_cases as golden

GOLDEN = Path(__file__).parent / "data" / "tafqit_golden.tsv"


def test_tafqit_output_is_unchanged():
    expected = GOLDEN.read_text(encoding="utf-8").splitlines()
    actual = list(golden.lines())
    assert len(actual) == len(expected)
    different = [(e, a) for e, a in zip(expected, actual) if e != a]
    assert not different, f"{len(different)} lines differ, first: {different[:5]}"
