// canon.cpp -- counts inequivalent arrays among the "S ..." lines of stdin.
// Equivalence: permutations of rows, of columns, of symbols inside each column.
//
// Canonical form (own, nothing shared with the search): take the rows in some order; rename the symbols of a
// column by first appearance; sort the columns.  The form is the least matrix, compared row by row, over all row
// orders in which the colours of the rows come in a fixed sequence.  A colour is an invariant of the row (a hash of
// how the row agrees with the others), rare colours first; it only shortens the work, and PLAIN=1 switches it off, so
// that all N! orders count.  All orders that reach the least prefix are kept: the result is exact, not a heuristic.
// An order that reaches the least matrix is an automorphism applied to another one, and an automorphism is
// determined by its action on rows, hence (number of surviving orders) = |Aut|.
//
// Double counting: LABELLED is computed here from the classes and their groups alone.  It must equal the sum of
// the LABELLED lines of the search, which comes from orbits of partial objects.
//
// USAGE  ./canon N k v [file for representatives, - for none] [whole | pass]  < dump
// "pass": the other lines of the dump are repeated after the report, so the output ends with the SHARD line (used by run.sh).
// "whole": the dump comes from whole.cpp, so LABELLED counts the arrays in which symbol 0 of every column is a rarest one
// and no single replacement of a chosen class lowers the total overlap (the rule (*) there).
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
typedef uint32_t u32; typedef uint64_t u64; typedef unsigned __int128 u128;
using std::string; using std::vector;
static int N, k, v;
[[noreturn]] static void die(const char* s) { fprintf(stderr, "FATAL canon: %s\n", s); exit(3); }
static string dec(u128 x) { if (!x) return "0"; string s; while (x) { s += char('0' + (int)(x % 10)); x /= 10; } std::reverse(s.begin(), s.end()); return s; }
static u128 fact(int n) { u128 f = 1; for (int i = 2; i <= n; i++) f *= (u128)i; return f; }

// Colours: column pairs by the multiplicities of their symbol pairs, rows by the columns in which they agree, refined twice.
// Equal hashes of different things only make the colouring coarser.
static u64 mix(u64 x) { x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL; x ^= x >> 27; x *= 0x94d049bb133111ebULL; x ^= x >> 31; return x; }
static bool plain = false;
static void colours(const string& a, u64* row, u64* at) {      // row[r]: colour of row r; at[t]: colour that position t of an order must have
    if (plain) { for (int r = 0; r < N; r++) row[r] = at[r] = 0; return; }
    uint8_t s[32][10]; u64 hot[32], col[10], pr[10] = {0};
    for (int r = 0; r < N; r++) { hot[r] = 0; for (int c = 0; c < k; c++) { s[r][c] = (uint8_t)(a[(size_t)(r * k + c)] - '0'); hot[r] |= 1ULL << (c * v + s[r][c]); } }
    for (int c = 0; c < k; c++) { int f[6] = {0}; for (int r = 0; r < N; r++) f[s[r][c]]++; u64 h = 0; for (int y = 0; y < v; y++) h += mix((u64)f[y] + 11); col[c] = mix(h); }
    for (int x = 0; x < k; x++) for (int y = x + 1; y < k; y++) {
        uint8_t n[36] = {0}; for (int r = 0; r < N; r++) n[s[r][x] * v + s[r][y]]++;
        u64 h = 0; for (int p = 0; p < v * v; p++) h += mix((u64)n[p] + 101);
        h = mix(h); pr[x] += mix(h + col[y]); pr[y] += mix(h + col[x]);
    }
    for (int c = 0; c < k; c++) col[c] = mix(col[c] * 3 + pr[c]);
    static u64 w[32][32];                                       // what two rows have in common
    for (int r = 0; r < N; r++) { row[r] = 0; for (int t = 0; t < r; t++) { u64 h = 0; for (u64 q = hot[r] & hot[t]; q; q &= q - 1) h += col[__builtin_ctzll(q) / v]; w[r][t] = h = mix(h + 7); row[r] += mix(h); row[t] += mix(h); } }
    u64 nr[32]; for (int r = 0; r < N; r++) nr[r] = mix(row[r]);
    for (int r = 0; r < N; r++) for (int t = 0; t < r; t++) { nr[r] += mix(w[r][t] + row[t]); nr[t] += mix(w[r][t] + row[r]); }
    std::copy(nr, nr + N, row);
    u64 q[32]; std::copy(row, row + N, q); std::sort(q, q + N);
    std::pair<int, u64> g[32]; int ng = 0;
    for (int i = 0; i < N;) { int j = i; while (j < N && q[j] == q[i]) j++; g[ng++] = {j - i, q[i]}; i = j; }
    std::sort(g, g + ng);
    for (int i = 0, t = 0; i < ng; i++) for (int j = 0; j < g[i].first; j++) at[t++] = g[i].second;
}

