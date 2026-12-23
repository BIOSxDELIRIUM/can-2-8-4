#!/usr/bin/env python3
"""A test plan in which every pair of settings meets: 22 cases for up to 9 options with up to 4 values each.

    python3 src/pairwise.py browser=chrome,firefox,safari,edge system=mac,linux,windows theme=light,dark language=en,ru,de,ja

Trying everything would take 4^9 = 262144 cases. Any two values of any two options appear together in at least one of these 22 rows,
and for 8 or 9 options with 4 values no plan with fewer rows exists: that is what this repository proves.
Prints one case per line as JSON, so that a loop or a parametrized test can read it. From Python: from pairwise import cases
"""
import json, random, sys

ROWS = sorted({word[i:] + word[:i] for word in ("331020132", "030123221", "110110110", "000000000") for i in range(9)})   # data/upper_22.txt


def cases(options):
    """options: {name: [values]}, at most 9 names with 1 to 4 values. Repeated cases are dropped, so small option sets give fewer than 22."""
    if len(options) > 9 or any(not 1 <= len(v) <= 4 for v in options.values()):
        raise ValueError("at most 9 options with 1 to 4 values each")
    out = []
    for row in ROWS:
        case = {name: values[int(x) % len(values)] for (name, values), x in zip(options.items(), row)}
        if case not in out: out.append(case)
    return out


def missing(options, plan):
    """Pairs of values that never meet in the plan. Empty for the plans made here."""
    names = list(options)
    return [(a, x, b, y) for i, a in enumerate(names) for b in names[i + 1:] for x in options[a] for y in options[b] if not any(c[a] == x and c[b] == y for c in plan)]


def selftest(tries=2000):
    """Option sets of every size: all pairs meet, never more than 22 cases, exactly 22 when all nine options have four values."""
    rnd = random.Random(1)
    for _ in range(tries):
        options = {f"option{i}": list("abcd")[:rnd.randint(1, 4)] for i in range(rnd.randint(1, 9))}; plan = cases(options)
        assert len(plan) <= 22 and not missing(options, plan), options
    assert len(ROWS) == len(cases({f"option{i}": list("abcd") for i in range(9)})) == 22
    return f"OK: {tries} random option sets, every pair meets, at most 22 cases"


if __name__ == "__main__":
    if sys.argv[1:] == ["selftest"]: sys.exit(print(selftest()))
    options = {name: values.split(",") for name, values in (arg.split("=", 1) for arg in sys.argv[1:])}
    if not options: sys.exit(__doc__)
    plan = cases(options); assert not missing(options, plan)
    for case in plan: print(json.dumps(case, ensure_ascii=False))
    total = 1
    for values in options.values(): total *= len(values)
    print(f"{len(plan)} cases instead of {total}; every pair of values meets", file=sys.stderr)
