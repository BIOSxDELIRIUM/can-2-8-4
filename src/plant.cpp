// plant.cpp -- planted-solution test of indep.cpp.  Takes known covering arrays, finds the units of the search that must
// contain them, runs only those units and prints their solutions; canon then has to meet the planted arrays among them.
// The search code is included unchanged, so the test exercises exactly what a run executes.
//
// USAGE   ./plant V N k FILE      FILE: the digits of one or more N x k arrays, row by row; lines starting with # are skipped
// Every column with a symbol that occurs exactly V times, with every rarest common symbol, names one unit:
//   PLANT array <i> column <c> symbol <s>: unit <u> of <total>, solutions <n>      and the S lines of the unit.
// Exit 1 if a pattern is missing from the unit list, if a unit that must have a solution has none, or if there is nothing to test.
#define main indep_main
#include "indep.cpp"
#undef main
#include <fstream>

int main(int argc, char** argv) {
    if (argc != 5) { fprintf(stderr, "usage: %s V N k FILE\n", argv[0]); return 2; }
    V = atoi(argv[1]); const int N = atoi(argv[2]), k = atoi(argv[3]); M = N - V; K = k - 1; Q = V - 1; DUMP = true;
    if (V < 3 || V > MAXV || K < 2 || K > MAXK || M < V * Q || M > MAXM || K * V > 32) die("bad parameters");
    string all; { std::ifstream f(argv[4]); string s; while (std::getline(f, s)) if (!s.empty() && s[0] != '#') for (char c : s) if (c >= '0' && c < '0' + V) all += c; }
    const size_t len = (size_t)(N * k); if (all.empty() || all.size() % len) die("the file is not a list of N x k arrays");
    const vector<string> U = patterns(M * K / V, false);
    int units = 0, bad = 0;
    for (size_t i = 0; i * len < all.size(); i++) {
        const string A = all.substr(i * len, len); auto at = [&](int r, int c) { return A[(size_t)(r * k + c)] - '0'; };
        for (int c = 0; c < k; c++) for (int s = 0; s < V; s++) {
            vector<int> T, R; for (int r = 0; r < N; r++) (at(r, c) == s ? T : R).push_back(r);
            if ((int)T.size() != V) continue;
            int name[MAXK + 1][MAXV], cnt[MAXV] = {0};          // name[j][y]: which of the V rows shows symbol y in column j
            memset(name, -1, sizeof name);
            for (int j = 0; j < k; j++) if (j != c) { for (int t = 0; t < V; t++) name[j][at(T[(size_t)t], j)] = t; for (int y = 0; y < V; y++) if (name[j][y] < 0) die("not a covering array: the V rows do not show every symbol"); }
            for (int r : R) for (int j = 0; j < k; j++) if (j != c) cnt[name[j][at(r, j)]]++;
            const int mn = *std::min_element(cnt, cnt + V);
            for (int z = 0; z < V; z++) if (cnt[z] == mn) {
                uint8_t rows[MAXM], b[MAXM]; int m = 0;
                for (int r : R) { int w = 0, bit = 0; for (int j = 0; j < k; j++) if (j != c) { if (name[j][at(r, j)] == z) w |= 1 << bit; bit++; } rows[m++] = (uint8_t)w; }
                canonPattern(rows, K, b);
                const string key((const char*)b, (size_t)M);
                const auto it = std::lower_bound(U.begin(), U.end(), key);
                units++;
                if (it == U.end() || *it != key) { printf("PLANT array %zu column %d symbol %d: PATTERN MISSING FROM THE UNIT LIST\n", i, c, s); bad++; continue; }
                const u64 before = nSol; u128 mass = 0;
                unit(*it, mass);
                printf("PLANT array %zu column %d symbol %d: unit %zu of %zu, solutions %llu\n", i, c, s, (size_t)(it - U.begin()), U.size(), (unsigned long long)(nSol - before));
                bad += nSol == before;
            }
        }
    }
    printf("PLANT units %d, without the planted solution %d\n", units, bad);
    return units && !bad ? 0 : 1;
}
