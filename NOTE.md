---
title: "There is no covering array CA(21; 2, 8, 4): CAN(2,8,4) = CAN(2,9,4) = 22"
author: "BIOS x Delirium Research Lab"
date: "22 December 2026, version 1"
---

# There is no covering array CA(21; 2, 8, 4): CAN(2,8,4) = CAN(2,9,4) = 22

BIOS x Delirium Research Lab, 22 December 2026, version 1

**Abstract.** We show by exhaustive computer search that no covering array of strength 2 with 21 rows, 8 columns and 4 symbols exists. Together with an explicit array with 22 rows and 9 columns this gives CAN(2,8,4) = CAN(2,9,4) = 22, and raises the lower bound for CAN(2,k,4) from 21 to 22 for every k ≥ 8. The main search classifies all CA(21; 2, 8, 4), uniform or not, and uses no published result; it has 214,904 work units and finds no solution. A second program with a different algorithm and code decides the non-uniform case through a reduction to 17 rows and finds no solution either; with the classification of the uniform case by Kokkala et al. it reaches the same conclusion by a separate route. Programs, logs of every work unit and a one-command check are in the same deposit.

## 1. Definition and statement

A *covering array* CA(N; t, k, v) is an N × k array over an alphabet of v symbols in which every N × t subarray contains every t-tuple of symbols at least once as a row. The *covering array number* CAN(t, k, v) is the least N for which a CA(N; t, k, v) exists. Here t = 2 and v = 4: every two columns must show all 16 ordered pairs of symbols. Two arrays are *equivalent* if one is obtained from the other by permuting rows, permuting columns, and renaming the symbols inside each column separately.

Before this note, CAN(2,8,4) and CAN(2,9,4) were known to be 21 or 22. The lower bound 21 for 7 ≤ k ≤ 126 comes from the classification of small strength-2 covering arrays (Kokkala, Meagher, Naserasr, Nurmela, Östergård and Stevens, arXiv:1901.03594, J. Combin. Des. 28 (2020)) and the balanced covering arrays of Kampel, Hiess, Kotsireas and Simos (J. Combin. Des. 31 (2023)); the upper bound 22 for k = 9 is a known construction (it is a CITED row of the ca-tools table). Both are listed in the ca-tools table (doi:10.5281/zenodo.24168008), read on 22 December 2026.

**Theorem.** There is no CA(21; 2, 8, 4). Consequently CAN(2, k, 4) ≥ 22 for all k ≥ 8, and CAN(2, 8, 4) = CAN(2, 9, 4) = 22.

*Proof of the consequences.* Deleting columns from a covering array leaves a covering array, so a CA(21; 2, k, 4) with k ≥ 8 would contain a CA(21; 2, 8, 4). The file `data/upper_22.txt` is a CA(22; 2, 9, 4): its rows are the 9 cyclic shifts of each of `331020132`, `030123221`, the 3 distinct shifts of `110110110`, and `000000000` (9 + 9 + 3 + 1 = 22 rows). The checker `src/check_upper.py` verifies all 36 × 16 column-pair/symbol-pair combinations directly. Deleting a column gives a CA(22; 2, 8, 4). ∎

The statement "there is no CA(21; 2, 8, 4)" is the content of the computation described below.

## 2. The main search: all CA(21; 2, 8, 4) without reduction (`src/whole.cpp`)

The program lists every CA(N; 2, k, v) up to equivalence, for general N, k, v. For (21, 8, 4) it uses nothing from the literature: neither the classification of uniform arrays nor any reduction.

**Step 1: a set of rows per column.** In a CA(N; 2, k, v) every symbol of a column meets all v symbols of every other column, so it occurs at least v times; a rarest symbol of a column occurs at most ⌊N/v⌋ times (here 4 ≤ |S| ≤ 5). In every column i choose one rarest symbol and let S_i be the set of rows where it occurs. Two such sets satisfy |S_i ∩ S_j| ≥ 1 and |S_i \ S_j| ≥ v − 1 = 3, because the chosen symbol of column i must meet the chosen symbol of column j and the three other symbols of column j. Among all possible choices take one that minimises the total overlap T = Σ_{i<j} |S_i ∩ S_j|; such a choice exists because there are finitely many. Minimality gives a necessary condition: if C is another symbol class of column i of the same size as S_i, replacing S_i by C must not decrease T, so

