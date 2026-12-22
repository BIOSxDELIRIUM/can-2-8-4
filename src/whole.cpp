// whole.cpp -- all covering arrays CA(N; 2, k, v), uniform or not, without the reduction to M rows and
// without any published result.  Written apart from indep.cpp: no bitsets, no adjacency cache, no column c0.
//
// SEARCH ORDER
//   1. In every column i pick one of its rarest symbols and call its set of rows S_i.  v <= |S_i| <= floor(N/v).
//      Every pair of symbols of two columns meets, so |S_i & S_j| >= 1 and |S_i \ S_j| >= q = v-1.
//      Among all choices take one with the least total overlap.  Then no single replacement helps:
//        (*) if C is another symbol class of column i with |C| = |S_i| then  sum_j |C & S_j| >= s_i := sum_j |S_i & S_j|.
//      Every S_j is split by the v classes of column i, each class meets it, hence with m classes of size |S_i|:
//        m*s_i + (v-m)*(k-1) <= sum_{j != i} |S_j|;     if |S_i| = floor(N/v) then m >= v - N mod v.
//      Families (S_1..S_k) with these bounds are classified up to permutations of rows and columns: the units.
//   2. Inside a unit, column i is a partition of the rows outside S_i into q classes, each of size >= |S_i|,
//      each meeting every S_j \ S_i, and obeying (*).  All such partitions are listed.
//   3. Columns are chosen one by one; every remaining list is filtered by "all q*q pairs of classes meet".
//      Rows equal in the pattern and in all chosen columns are interchangeable: only one partition per orbit is tried.
//      After the first column the lists are short, and "which partitions meet this one" is kept as a bit row.
//
// USAGE  ./whole V N K SHARDS SHARD     DUMP=1, PROGRESS=1, SAMPLE=n, SEEDCHECK=1 as in indep.cpp
// UNIFORM=1 keeps only families with every |S_i| = floor(N/v), UNIFORM=0 only the others.  For N = 21, v = 4 these are the uniform
// arrays, i.e. the published part, and the arrays with a symbol of frequency 4, i.e. what indep.cpp looks for.
// Last line: SHARD r/S work=<units done> of <units total> solutions=<n>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <unordered_set>
#include <vector>
typedef uint32_t u32; typedef uint64_t u64; typedef unsigned __int128 u128;
using std::string; using std::vector;
enum { MR = 30, MC = 10, MS = 6 };
static int v, N, k, q, A0;                  // A0 = floor(N/v)
static bool dump, uniformOnly, othersOnly;
static int cnt(u32 x) { return __builtin_popcount(x); }
[[noreturn]] static void die(const char* s) { fprintf(stderr, "FATAL: %s\n", s); fflush(stdout); exit(3); }
static string dec(u128 x) { if (!x) return "0"; string s; while (x) { s += char('0' + (int)(x % 10)); x /= 10; } std::reverse(s.begin(), s.end()); return s; }
static u128 fact(int n) { u128 f = 1; while (n > 1) f *= (u128)n--; return f; }
static double cpu() { return clock() / (double)CLOCKS_PER_SEC; }

// ------------------------------------------------------------ families of row sets
typedef vector<u32> Fam;                    // Fam[r] = columns j with row r in S_j; sorted; one entry per row
static u64 stir(u64 x) { x += 0x9e3779b97f4a7c15ULL; x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL; x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL; return x ^ (x >> 31); }

