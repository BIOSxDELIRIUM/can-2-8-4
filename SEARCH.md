# Search for the same result by others

Last search: 22 December 2026, 19:29:08–19:30:01 UTC (scripted, Zenodo and arXiv APIs, GitHub API), after earlier passes at 19:19–19:20 UTC and
at 19:08–19:12 UTC, and web searches in between.

| where | what was asked | what was found |
|---|---|---|
| Zenodo, sorted by date, newest on top | `title:"covering array"`, `title:"covering arrays"`, `"covering array number"`, `"CAN(2,8,4)"`, `"CA(21;2,8,4)"`, `"strength-2 covering arrays"` | no record about CAN(2,8,4) or CA(21; 2, 8, 4). Closest: C. Smolen, *New lower bounds for strength-two covering arrays* (doi:10.5281/zenodo.25365760, 11 Dec 2026): general bounds, for v = 4 they give CAN(2,k,4) ≥ 18, below the known 21; and the 2018 data deposit of Kokkala et al. (doi:10.5281/zenodo.1476059) |
| arXiv, sorted by date, newest on top | `ti:"covering array"`, `ti:"covering arrays"`, `abs:"covering array number"` | nothing on the case. Hiess and Kampel, *Determining covering array numbers via balanced covering arrays* (arXiv:2510.17596, Oct 2025) determine CAN(3,k,2) for k = 17..20 and CAN(4,18,2), all binary; the case v = 4 is not treated |
| ca-tools (GitHub) | issues and pull requests mentioning `CAN(2,8,4)`, `CA(21;2,8,4)` and spaced variants; the five newest issues; `table/lower_bounds.csv` | no claim for the case; newest issue #354 (19:12 UTC). At commit 02b7e9c (19:23 UTC) the lower bound for t = 2, v = 4, k = 7..126 is still 21 |
| SBA Research, balanced covering arrays (srd.sba-research.org/data/balca) | the table for v = 4, t = 2 | classified up to N = 20 (CAK(20;2,4) = 6); N = 21 not listed |
| C. Colbourn's covering array tables (public.asu.edu) | page for t = 2, v = 4 | not reachable: the server now asks for a Cloudflare sign-in |
| web search | `"CAN(2,8,4)" covering array number 22`; `covering array 8 columns 4 symbols 21 rows does not exist exhaustive search 2026` | nothing beyond the papers above |

Conclusion at 19:30 UTC: no one else has claimed CAN(2,8,4) = 22 or the non-existence of CA(21; 2, 8, 4) in these
places. Closed journals were not searched. Repeat the Zenodo and ca-tools queries on the day of deposit.