(\*)  Σ_{j≠i} |C ∩ S_j| ≥ s_i := Σ_{j≠i} |S_i ∩ S_j|.

The v symbol classes of column i partition the rows, and each of them meets every S_j. If m classes have size |S_i|, summing over the classes gives m·s_i + (v − m)(k − 1) ≤ Σ_{j≠i} |S_j|; when |S_i| = ⌊N/v⌋ the class sizes force m ≥ v − (N mod v). These conditions, applied also to prefixes of the family with the unplaced columns bounded in the safe direction (each adds at least 1 to an overlap and at most ⌊N/v⌋ to a total), cut the list.

**Step 2: units.** The families (S_1, …, S_k) obeying these conditions are classified up to permutations of rows and columns by an orderly generation, one set at a time, with set sizes non-decreasing (this uses the freedom to permute columns). Each step keeps one representative per class, using a canonical form computed by individualisation and refinement; ties are always decided on the full family, so a hash collision cannot merge two families. Every prefix of an admissible family is admissible, so no family is lost. One class of families is one *work unit*. For (21, 8, 4) there are 214,904 units.

**Step 3: the columns.** Inside a unit, column i is the set S_i plus a partition of the remaining rows into v − 1 classes, each of size at least |S_i|, each meeting every S_j \ S_i, and obeying (\*). All such partitions are listed. Columns are then chosen one at a time, and every remaining list is filtered by the condition that the classes of two columns meet pairwise. Rows that agree in the family and in all columns chosen so far are interchangeable, so only one partition per orbit of these interchanges is tried. A full selection is a covering array, printed as a solution.

**Counting check.** Every solution is passed to an independent canonical-form program (`src/canon.cpp`, the least matrix over row orders compatible with an invariant colouring), which counts classes and automorphism groups. The search also adds up the number of *labelled* solutions it represents (by the sizes of the orbits it skips). The two numbers must agree exactly. In the case at hand there are no solutions, so this check is empty; it is effective in the tests (Section 4).

**Run.** The 214,904 units were dealt into 40 shards. All 40 ran on GitHub-hosted runners (Ubuntu, x86-64), four shards per job, on 22 December 2026; together they took 4432.5 s of CPU time. Each shard log ends with a line `SHARD s/40 work=<units> of 214904 solutions=<n>`. The 40 logs add up to 214,904 units and 0 solutions; `src/collect.py` checks that every shard is present, belongs to this case and that the units add up, and reports CLASSES 0 and DOUBLE COUNT OK. One shard (17) was recomputed afterwards on an Apple M5 (arm64) from the deposited source and gave the identical final line in 107 s of CPU time. The deposited sources are byte-identical (git blob hashes) to those of the commit that was run.

## 3. The second program: the non-uniform case by reduction (`src/indep.cpp`)

This program shares no code with `whole.cpp` and uses another search order. It decides the non-uniform part only.

**Reduction.** Let A be a CA(21; 2, 8, 4). A column whose four symbol frequencies are all at least 5 has frequencies 5, 5, 5, 6 (*uniform* column). Otherwise some symbol s of some column c occurs exactly 4 times. In these 4 rows every other column shows each of its 4 symbols once, so after renaming symbols the 4 rows are (s, j, j, …, j), j = 0, 1, 2, 3. The other 17 rows must then show, for column c (now over 3 symbols), all 12 pairs with every other column, and for any two other columns all 12 pairs x ≠ y. Conversely, 17 such rows together with the 4 rows (s, j, …, j) form a CA(21; 2, 8, 4). So a non-uniform CA(21; 2, 8, 4) exists if and only if this 17 × 8 problem has a solution.

**Search.** It starts from the zeros of all seven 4-symbol columns at once (by a common renaming, 0 is a least frequent symbol among them), classifies the zero patterns up to row and column permutations (17,481 units), lists the admissible remaining columns per unit, finds one column per position by clique search with orbit pruning, and places the 3-symbol column last. It counts labelled solutions in the same way as `whole.cpp`, and a separate check (`SEEDCHECK=1`) verifies the number of ordered pattern tuples both by extension and from the classes.

**Run.** 17,481 of 17,481 units, 0 solutions, 15.5 s of CPU time (logs in `logs/reduced_v4m17k7`). With the classification of the uniform case (Kokkala et al., Table 1: no uniform CA(21; 2, 8, 4)), this is a second, independent route to the theorem. The main search in Section 2 does not need that table.