// Canonical form by individualisation: columns are coloured by an invariant, the first largest colour class is split
// in every possible way, and so on; the least sorted list over the resulting column orders is the form.
struct Canon {
    int c, n; const u32* f; bool any; u64 fix; vector<u64> orders;      // orders: column orders that give best, 4 bits per column
    u32 low[MR];
    void refine(u64* col) const {
        for (int it = 0; it < 2; it++) {
            u64 s[MC], nw[MC];
            for (int j = 0; j < c; j++) { s[j] = stir(col[j]); nw[j] = s[j] * 3; }
            for (int r = 0; r < n; r++) { u64 h = 0; for (u32 b = f[r]; b; b &= b - 1) h += s[__builtin_ctz(b)]; h = stir(h); for (u32 b = f[r]; b; b &= b - 1) nw[__builtin_ctz(b)] += h; }
            for (int j = 0; j < c; j++) col[j] = stir(nw[j]);
        }
    }
    void go(const u64* start) {
        u64 col[MC]; memcpy(col, start, sizeof(u64) * (size_t)c); refine(col);
        int o[MC]; for (int j = 0; j < c; j++) { int p = j; for (; p && col[o[p - 1]] > col[j]; p--) o[p] = o[p - 1]; o[p] = j; }
        int at = -1; for (int i = 0; i + 1 < c && at < 0; i++) if (col[o[i]] == col[o[i + 1]]) at = i;
        if (at < 0) {
            u32 bit[MC], g[MR]; u64 code = 0; for (int i = 0; i < c; i++) { bit[o[i]] = 1u << i; code |= (u64)i << (4 * o[i]); }
            for (int r = 0; r < n; r++) { u32 x = 0; for (u32 b = f[r]; b; b &= b - 1) x |= bit[__builtin_ctz(b)]; int p = r; for (; p && g[p - 1] > x; p--) g[p] = g[p - 1]; g[p] = x; }
            const int cmp = any ? std::lexicographical_compare(g, g + n, low, low + n) ? -1 : !std::equal(g, g + n, low) : -1;
            if (cmp < 0) { std::copy(g, g + n, low); any = true; orders.clear(); }
            if (cmp <= 0) orders.push_back(code);
            return;
        }
        for (int i = at; i < c && col[o[i]] == col[o[at]]; i++) { u64 d[MC]; memcpy(d, col, sizeof(u64) * (size_t)c); d[o[i]] ^= 0x5555555555555555ULL; go(d); }
    }
    Canon(const u32* g, int rows, int cols) : c(cols), n(rows), f(g), any(false), fix(0) {
        u64 one[MC]; std::fill(one, one + MC, 1); go(one);
        std::sort(orders.begin(), orders.end()); fix = (u64)(std::unique(orders.begin(), orders.end()) - orders.begin());   // two branches may end in the same order: count orders, not branches
    }
    Canon(const Fam& g, int cols) : Canon(g.data(), (int)g.size(), cols) {}
};
static u128 rowSym(const Fam& f) { u128 w = 1; for (size_t i = 0; i < f.size();) { size_t j = i; while (j < f.size() && f[j] == f[i]) j++; w *= fact((int)(j - i)); i = j; } return w; }