struct St { u32 used; uint8_t col[10], tied[10], next[10]; int8_t map[10][6]; };   // col by position; tied[p]: same prefix as p-1
static size_t peak = 0;
static string canon(const string& a, u64& aut) {
    vector<St> cur(1), nx; St& z = cur[0]; memset(&z, 0, sizeof z); memset(z.map, -1, sizeof z.map);
    for (int p = 0; p < k; p++) { z.col[p] = (uint8_t)p; z.tied[p] = p > 0; }
    string out; out.reserve((size_t)N * k); u64 colour[32], at[32]; colours(a, colour, at);
    struct Hit { u32 st; int row; }; vector<Hit> hits;
    for (int t = 0; t < N; t++) {
        u64 best = ~0ULL; hits.clear();
        for (size_t i = 0; i < cur.size(); i++) {
            const St& s = cur[i];
            for (int r = 0; r < N; r++) if (!(s.used >> r & 1) && colour[r] == at[t]) {
                uint8_t lab[10];
                for (int p = 0; p < k; p++) { int c = s.col[p], y = a[(size_t)(r * k + c)] - '0'; int m = s.map[c][y]; lab[p] = (uint8_t)(m < 0 ? s.next[c] : m);
                    for (int q = p; q > 0 && s.tied[q] && lab[q] < lab[q - 1]; q--) std::swap(lab[q], lab[q - 1]); }
                u64 key = 0; for (int p = 0; p < k; p++) key = key * 8 + lab[p];
                if (key < best) { best = key; hits.clear(); }
                if (key == best) hits.push_back({(u32)i, r});
            }
        }
        nx.clear(); nx.reserve(hits.size());
        for (const Hit& h : hits) {
            St s = cur[h.st]; uint8_t lab[10];
            for (int p = 0; p < k; p++) {
                int c = s.col[p], y = a[(size_t)(h.row * k + c)] - '0';
                if (s.map[c][y] < 0) s.map[c][y] = (int8_t)s.next[c]++;
                lab[p] = (uint8_t)s.map[c][y];
                for (int q = p; q > 0 && s.tied[q] && lab[q] < lab[q - 1]; q--) { std::swap(lab[q], lab[q - 1]); std::swap(s.col[q], s.col[q - 1]); }
            }
            for (int p = 1; p < k; p++) if (lab[p] != lab[p - 1]) s.tied[p] = 0;
            s.used |= 1u << h.row; nx.push_back(s);
        }
        cur.swap(nx); peak = std::max(peak, cur.size());
        if (cur.size() > 4000000) die("too many tied orders");
        for (int p = k - 1; p >= 0; p--) out += char('0' + (int)(best >> (3 * p) & 7));
    }
    for (int p = 1; p < k; p++) if (cur[0].tied[p]) die("two equal columns");
    aut = cur.size(); return out;
}