## 4. Tests

`src/tests.sh quick` (run by `./verify_all.sh tests`) compares both programs with published numbers of inequivalent arrays that have a symbol occurring exactly v times in some column (Kokkala et al.): CA(11;2,5,3): 3; CA(12;2,6,3): 2; CA(12;2,5,3): 766; CA(13;2,7,3): 2395; CA(18;2,5,4): 201; CA(19;2,6,4): 4; CA(19;2,7,4): 0; CA(20;2,7,4): 0. All 15 comparisons (8 for `indep.cpp`, 7 for `whole.cpp`) agree, and in every non-empty case the labelled count of the search equals the one computed from the classes and their automorphism groups. The long test (`src/tests.sh` without `quick`) adds CA(20;2,6,4): 25015 for `indep.cpp` and a planted-solution test: six CA(22; 2, 8, 4) with a symbol of frequency 4 are hidden and `indep.cpp` with 18 rows must find each of them; it does. During development twelve single faults were put into `indep.cpp` one at a time (a bound off by one, a lost tie, …); the small tests caught all twelve, two of them only through the class count and not the double count.

## 5. What has to be trusted

1. **The two programs.** The arguments of Sections 2 and 3 are written in the source comments and here; the implementation has been tested as above but not formally verified. No certificate checkable by an independent proof checker is produced.
2. **One author.** Both programs were written by the same AI system on the same day, with the instruction to work independently (different search order, no shared code). A shared misunderstanding of the problem would affect both. Against this stand the published counts, which are about complete arrays, and the planted arrays. The clique kernel (bit rows, the column with the fewest candidates next) is the same idea in both.
3. **The double count cannot see a class lost in all its copies**, for example by a wrong necessary condition on the families. Only the published counts, the planted arrays and the agreement of the two programs guard against that.
4. **The second route uses one published result** (no uniform CA(21; 2, 8, 4), Kokkala et al.). The main route uses none.
5. **Hardware and compilers.** The full run used GitHub's Ubuntu runners with their default C++ compiler; recomputation and tests used Apple clang 21 on arm64. Hashes (64-bit) are used only for ordering and colouring; equality is always decided on full objects.

Earlier the same day a third program with yet another method (pairs of columns, then cliques) also found no solution of the 17-row problem in its 4000 shards; it is not part of this deposit and nothing here depends on it.

## 6. How to reproduce

Requirements: bash, a C++17 compiler, Python 3.8 or later.

    ./verify_all.sh            # checksums, build, upper bound, the 40 + 20 logs with collect.py   (< 1 minute)
    ./verify_all.sh tests      # the same, then the published class counts for both programs       (~1 minute)
    ./verify_all.sh shard 17   # the same, then recompute shard 17 of 40 and compare with its log  (1-3 CPU minutes)
    ./verify_all.sh full       # the same, then recompute all 40 shards and collect them           (~1.2 CPU hours, resumable)

A single shard by hand: `DUMP=1 src/whole 4 21 8 40 S` for S = 0, …, 39; the last line must equal the last line of `logs/whole_n21k8/shard_S.txt`. Shards are independent and may run on different machines; `PROG=whole src/run.sh 4 21 8 40 OUTDIR FROM TO` runs shards FROM to TO−1 and `PROG=whole python3 src/collect.py 4 21 8 40 OUTDIR` checks a complete set.

## 7. AI use

The search programs, the tests, the runs and this note were produced by AI agents (Anthropic Claude models) working for the BIOS x Delirium Research Lab. The result was checked by the programs named above and by the tests in Section 4. No human has reviewed the proof, the programs or this text.

## References

- J. I. Kokkala, K. Meagher, R. Naserasr, K. J. Nurmela, P. R. J. Östergård, B. Stevens, On the structure of small strength-2 covering arrays, J. Combin. Des. 28 (2020) 5–24, arXiv:1901.03594.
- L. Kampel, I. Hiess, I. S. Kotsireas, D. E. Simos, Balanced covering arrays: a classification of covering arrays and packing arrays via exact methods, J. Combin. Des. 31 (2023) 205–261.
- C. Smolen, ca-tools: a maintained table of covering arrays, Zenodo, doi:10.5281/zenodo.24168008 (read 22 December 2026).