static bool overlapOK(const u32* f, int c) {        // necessary bounds for a family with c of the k columns
    int s[MC] = {0}, o[MC] = {0};
    for (int r = 0; r < N; r++) for (u32 w = f[r]; w; w &= w - 1) { const int j = __builtin_ctz(w); s[j]++; o[j] += cnt(f[r]) - 1; }
    int tot = 0; for (int j = 0; j < c; j++) tot += s[j];
    for (int j = 0; j < c; j++) if (s[j] == A0) {
        int m = v - N % v;
        if (m * (o[j] + k - c) + (v - m) * (k - 1) > tot - s[j] + (k - c) * A0) return false;
    }
    return true;
}
static vector<Fam> families(bool check) {
    vector<Fam> cur;
    for (int s = uniformOnly ? A0 : v; s <= A0; s++) { Fam f((size_t)N, 0); for (int i = 0; i < s; i++) f[(size_t)(N - 1 - i)] = 1; cur.push_back(f); }
    auto tuples = [&](const Fam& f, int c) { Canon z(f, c); int num[MR + 1] = {0}; for (int j = 0; j < c; j++) { int s = 0; for (u32 w : f) s += w >> j & 1; num[s]++; }
        u128 w = fact(N) / rowSym(f); for (int i = 0; i <= N; i++) w *= fact(num[i]); if (w % z.fix) die("tuple count"); return w / z.fix; };
    for (int c = 1; c < k; c++) {
        std::unordered_set<string> next; u128 lhs = 0;          // the N row masks, 2 bytes each
        for (const Fam& f : cur) {
            vector<std::pair<u32, int>> ty; for (u32 w : f) { if (ty.empty() || ty.back().first != w) ty.push_back({w, 0}); ty.back().second++; }
            int s[MC] = {0}, big = 0; for (int j = 0; j < c; j++) { for (u32 w : f) s[j] += w >> j & 1; big = std::max(big, s[j]); }
            vector<int> take(ty.size()); int o[MC] = {0}; u128 ways = 0;
            vector<u32> later(ty.size() + 1, 0); vector<int> most(ty.size() + 1, 0);      // over the row types still to come: union, largest number of sets
            for (size_t t = ty.size(); t--;) { later[t] = later[t + 1] | ty[t].first; most[t] = std::max(most[t + 1], cnt(ty[t].first)); }
            auto rec = [&](auto&& self, size_t t, int size, u128 w) -> void {
                u32 missed = 0; for (int j = 0; j < c; j++) if (!o[j]) missed |= 1u << j;
                if ((missed & ~later[t]) || cnt(missed) > (A0 - size) * most[t]) return;      // the new set must meet every set
                if (t == ty.size()) {
                    if (size < big) return;
                    for (int j = 0; j < c; j++) if (o[j] < 1 || o[j] > s[j] - q) return;
                    u32 g[MR]; int r = 0; for (size_t i = 0; i < ty.size(); i++) for (int x = 0; x < ty[i].second; x++) g[r++] = ty[i].first | (x < take[i] ? 1u << c : 0);
                    if (!overlapOK(g, c + 1)) return;
                    ways += w; const Canon z(g, N, c + 1); uint16_t key[MR]; std::copy(z.low, z.low + N, key);
                    next.insert(string((const char*)key, sizeof(uint16_t) * (size_t)N)); return;
                }
                u128 b = 1;
                for (int x = 0; x <= ty[t].second && size + x <= A0; x++) {
                    if (x) b = b * (u128)(ty[t].second - x + 1) / (u128)x;
                    bool ok = true; for (int j = 0; j < c; j++) if ((ty[t].first >> j & 1) && o[j] + x > s[j] - q) ok = false;
                    if (!ok) break;
                    take[t] = x; for (int j = 0; j < c; j++) if (ty[t].first >> j & 1) o[j] += x;
                    self(self, t + 1, size + x, w * b);
                    for (int j = 0; j < c; j++) if (ty[t].first >> j & 1) o[j] -= x;
                }
            };
            rec(rec, 0, 0, 1);
            if (check) lhs += tuples(f, c) * ways;
        }
        cur.clear(); for (const string& x : next) { uint16_t key[MR]; memcpy(key, x.data(), x.size()); cur.push_back(Fam(key, key + N)); }
        std::sort(cur.begin(), cur.end());
        if (check) {     // valid only while the bound (*) does not cut: a cut family may come from an uncut one, never the reverse
            u128 rhs = 0; for (const Fam& f : cur) rhs += tuples(f, c + 1);
            printf("SEEDCHECK columns=%d classes=%zu ordered tuples: by extension %s, by classes %s %s\n", c + 1, cur.size(), dec(lhs).c_str(), dec(rhs).c_str(), lhs == rhs ? "OK" : "DIFFER");
            fflush(stdout);
        }
    }
    return cur;
}

// ------------------------------------------------------------ one unit
struct Col { u32 c[MS]; };                  // c[0] = S_i, c[1..q] the other classes
static u32 S[MC]; static int sigma[MC];
static const Col* sel[MC];
static u64 nSol, nList, nTry[MC + 1]; static u128 unitLab, wSym[MC + 1]; static u64 patSym;