int main(int argc, char** argv) {
    if (argc < 4) return 2;
    N = atoi(argv[1]); k = atoi(argv[2]); v = atoi(argv[3]);
    const bool whole = argc > 5 && !strcmp(argv[5], "whole"), pass = argc > 5 && !strcmp(argv[5], "pass"); plain = getenv("PLAIN") != nullptr;
    if (N > 32 || k > 9 || v > 6) die("sizes");
    const int M = N - v, K = k - 1, Q = v - 1;
    std::map<string, u64> cls; u64 read = 0; string prev, rest;
    static char buf[4096];
    while (fgets(buf, sizeof buf, stdin)) {
        if (buf[0] != 'S' || buf[1] != ' ') { if (pass) rest += buf; continue; }
        string a(buf + 2, strspn(buf + 2, "0123456789"));       // what follows the digits (aut=...) is ignored
        if ((int)a.size() != N * k) die("line length");
        read++;
        if (a == prev) continue;
        prev = a; const string& b = a;
        for (int x = 0; x < k; x++) for (int y = x + 1; y < k; y++) { u64 m = 0; for (int r = 0; r < N; r++) m |= 1ULL << ((b[(size_t)(r * k + x)] - '0') * v + b[(size_t)(r * k + y)] - '0'); if (m != (v * v == 64 ? ~0ULL : (1ULL << (v * v)) - 1)) die("not a covering array"); }
        u64 aut; string c = canon(b, aut); cls.emplace(c, aut);
    }
    u128 lab = 0; std::map<u64, u64> da; std::map<string, u64> df; u64 tight = 0, uni = 0; std::map<int, u64> cols;
    FILE* f = argc > 4 && strcmp(argv[4], "-") ? fopen(argv[4], "w") : nullptr;
    for (auto& p : cls) {
        const string& a = p.first; int fr[10][6]; memset(fr, 0, sizeof fr);
        for (int r = 0; r < N; r++) for (int c = 0; c < k; c++) fr[c][a[(size_t)(r * k + c)] - '0']++;
        u64 F = 0; int nc = 0;
        for (int c = 0; c < k; c++) { bool any = false; for (int s = 0; s < v; s++) if (fr[c][s] == v) {
            any = true; vector<int> n;     // the v rows of symbol s give the v common symbols; n = how often each occurs in the rest
            for (int r = 0; r < N; r++) if (a[(size_t)(r * k + c)] - '0' == s) { int t = 0; for (int j = 0; j < k; j++) if (j != c) t += fr[j][a[(size_t)(r * k + j)] - '0'] - 1; n.push_back(t); }
            int mn = *std::min_element(n.begin(), n.end());
            for (int t : n) F += t == mn;
        }
            nc += any;
        }
        if (F) tight++;
        cols[nc]++;
        bool even = true; for (int c = 0; c < k; c++) for (int s = 0; s < v; s++) if (fr[c][s] != N / v && fr[c][s] != (N + v - 1) / v) even = false;
        uni += even;
        if (!whole) { u128 num = fact(M) * fact(K) * fact(Q) * fact(Q); num *= F; if (num % p.second) die("labelled count is not whole"); lab += num / p.second; }
        else {
            u32 cl[10][6]; memset(cl, 0, sizeof cl); int mn[10];
            for (int r = 0; r < N; r++) for (int c = 0; c < k; c++) cl[c][a[(size_t)(r * k + c)] - '0'] |= 1u << r;
            for (int c = 0; c < k; c++) mn[c] = *std::min_element(fr[c], fr[c] + v);
            u64 good = 0; int ch[10];
            auto rec = [&](auto&& self, int c) -> void {
                if (c == k) {
                    for (int i = 0; i < k; i++) { int own = 0; for (int j = 0; j < k; j++) if (j != i) own += __builtin_popcount(cl[i][ch[i]] & cl[j][ch[j]]);
                        for (int s = 0; s < v; s++) if (s != ch[i] && fr[i][s] == mn[i]) { int o = 0; for (int j = 0; j < k; j++) if (j != i) o += __builtin_popcount(cl[i][s] & cl[j][ch[j]]); if (o < own) return; } }
                    good++; return;
                }
                for (int s = 0; s < v; s++) if (fr[c][s] == mn[c]) { ch[c] = s; self(self, c + 1); }
            };
            rec(rec, 0);
            // N! k! (v!)^k / |Aut| labelled arrays, a share good / v^k of them has a good choice at symbol 0
            u128 num = fact(N) / p.second * fact(k); if (fact(N) % p.second) { num = fact(N) * fact(k); if (num % p.second) die("labelled count is not whole"); num /= p.second; }
            for (int c = 0; c < k; c++) num *= fact(Q);
            lab += num * good;
        }
        da[p.second]++;
        vector<string> fs; for (int c = 0; c < k; c++) { int q[6]; std::copy(fr[c], fr[c] + v, q); std::sort(q, q + v); string s; for (int i = 0; i < v; i++) s += char('0' + q[i]); fs.push_back(s); }
        std::sort(fs.begin(), fs.end()); string s; for (auto& x : fs) s += x + " "; df[s]++;
        if (f) fprintf(f, "S %s aut=%llu\n", a.c_str(), (unsigned long long)p.second);
    }
    if (f) fclose(f);
    printf("%sCLASSES %zu  (arrays read %llu, classes with a symbol of frequency %d: %llu)\n", pass ? "IN THIS SHARD " : "", cls.size(), (unsigned long long)read, v, (unsigned long long)tight);
    printf("AUT"); for (auto& p : da) printf(" %llu:%llu", (unsigned long long)p.first, (unsigned long long)p.second); printf("\n");
    printf("UNIFORM %llu\n", (unsigned long long)uni);
    printf("COLUMNS with a symbol of frequency %d:", v); for (auto& p : cols) printf(" %d:%llu", p.first, (unsigned long long)p.second); printf("\n");
    printf("FREQUENCY TYPES %zu, peak tied orders %zu\n", df.size(), peak);
    if (pass) fputs(rest.c_str(), stdout);      // the labelled count of the classes means nothing for one shard
    else printf("LABELLED %s\n", dec(lab).c_str());
    return ferror(stdin) || fflush(stdout) ? 3 : 0;
}
