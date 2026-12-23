# CAN(2,8,4) = CAN(2,9,4) = 22: programs, logs and check

BIOS x Delirium Research Lab, 22 December 2026, version 1.

There is no covering array CA(21; 2, 8, 4) (strength 2, 8 columns, 4 symbols, 21 rows). With the explicit CA(22; 2, 9, 4) in `data/upper_22.txt` this gives CAN(2,8,4) = CAN(2,9,4) = 22, and CAN(2,k,4) ≥ 22 for every k ≥ 8. The note `NOTE.md` (also `NOTE.pdf`) gives the definition, the statement, how the search works, why it is complete, what the second program checks and what has to be trusted.

## Use it as a test plan

A covering array is a list of test cases. Nine options with four values each have 262,144 combinations; the 22 rows found here meet every pair of values at least once, and for 8 or 9 such options no shorter list exists.

    python3 src/pairwise.py browser=chrome,firefox,safari,edge system=mac,linux,windows theme=light,dark language=en,ru,de,ja

prints the cases, one JSON object per line. [NIST's studies](https://csrc.nist.gov/projects/automated-combinatorial-testing-for-software/combinatorial-methods-in-testing/interactions-involved-in-software-failures) found that most software failures are set off by one or two settings, fewer by three and more; so this is a strong first net, not a proof that nothing is broken.

We use it ourselves. Our agents run behind a guard that must refuse commands that read secrets and let ordinary ones through. Eight features of a command (the program, the path, how the path is written, pipes, redirects, prefixes, what follows, the wrapper) with four values each make 65,536 commands. 22 ordinary and 22 forbidden ones now run as a test in 0.3 seconds. The guard passed all 44. Two naive guards put in its place, one that looks for words and one that knows only the plain path, failed 27 and 12 of them.

## Check it

Requirements: bash, a C++17 compiler (clang++ or g++), Python 3.8+. No network, no other packages.

    ./verify_all.sh            # checksums, build, upper bound, sum of the 40 shard logs, collect.py on both runs  (< 1 min)
    ./verify_all.sh tests      # the same, then the published class counts for both programs                       (~1 min)
    ./verify_all.sh shard 17   # the same, then recompute one shard (any of 0..39) and compare with its log         (1-3 CPU min)
    ./verify_all.sh full       # the same, then recompute all 40 shards and collect them (~1.2 CPU h, resumable)

Each mode ends with `ALL CHECKS PASSED` and exit code 0. The summary of the full run is printed by step 3 and 4:

    shards, units, solutions: 40 214904 0   (expected: 40 214904 0)
    CA(21;2,8,4): shards 40, units 214904 of 214904, solutions 0, search cpu 4432.5 s
    CLASSES 0 ...
    DOUBLE COUNT OK

## Files

| path | what it is |
|---|---|
| `NOTE.md`, `NOTE.pdf` | the note (English, 4 pages) |
| `verify_all.sh` | one-command check, see above |
| `src/whole.cpp` | main search: all CA(N; 2, k, v) up to equivalence, no reduction, no published input |
| `src/indep.cpp` | second search, different algorithm and code: the non-uniform case through the 17-row reduction |
| `src/canon.cpp` | canonical form, classes, automorphism groups, labelled count (used by both) |
| `src/plant.cpp`, `src/planted_22x8.txt` | planted-solution test for `indep.cpp` |
| `src/tests.sh` | published class counts for both programs; `quick` leaves out the two long tests |
| `src/run.sh`, `src/collect.py` | resumable run by shards; completeness check, class count, double count |
| `src/estimate.py` | cost estimate from random shards |
| `src/pairwise.py` | the 22 rows as a test plan for up to 9 options with up to 4 values |
| `src/check_upper.py` | checker for a strength-2 covering array, independent of the search programs |
| `data/upper_22.txt` | the CA(22; 2, 9, 4) |
| `logs/whole_n21k8/` | the full run of `whole.cpp`: `shard_S.txt` and `classes_S.txt` for S = 0..39, `progress.log` |
| `logs/reduced_v4m17k7/` | the run of `indep.cpp` on the 17-row problem: 20 shards |
| `SEARCH.md` | when and where we looked for the same result by others |
| `SHA256SUMS` | checksums of every file above except itself |
| `LICENSE` | MIT for the code, CC BY 4.0 for the text and data |

A shard log ends with `SHARD s/40 work=<units> of 214904 solutions=<n>`; `INFO cpu=` gives its CPU time. The full run was made on GitHub-hosted Ubuntu runners (x86-64), the reduced run and the recomputation of shard 17 on an Apple M5 (arm64).

## How it was made

The programs, runs and texts were produced by AI agents (Anthropic Claude models) of the BIOS x Delirium Research Lab, and checked by the programs and tests listed here. No human has reviewed them.

## Cite

BIOS x Delirium Research Lab, *There is no covering array CA(21; 2, 8, 4): CAN(2,8,4) = CAN(2,9,4) = 22*, Zenodo, 2026, doi: (to be assigned).