static void listColumn(int i, vector<Col>& out) {
    out.clear();
    int ord[MR], n = 0; u32 put = S[i];
    int js[MC], nj = 0; for (int j = 0; j < k; j++) if (j != i) js[nj++] = j;
    std::sort(js, js + nj, [&](int a, int b) { int x = cnt(S[a] & ~S[i]), y = cnt(S[b] & ~S[i]); return x != y ? x < y : a < b; });
    for (int t = 0; t < nj; t++) for (u32 x = S[js[t]] & ~put; x; x &= x - 1) { ord[n++] = __builtin_ctz(x); put |= x & -x; }
    for (int r = 0; r < N; r++) if (!(put >> r & 1)) ord[n++] = r;
    vector<u32> left((size_t)n + 1, 0); for (int p = n - 1; p >= 0; p--) left[(size_t)p] = left[(size_t)p + 1] | 1u << ord[p];
    const int lo = cnt(S[i]); Col z; memset(&z, 0, sizeof z); z.c[0] = S[i];
    auto rec = [&](auto&& self, int p, int used) -> void {
        if (p == n) {
            for (int y = 1; y <= q; y++) { if (cnt(z.c[y]) < lo) return; if (cnt(z.c[y]) == lo) { int o = 0; for (int t = 0; t < nj; t++) o += cnt(z.c[y] & S[js[t]]); if (o < sigma[i]) return; } }
            out.push_back(z); return;
        }
        const u32 b = 1u << ord[p], rest = left[(size_t)p + 1];
        for (int y = 1; y <= q && y <= used + 1; y++) {
            z.c[y] |= b; bool ok = true; int need = 0;
            for (int x = 1; x <= q; x++) need += std::max(0, lo - cnt(z.c[x]));
            if (need > n - p - 1) ok = false;
            for (int t = 0; t < nj && ok; t++) if (S[js[t]] & b) { const u32 T = S[js[t]]; int miss = 0; for (int x = 1; x <= q; x++) miss += !(z.c[x] & T); if (miss > cnt(T & rest)) ok = false; }
            if (ok) self(self, p + 1, std::max(used, y));
            z.c[y] ^= b;
        }
    };
    rec(rec, 0, 0);
    nList += out.size();
}
// Is this partition the chosen one of its orbit under the interchangeable rows?  Bit r of run: rows r, r+1 interchangeable.
// Returns q!/(symbol permutations that a row permutation can undo), the number of labelled columns per row image; 0 = no.
static u64 chosen(const Col& f, u32 run) {
    u64 all = 1; for (int i = 2; i <= q; i++) all *= (u64)i;
    if (!run) return all;
    u32 blk[MR]; int nb = 0; for (int r = 0; r < N; r++) if ((run >> r & 1) && (r == 0 || !(run >> (r - 1) & 1))) { u32 m = 1u << r; int e = r; while (run >> e & 1) m |= 1u << ++e; blk[nb++] = m; }
    auto cmp = [&](int a, int b) { for (int t = 0; t < nb; t++) { int x = cnt(f.c[a] & blk[t]), y = cnt(f.c[b] & blk[t]); if (x != y) return x > y ? -1 : 1; } u32 A = f.c[a] & ~run & ~(run << 1), B = f.c[b] & ~run & ~(run << 1); return A == B ? 0 : A > B ? -1 : 1; };
    int o[MS]; for (int y = 0; y < q; y++) o[y] = y + 1;
    std::sort(o, o + q, [&](int a, int b) { return cmp(a, b) < 0; });
    // tied symbols differ only inside runs; try them in every order
    int tie[MS], nt = 0; tie[nt++] = 0; for (int y = 1; y < q; y++) if (cmp(o[y - 1], o[y]) != 0) tie[nt++] = y;
    tie[nt] = q; u64 stab = 1; for (int t = 0; t < nt; t++) { for (int i = 2; i <= tie[t + 1] - tie[t]; i++) stab *= (u64)i; std::sort(o + tie[t], o + tie[t + 1]); }
    for (;;) {
        bool up = true;
        for (int a = 0; a < q && up; a++) for (int b = 0; b < a; b++) if (((f.c[o[a]] & run) << 1) & f.c[o[b]]) { up = false; break; }
        if (up) return all / stab;
        int t = 0; while (t < nt && !std::next_permutation(o + tie[t], o + tie[t + 1])) t++;
        if (t == nt) return 0;
    }
}
static u32 refineRun(const Col& f, u32 run) { u32 s = 0; for (int y = 0; y <= q; y++) s |= f.c[y] & (f.c[y] >> 1); return run & s; }
static u64 runSym(u32 run) { u64 w = 1; int len = 1; for (int r = 0; r < N; r++) if (run >> r & 1) w *= (u64)++len; else len = 1; return w; }
static bool meet(const Col& a, const Col& b) { for (int x = 1; x <= q; x++) for (int y = 1; y <= q; y++) if (!(a.c[x] & b.c[y])) return false; return true; }

static void found(u32 run) {
    static int a[MR][MC];
    for (int i = 0; i < k; i++) for (int r = 0; r < N; r++) { int y = 0; while (!(sel[i]->c[y] >> r & 1)) y++; a[r][i] = y; }
    for (int x = 0; x < k; x++) for (int y = x + 1; y < k; y++) { u64 m = 0; for (int r = 0; r < N; r++) m |= 1ULL << (a[r][x] * v + a[r][y]); if (m != (1ULL << (v * v)) - 1) die("a printed array is not a covering array"); }
    nSol++; unitLab += wSym[k] * (u128)(patSym / runSym(run));
    if (dump) { string s = "S "; for (int r = 0; r < N; r++) for (int i = 0; i < k; i++) s += char('0' + a[r][i]); puts(s.c_str()); }
}
// What the first column leaves of the lists: partitions kept[0], kept[1], ... ; column j has numbers from[j]*64 .. in words from[j]..upto[j]-1.
static vector<Col> kept; static vector<u64> holds, mates, level; static vector<char> known; static int from[MC], upto[MC], words;
// holds: for row r and class y the bit row of the partitions that have r in class y;  mates: bit rows "meets partition p", filled on demand
static const u64* matesOf(size_t p) {
    u64* out = mates.data() + p * (size_t)words;
    if (known[p]) return out;
    known[p] = 1;
    const u64* h[MS * MS * MR]; int stop[MS * MS], n = 0, m = 0;       // pair (x,y) of classes: rows stop[m-1]..stop[m]-1 of h
    for (int x = 1; x <= q; x++) for (int y = 1; y <= q; y++) {
        for (u32 b = kept[p].c[x]; b; b &= b - 1) h[n++] = holds.data() + ((size_t)__builtin_ctz(b) * (size_t)q + (size_t)(y - 1)) * (size_t)words;
        stop[m++] = n;
    }
    for (int w = 0; w < words; w += 4) {                              // words is a multiple of 4
        u64 all[4] = {~0ULL, ~0ULL, ~0ULL, ~0ULL};
        for (int g = 0, i = 0; g < m; g++) {
            u64 any[4] = {0, 0, 0, 0};
            for (; i < stop[g]; i++) for (int t = 0; t < 4; t++) any[t] |= h[i][w + t];
            for (int t = 0; t < 4; t++) all[t] &= any[t];
        }
        memcpy(out + w, all, sizeof all);
    }
    return out;
}
static void choose(int depth, u32 rest, const u64* cur, const int* num, u32 run) {
    int b = -1; for (int j = 0; j < k; j++) if ((rest >> j & 1) && (b < 0 || num[j] < num[b])) b = j;
    const u32 rem = rest & ~(1u << b);
    u64* nx = level.data() + (size_t)(depth + 1) * (size_t)words; int left[MC];
    for (int w = from[b]; w < upto[b]; w++) for (u64 bits = cur[w]; bits; bits &= bits - 1) {
        const size_t p = (size_t)w * 64 + (size_t)__builtin_ctzll(bits); const Col& f = kept[p];
        const u64 ways = chosen(f, run); if (!ways) continue;
        nTry[depth]++; sel[b] = &f; wSym[depth + 1] = wSym[depth] * ways;
        const u32 run2 = run ? refineRun(f, run) : 0;
        if (!rem) { found(run2); continue; }
        const u64* m = matesOf(p); bool ok = true;
        for (int j = 0; j < k && ok; j++) if (rem >> j & 1) { int n = 0; for (int i = from[j]; i < upto[j]; i++) n += __builtin_popcountll(nx[i] = cur[i] & m[i]); left[j] = n; ok = n > 0; }
        if (ok) choose(depth + 1, rem, nx, left, run2);
    }
}
static void unit(const Fam& F, u128& mass) {
    static vector<Col> L[MC];
    memset(S, 0, sizeof S); u32 run = 0;
    for (int r = 0; r < N; r++) { for (int i = 0; i < k; i++) if (F[(size_t)r] >> i & 1) S[i] |= 1u << r; if (r + 1 < N && F[(size_t)r] == F[(size_t)r + 1]) run |= 1u << r; }
    for (int i = 0; i < k; i++) { sigma[i] = 0; for (int j = 0; j < k; j++) if (j != i) sigma[i] += cnt(S[i] & S[j]); }
    unitLab = 0; patSym = runSym(run); wSym[0] = 1;
    for (int i = 0; i < k; i++) { listColumn(i, L[i]); if (L[i].empty()) return; }
    // first column: the one with the fewest orbits goes first; choose() takes the shortest list, so order the start by hand
    int fc = 0; size_t bo = ~(size_t)0; for (int i = 0; i < k; i++) { size_t n = 0; for (const Col& f : L[i]) n += chosen(f, run) != 0; if (n < bo) { bo = n; fc = i; } }
    static vector<Col> first[MC];
    for (const Col& f : L[fc]) {
        const u64 w = chosen(f, run); if (!w) continue;
        nTry[0]++; sel[fc] = &f; wSym[1] = w; bool ok = true; words = 0; int num[MC] = {0};
        for (int j = 0; j < k && ok; j++) if (j != fc) {
            first[j].clear(); for (const Col& g : L[j]) if (meet(f, g)) first[j].push_back(g);
            num[j] = (int)first[j].size(); ok = num[j] > 0; from[j] = words; words += (num[j] + 63) / 64; upto[j] = words;
        }
        if (!ok) continue;
        words = (words + 3) / 4 * 4;
        kept.resize((size_t)words * 64); known.assign(kept.size(), 0); holds.assign((size_t)(N * q) * (size_t)words, 0); level.assign((size_t)(k + 1) * (size_t)words, 0);
        if (mates.size() < kept.size() * (size_t)words) mates.resize(kept.size() * (size_t)words);
        u64* all = level.data() + (size_t)words;                      // level d of level: candidates at depth d
        for (int j = 0; j < k; j++) if (j != fc) for (size_t i = 0; i < first[j].size(); i++) {
            const size_t p = (size_t)from[j] * 64 + i; kept[p] = first[j][i]; all[p >> 6] |= 1ULL << (p & 63);
            for (int y = 1; y <= q; y++) for (u32 b = kept[p].c[y]; b; b &= b - 1) holds[((size_t)__builtin_ctz(b) * (size_t)q + (size_t)(y - 1)) * (size_t)words + (p >> 6)] |= 1ULL << (p & 63);
        }
        choose(1, ((1u << k) - 1) & ~(1u << fc), all, num, refineRun(f, run));
    }
    u128 aut = (u128)Canon(F, k).fix * rowSym(F), all = fact(N) * fact(k); if (all % aut) die("group order");
    mass += all / aut * unitLab;
}

int main(int argc, char** argv) {
    if (argc != 6) { fprintf(stderr, "usage: %s V N K SHARDS SHARD\n", argv[0]); return 2; }
    v = atoi(argv[1]); N = atoi(argv[2]); k = atoi(argv[3]); q = v - 1; A0 = N / v;
    const long shards = atol(argv[4]), shard = atol(argv[5]);
    if (v < 3 || v >= MS || k < 3 || k >= MC || N < v * v || N >= MR || shards < 1 || shard < 0 || shard >= shards) die("bad parameters");
    dump = getenv("DUMP") && *getenv("DUMP") && strcmp(getenv("DUMP"), "0"); { const char* u = getenv("UNIFORM"); uniformOnly = u && !strcmp(u, "1"); othersOnly = u && !strcmp(u, "0"); }
    const bool progress = getenv("PROGRESS") != nullptr; const long sample = getenv("SAMPLE") ? atol(getenv("SAMPLE")) : -1;
    const double t0 = cpu(); vector<Fam> U = families(getenv("SEEDCHECK") != nullptr);
    if (othersOnly) U.erase(std::remove_if(U.begin(), U.end(), [](const Fam& f) { for (int j = 0; j < k; j++) { int s = 0; for (u32 w : f) s += w >> j & 1; if (s < A0) return false; } return true; }), U.end());
    const double t1 = cpu();
    vector<std::pair<u64, size_t>> order; for (size_t i = 0; i < U.size(); i++) order.push_back({stir(i), i});
    std::sort(order.begin(), order.end());
    u128 mass = 0; long done = 0, mine = 0; for (size_t i = 0; i < order.size(); i++) mine += (long)(i % (size_t)shards) == shard;
    time_t last = time(nullptr); double worst = 0, sum = 0, sq = 0;
    for (size_t i = 0; i < order.size(); i++) if ((long)(i % (size_t)shards) == shard) {
        if (sample >= 0 && done >= sample) break;
        double a = cpu(); unit(U[order[i].second], mass); a = cpu() - a; done++; sum += a; sq += a * a; worst = std::max(worst, a);
        if (progress && time(nullptr) - last >= 60) { last = time(nullptr); fprintf(stderr, "progress units %ld/%ld solutions %llu cpu %.0f s\n", done, mine, (unsigned long long)nSol, cpu() - t0); fflush(stderr); }
    }
    printf("INFO V=%d M=%d K=%d families=%zu (%.2f s) lists=%llu tried=", v, N, k, U.size(), t1 - t0, (unsigned long long)nList);
    for (int d = 0; d < k; d++) printf("%s%llu", d ? "," : "", (unsigned long long)nTry[d]);
    printf("\nINFO cpu=%.2f s per unit mean=%.5f sd=%.5f max=%.3f\n", cpu() - t0, done ? sum / done : 0.0, done > 1 ? __builtin_sqrt(std::max(0.0, (sq - sum * sum / done) / (done - 1))) : 0.0, worst);
    printf("LABELLED %s\n", dec(mass).c_str());
    printf("SHARD %ld/%ld work=%ld of %zu solutions=%llu\n", shard, shards, done, U.size(), (unsigned long long)nSol);
    return 0;
}
