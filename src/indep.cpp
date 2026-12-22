// indep.cpp -- exhaustive search for the residual covering-array problem, "zero pattern first".
//
// PROBLEM (V, M, K).  M rows, one column c0 over Q = V-1 symbols, K columns c1..cK over V symbols:
//   (a) c0 and every ci show all Q*V pairs;   (b) ci and cj (i != j) show every pair x != y.
// It is what is left of a CA(M+V; 2, K+1, V) in which some symbol of some column occurs exactly V times.
//
// SEARCH ORDER (not column-pair first):
//   1. Rename the V common symbols so that symbol 0 is a rarest one over c1..cK together:
//      n_0 <= floor(M*K/V).  Let S_i = rows where ci = 0.  (b) with x = 0 gives |S_i \ S_j| >= Q.
//      All K-tuples (S_1..S_K) with these bounds are classified up to permutations of rows and columns.
//      One class = one work unit.
//   2. Inside a unit the zeros of ALL K columns are known.  The rest of ci is a map into {1..Q};
//      for every j != i it must take all Q values on S_j \ S_i.  All such maps are listed: L_i.
//   3. One map per column, pairwise compatible, is a K-partite clique; found by bitset backtracking.
//      Symmetry inside a unit: rows that agree in the pattern and in all chosen columns are interchangeable,
//      so a new column must be non-decreasing on them; the first column is also reduced by the Q! symbols.
//   4. c0 is added last: every way to split the rows into Q classes each meeting all K*V symbol classes,
//      smallest class first.
//
// USAGE   ./indep V M K SHARDS SHARD
//   DUMP=1      print each solution: "S " and (M+V)*(K+1) digits, row by row, the V rows (V-1,j,..,j) first
//   PROGRESS=1  a line per minute on stderr
//   SAMPLE=n    process only n units of the shard (cost estimates); then "units done" is n
//   SEEDCHECK=1 double counting test of the classification in step 1
// Last line: SHARD r/S work=<units done> of <units total> solutions=<n>
//
// Builds with clang++ or g++:  c++ -O3 -std=c++17 -o indep indep.cpp   (add -march=native where possible)
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <unordered_set>
#include <vector>

typedef uint32_t u32;
typedef uint64_t u64;
typedef unsigned __int128 u128;
using std::vector;
using std::string;

static const int MAXM = 26, MAXK = 8, MAXV = 5;
static int V, M, K, Q;
static bool DUMP = false;

static inline int pc(u32 x) { return __builtin_popcount(x); }
static inline int pcl(u64 x) { return __builtin_popcountll(x); }
[[noreturn]] static void die(const char* s) { fprintf(stderr, "FATAL: %s\n", s); fflush(stdout); exit(3); }
static string dec(u128 x) { if (!x) return "0"; string s; while (x) { s += char('0' + (int)(x % 10)); x /= 10; } std::reverse(s.begin(), s.end()); return s; }
static double cpu() { return clock() / (double)CLOCKS_PER_SEC; }
static u64 mix(u64 x) { x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL; x ^= x >> 27; x *= 0x94d049bb133111ebULL; x ^= x >> 31; return x; }

// ---------------------------------------------------------------- step 1: zero patterns
// A pattern with k columns is a sorted list of M bytes; bit j of a byte says that the row lies in S_j.

// Canonical form: least sorted list over the column orders allowed by an isomorphism-invariant colouring.
// Returns the number of column permutations that fix the canonical form.
static int canonPattern(const uint8_t* rows, int k, uint8_t* best) {
    int s[MAXK] = {0}, in[MAXK][MAXK];
    memset(in, 0, sizeof in);
    for (int r = 0; r < M; r++)
        for (int a = 0; a < k; a++) if (rows[r] >> a & 1) {
            s[a]++;
            for (int b = 0; b < k; b++) if (b != a && (rows[r] >> b & 1)) in[a][b]++;
        }
    u64 c[MAXK], d[MAXK];
    for (int a = 0; a < k; a++) c[a] = (u64)s[a] << 56;
    for (int it = 0; it < 3; it++) {   // commutative hashes: a collision only leaves more ties
        u64 rh[MAXM];
        for (int r = 0; r < M; r++) { u64 h = 0; for (int a = 0; a < k; a++) if (rows[r] >> a & 1) h += mix(c[a] + 0x9e37); rh[r] = mix(h + 17); }
        for (int a = 0; a < k; a++) {
            u64 h = 0, g = 0;
            for (int b = 0; b < k; b++) if (b != a) h += mix(c[b] * 31 + (u64)in[a][b] + 7);
            for (int r = 0; r < M; r++) if (rows[r] >> a & 1) g += rh[r];
            d[a] = ((u64)s[a] << 56) | (mix(h * 3 + g * 5 + c[a]) >> 8);
        }
        memcpy(c, d, sizeof c);
    }
    int ord[MAXK], bl[MAXK + 1], nb = 0;
    for (int a = 0; a < k; a++) ord[a] = a;
    std::sort(ord, ord + k, [&](int a, int b) { return c[a] < c[b] || (c[a] == c[b] && a < b); });
    for (int i = 0; i < k; i++) if (i == 0 || c[ord[i]] != c[ord[i - 1]]) bl[nb++] = i;
    bl[nb] = k;
    int fix = 0; bool first = true; uint8_t cur[MAXM];
    for (;;) {
        int np[MAXK]; for (int i = 0; i < k; i++) np[ord[i]] = i;
        for (int r = 0; r < M; r++) { int v = 0; for (u32 q = rows[r]; q; q &= q - 1) v |= 1 << np[__builtin_ctz(q)]; cur[r] = (uint8_t)v; }
        std::sort(cur, cur + M);
        int cmp = first ? -1 : memcmp(cur, best, (size_t)M);
        if (cmp < 0) { memcpy(best, cur, (size_t)M); fix = 1; first = false; } else if (cmp == 0) fix++;
        int b = 0; while (b < nb && !std::next_permutation(ord + bl[b], ord + bl[b + 1])) b++;
        if (b == nb) break;
    }
    return fix;
}

static u128 fact(int n) { u128 f = 1; for (int i = 2; i <= n; i++) f *= (u128)i; return f; }
static u128 rowSym(const uint8_t* rows) { u128 f = 1; for (int i = 0; i < M;) { int j = i; while (j < M && rows[j] == rows[i]) j++; f *= fact(j - i); i = j; } return f; }

struct Extender {   // all ways to add one more set of size >= every earlier size
    int k, nt, pt[MAXM], mt[MAXM], a[MAXM], o[MAXK], s[MAXK], lo, hi;
    std::unordered_set<string>* out; const uint8_t* rows; u128 ways;   // ways: labelled sets, for SEEDCHECK
    void go(int t, int sz, u128 w) {
        if (t == nt) {
            if (sz < lo) return;
            ways += w;
            uint8_t nr[MAXM], b[MAXM]; int r = 0;
            for (int i = 0; i < nt; i++) for (int c = 0; c < mt[i]; c++) nr[r++] = (uint8_t)(pt[i] | (c < a[i] ? 1 << k : 0));
            canonPattern(nr, k + 1, b);
            out->insert(string((const char*)b, (size_t)M));
            return;
        }
        u128 bin = 1;
        for (int c = 0; c <= mt[t] && sz + c <= hi; c++) {
            if (c) bin = bin * (u128)(mt[t] - c + 1) / (u128)c;
            bool ok = true;
            for (int j = 0; j < k; j++) if ((pt[t] >> j & 1) && o[j] + c > s[j] - Q) ok = false;   // |S_j \ S_new| >= Q
            if (!ok) break;
            a[t] = c;
            for (int j = 0; j < k; j++) if (pt[t] >> j & 1) o[j] += c;
            go(t + 1, sz + c, w * bin);
            for (int j = 0; j < k; j++) if (pt[t] >> j & 1) o[j] -= c;
        }
    }
};

static vector<string> patterns(int T, bool check) {
    int smax = M - Q * Q;                         // each other symbol needs at least Q rows
    vector<string> cur;
    for (int s = Q; s * K <= T && s <= smax; s++) { string x((size_t)M, 0); for (int i = 0; i < s; i++) x[(size_t)(M - 1 - i)] = 1; cur.push_back(x); }
    // ordered tuples with sizes s_1 <= .. <= s_k in a class: M! * prod(mult of each size)! / |Aut|
    auto tuples = [&](const string& F, int k) {
        const uint8_t* rows = (const uint8_t*)F.data(); uint8_t b[MAXM]; int cnt[MAXM + 1] = {0};
        int fix = canonPattern(rows, k, b);
        if (memcmp(b, rows, (size_t)M)) die("canonical form is not idempotent");
        for (int j = 0; j < k; j++) { int s = 0; for (int r = 0; r < M; r++) s += rows[r] >> j & 1; cnt[s]++; }
        u128 w = fact(M) / rowSym(rows); for (int i = 0; i <= M; i++) w *= fact(cnt[i]);
        if (w % (u128)fix) die("tuple count");
        return w / (u128)fix;
    };
    for (int k = 1; k < K; k++) {
        std::unordered_set<string> next; u128 lhs = 0;
        for (const string& F : cur) {
            Extender e; e.k = k; e.nt = 0; e.rows = (const uint8_t*)F.data(); e.out = &next; e.ways = 0;
            for (int r = 0; r < M; r++) { if (r == 0 || e.rows[r] != e.rows[r - 1]) { e.pt[e.nt] = e.rows[r]; e.mt[e.nt++] = 1; } else e.mt[e.nt - 1]++; }
            int tot = 0, big = 0;
            for (int j = 0; j < k; j++) { e.o[j] = 0; e.s[j] = 0; for (int r = 0; r < M; r++) e.s[j] += e.rows[r] >> j & 1; tot += e.s[j]; big = std::max(big, e.s[j]); }
            e.lo = big; e.hi = std::min(smax, (T - tot) / (K - k));   // later sets are not smaller
            if (e.hi >= e.lo) e.go(0, 0, 1);
            if (check) lhs += tuples(F, k) * e.ways;
        }
        cur.assign(next.begin(), next.end());
        std::sort(cur.begin(), cur.end());
        if (check) {
            u128 rhs = 0; for (const string& F : cur) rhs += tuples(F, k + 1);
            printf("SEEDCHECK k=%d classes=%zu ordered tuples: by extension %s, by classes %s %s\n", k + 1, cur.size(), dec(lhs).c_str(), dec(rhs).c_str(), lhs == rhs ? "OK" : "MISMATCH");
            if (lhs != rhs) die("pattern classification failed its double count");
        }
    }
    return cur;
}

// ---------------------------------------------------------------- steps 2-4: one unit
struct Cand { u32 m[MAXV]; };   // m[y] = rows where the column has symbol y; m[0] = S_i

static u32 S[MAXK];
static uint8_t pat[MAXM];
static int n0;
static vector<Cand> L[MAXK], SL;          // SL: what the first column leaves of all lists, one list after another
static vector<u64> RL[MAXK], RS;          // for row r, symbol y: bitset of list members with that symbol there
static int WL[MAXK], WS[MAXK], off[MAXK], TW;      // column j owns words off[j] .. off[j]+WS[j]-1 of the TW words
static vector<u64> adj, stackBuf; static vector<char> have;
static const Cand* pick[MAXK];
static u64 nSol, nLeaf, nMinOk, nFirst, nNode[MAXK + 1], nCand;
static u128 unitLab;      // labelled completions of the current pattern
static u64 firstOrbit, patRowSym, leafWeight;

// lists for step 2
static int gN, gRow[MAXM], gCnt[MAXM], gRem[MAXK]; static uint8_t gSet[MAXM][MAXK]; static int gSeen[MAXK]; static u32 gM[MAXV];
static void listRec(int p, vector<Cand>& out) {
    if (p == gN) {
        Cand c; memset(&c, 0, sizeof c);
        for (int y = 1; y <= Q; y++) { if (pc(gM[y]) < Q) return; c.m[y] = gM[y]; }
        out.push_back(c); return;
    }
    const int r = gRow[p], n = gCnt[p];
    for (int y = 1; y <= Q; y++) {
        int sv[MAXK]; bool ok = true;
        for (int t = 0; t < n; t++) {
            int j = gSet[p][t]; sv[t] = gSeen[j]; gSeen[j] |= 1 << y; gRem[j]--;
            if (Q - pc((u32)gSeen[j]) > gRem[j]) ok = false;
        }
        if (ok) { gM[y] |= 1u << r; listRec(p + 1, out); gM[y] ^= 1u << r; }
        for (int t = 0; t < n; t++) { int j = gSet[p][t]; gSeen[j] = sv[t]; gRem[j]++; }
    }
}
static void makeList(int i) {
    vector<Cand>& out = L[i]; out.clear();
    u32 placed = S[i]; gN = 0;
    int js[MAXK], nj = 0; for (int j = 0; j < K; j++) if (j != i) js[nj++] = j;
    std::sort(js, js + nj, [&](int a, int b) { int x = pc(S[a] & ~S[i]), y = pc(S[b] & ~S[i]); return x < y || (x == y && a < b); });
    auto put = [&](int r) { gRow[gN] = r; gCnt[gN] = 0; for (int j = 0; j < K; j++) if (j != i && (S[j] >> r & 1)) gSet[gN][gCnt[gN]++] = (uint8_t)j; gN++; placed |= 1u << r; };
    for (int t = 0; t < nj; t++) for (u32 x = S[js[t]] & ~placed; x; x &= x - 1) put(__builtin_ctz(x));
    for (int r = 0; r < M; r++) if (!(placed >> r & 1)) put(r);
    for (int j = 0; j < K; j++) { gRem[j] = pc(S[j] & ~S[i]); gSeen[j] = 0; if (j != i && gRem[j] < Q) die("pattern breaks |S_j \\ S_i| >= Q"); }
    memset(gM, 0, sizeof gM);
    listRec(0, out);
    for (Cand& c : out) c.m[0] = S[i];
    nCand += out.size();
}

// Equal rows are kept consecutive: bit r of a run mask says that rows r and r+1 are still interchangeable.
static u32 typeMask[MAXM], sameNext; static int nTypes;
static inline bool sorted(const Cand& f, u32 run) {      // non-decreasing on every run
    for (int y = 2; y <= Q; y++) { const u32 up = (f.m[y] & run) << 1; for (int z = 1; z < y; z++) if (up & f.m[z]) return false; }
    return true;
}
static inline u32 refine(const Cand& f, u32 run) { u32 s = 0; for (int y = 0; y <= Q; y++) s |= f.m[y] & (f.m[y] >> 1); return run & s; }
static u64 runSym(u32 run) { u64 w = 1; int len = 1; for (int r = 0; r < M; r++) if (run >> r & 1) w *= (u64)++len; else len = 1; return w; }

// First column: number of symbol renamings (out of Q!) that give different columns, or 0 if f is not the representative
// of its orbit under (permutations of equal pattern rows) x (Q! symbols).
static u64 symbolOrbit(const Cand& f) {
    if (!sorted(f, sameNext)) return 0;
    u64 w = 1; int tie = 1; u64 stab = 1;
    for (int y = 1; y < Q; y++) {      // count vectors of symbols must be in non-increasing order
        int cmp = 0;
        for (int t = 0; t < nTypes && !cmp; t++) { int a = pc(f.m[y] & typeMask[t]), b = pc(f.m[y + 1] & typeMask[t]); if (a != b) cmp = a > b ? 1 : -1; }
        if (cmp < 0) return 0;
        if (cmp == 0) stab *= (u64)++tie; else tie = 1;
    }
    for (int i = 2; i <= Q; i++) w *= (u64)i;
    return w / stab;
}

// Bitsets have a multiple of 4 words; the kernels below work on 4 words at a time.
typedef u64 Quad __attribute__((vector_size(32)));
static inline Quad load(const u64* p) { Quad q; memcpy(&q, p, sizeof q); return q; }
static inline void addMember(vector<u64>& R, int W, size_t id, const Cand& f) {
    for (int y = 1; y <= Q; y++) for (u32 x = f.m[y]; x; x &= x - 1) R[((size_t)__builtin_ctz(x) * (size_t)Q + (size_t)(y - 1)) * (size_t)W + (id >> 6)] |= 1ULL << (id & 63);
}
// members g of the list such that f^{-1}(x) meets g^{-1}(y) for all x != y in 1..Q
static void compat(const Cand& f, const u64* R, int W, u64* out) {
    const u64* row[MAXV * MAXV * MAXM]; int end[MAXV * MAXV], np = 0, n = 0;
    for (int x = 1; x <= Q; x++) for (int y = 1; y <= Q; y++) if (y != x) { for (u32 q = f.m[x]; q; q &= q - 1) row[n++] = R + ((size_t)__builtin_ctz(q) * (size_t)Q + (size_t)(y - 1)) * (size_t)W; end[np++] = n; }
    for (int w = 0; w < W; w += 4) {
        Quad all = ~Quad{0, 0, 0, 0}; int i = 0;
        for (int p = 0; p < np; p++) { Quad t = load(row[i++] + w); while (i < end[p]) t |= load(row[i++] + w); all &= t; }
        memcpy(out + w, &all, sizeof all);
    }
}

// ---- step 4: all c0, i.e. all partitions of the rows into Q classes, each meeting every one of the K*V symbol classes.
// The classes are taken in the order (size, first row), so every partition appears once and the class taken from R rows
// when q classes are still to come has at most |R|/q rows.  Let n be its size.  In every column it shows all V symbols, hence
// exactly n-V of its rows repeat a symbol there: "repeats in a column <= |R|/q - V" cuts most branches.
enum { CAP = 9 };                                     // repeats are counted up to CAP; beyond it the bound is only weaker
struct Class { u32 set, may, miss, w, lev[CAP + 1]; int spare; };   // set: rows taken; may: rows still allowed; miss: symbol classes not met;
                                                      // lev[i]: columns with at least i repeats (lowest bit of the V-bit field); w: top level
static u32 zSet[MAXK * MAXV], zOf[MAXM], LOWS; static int zN, zCol[MAXM], zCap[MAXV + 1][MAXK * MAXV];   // zOf[r]: which symbol classes contain row r
static void emit() {
    static int A[MAXM + MAXV][MAXK + 1]; const int N = M + V;
    for (int j = 0; j < V; j++) { A[j][0] = V - 1; for (int i = 0; i < K; i++) A[j][i + 1] = j; }
    for (int r = 0; r < M; r++) { A[V + r][0] = zCol[r]; for (int i = 0; i < K; i++) { int y = 0; while (!(pick[i]->m[y] >> r & 1)) y++; A[V + r][i + 1] = y; } }
    for (int a = 0; a <= K; a++) for (int b = a + 1; b <= K; b++) { u32 seen = 0; for (int r = 0; r < N; r++) seen |= 1u << (A[r][a] * V + A[r][b]); if (seen != (u32)((1ULL << (V * V)) - 1)) die("a printed array is not a covering array"); }
    nSol++;
    u64 q = 1; for (int i = 2; i <= Q; i++) q *= (u64)i;
    unitLab += (u128)leafWeight * q;
    if (DUMP) { string s = "S "; for (int r = 0; r < N; r++) for (int i = 0; i <= K; i++) s += char('0' + A[r][i]); puts(s.c_str()); }
}
static void c0class(u32 R, int q, int lo, int first);
static inline bool c0add(Class& s, int r, const int* cap) {      // put row r into the class; false if that breaks the bound
    u32 d = zOf[r] & ~s.miss, e = d;
    if (d) {
        for (int i = 1; i < V; i++) e |= d >> i;
        d = e & LOWS;                                            // columns where the class has this symbol already
        if ((d & s.lev[s.w]) && s.w < CAP) { if (!s.spare) return false; s.spare--; s.lev[++s.w] = 0; }
        for (u32 i = s.w; i; i--) s.lev[i] |= s.lev[i - 1] & d;
    }
    s.miss &= ~zOf[r]; s.set |= 1u << r;
    u32 out = 0;
    for (u32 z = zOf[r]; z; z &= z - 1) { const int t = __builtin_ctz(z); if (pc(zSet[t] & s.set) >= cap[t]) out |= zSet[t]; }   // the later classes need the other rows of this symbol
    if (!s.spare && s.w < CAP) for (u32 z = ~s.miss & (s.lev[s.w] * ((1u << V) - 1)); z; z &= z - 1) out |= zSet[__builtin_ctz(z)];   // a column on the top level cannot take a repeat
    s.may &= ~out;
    return true;
}
static void c0done(u32 R, int q, int lo, int first, u32 A) {
    const int n = pc(A), f = __builtin_ctz(A);
    if (n < lo || (n == lo && f < first)) return;
    for (u32 x = A; x; x &= x - 1) zCol[__builtin_ctz(x)] = Q - q;
    c0class(R & ~A, q - 1, n, f);
}
static void c0grow(u32 R, int q, int lo, int first, const Class& s) {
    if (!s.miss) c0done(R, q, lo, first, s.set);
    u32 x = s.may;                                               // when all symbols are met: one more row, any
    if (s.miss) {
        u32 one = 0, two = 0, three = 0;                         // symbol classes with at least 1, 2, 3 allowed rows
        for (u32 y = s.may; y; y &= y - 1) { const u32 z = zOf[__builtin_ctz(y)]; three |= two & z; two |= one & z; one |= z; }
        if (s.miss & ~one) return;
        const u32 a = s.miss & ~two, b = s.miss & ~three;
        x &= zSet[__builtin_ctz(a ? a : b ? b : s.miss)];
    } else if (!s.spare) return;
    u32 now = s.may;
    for (; x; x &= x - 1) {                                      // the first row of x that belongs to the class; earlier ones do not
        const int r = __builtin_ctz(x); now &= ~(1u << r);
        Class t = s; t.may = now;
        if (c0add(t, r, zCap[q])) c0grow(R, q, lo, first, t);
    }
}
static void c0class(u32 R, int q, int lo, int first) {           // choose the next of the q classes that share the rows R
    if (q == 1) {                                                // it meets every symbol class: the caps left it a row of each
        const int n = pc(R), f = __builtin_ctz(R);
        if (n < lo || (n == lo && f < first)) return;
        for (u32 x = R; x; x &= x - 1) zCol[__builtin_ctz(x)] = Q - 1;
        emit(); return;
    }
    Class s; memset(&s, 0, sizeof s);
    s.spare = pc(R) / q - V; if (s.spare < 0 || s.spare + V < lo) return;
    for (int z = 0; z < zN; z++) { zCap[q][z] = pc(zSet[z] & R) - (q - 1); if (zCap[q][z] < 1) return; }
    s.may = R; s.miss = zN == 32 ? ~0u : (1u << zN) - 1; s.lev[0] = LOWS;
    c0grow(R, q, lo, first, s);
}
static void leaf(u32 run) {
    nLeaf++;
    for (int y = 1; y <= Q; y++) { int t = 0; for (int i = 0; i < K; i++) t += pc(pick[i]->m[y]); if (t < n0) return; }   // symbol 0 must be a rarest one
    nMinOk++;
    leafWeight = firstOrbit * (patRowSym / runSym(run));      // orbit size of the K columns
    zN = 0; memset(zOf, 0, sizeof zOf);
    for (int i = 0; i < K; i++) for (int y = 0; y < V; y++) {
        const u32 z = pick[i]->m[y]; if (pc(z) < Q) return;
        zSet[zN] = z; for (u32 x = z; x; x &= x - 1) zOf[__builtin_ctz(x)] |= 1u << zN;
        zN++;
    }
    c0class((1u << M) - 1, Q, V, -1);
}

// ---- step 3: one member per column, pairwise compatible; the column with the fewest candidates goes next
static void dfs(int depth, u32 rem, const u64* cand, const int* cnt, u32 run) {
    int bj = -1, bc = 1 << 30;
    for (u32 q = rem; q; q &= q - 1) { const int j = __builtin_ctz(q); if (cnt[j] < bc) { bc = cnt[j]; bj = j; } }
    const u32 rest = rem & ~(1u << bj);
    u64* nc = stackBuf.data() + (size_t)(depth + 1) * (size_t)TW; int nn[MAXK];
    for (int w = off[bj]; w < off[bj] + WS[bj]; w++) for (u64 b = cand[w]; b; b &= b - 1) {
        const size_t id = (size_t)w * 64 + (size_t)__builtin_ctzll(b);
        const Cand& g = SL[id];
        if (run && !sorted(g, run)) continue;
        const u32 run2 = run ? refine(g, run) : 0;
        nNode[depth]++;
        pick[bj] = &g;
        if (!rest) { leaf(run2); continue; }
        u64* ad = adj.data() + id * (size_t)TW;
        if (!have[id]) { compat(g, RS.data(), TW, ad); have[id] = 1; }     // bits of its own column are never looked at
        bool ok = true;
        for (u32 q = rest; q; q &= q - 1) {
            const int j = __builtin_ctz(q); int c = 0;
            for (int e = off[j], z = off[j] + WS[j]; e < z; e++) { const u64 v = cand[e] & ad[e]; nc[e] = v; c += pcl(v); }
            if (!c) { ok = false; break; }
            nn[j] = c;
        }
        if (ok) dfs(depth + 1, rest, nc, nn, run2);
    }
}

static void unit(const string& F, u128& mass) {
    memcpy(pat, F.data(), (size_t)M);
    memset(S, 0, sizeof S); n0 = 0; sameNext = 0; nTypes = 0;
    LOWS = 0; for (int i = 0; i < K; i++) LOWS |= 1u << (i * V);
    for (int r = 0; r < M; r++) {
        for (int i = 0; i < K; i++) if (pat[r] >> i & 1) { S[i] |= 1u << r; n0++; }
        if (r + 1 < M && pat[r] == pat[r + 1]) sameNext |= 1u << r;
        if (r == 0 || pat[r] != pat[r - 1]) typeMask[nTypes++] = 0;
        typeMask[nTypes - 1] |= 1u << r;
    }
    unitLab = 0; patRowSym = runSym(sameNext);
    for (int i = 0; i < K; i++) { makeList(i); if (L[i].empty()) return; }
    int fc = -1; size_t bestOrb = 0;
    for (int i = 0; i < K; i++) { size_t n = 0; for (const Cand& f : L[i]) if (symbolOrbit(f)) n++; if (fc < 0 || n < bestOrb) { bestOrb = n; fc = i; } }
    for (int j = 0; j < K; j++) if (j != fc) {
        WL[j] = (int)((L[j].size() + 255) / 256 * 4); RL[j].assign((size_t)M * (size_t)Q * (size_t)WL[j], 0);
        for (size_t h = 0; h < L[j].size(); h++) addMember(RL[j], WL[j], h, L[j][h]);
    }
    static vector<u64> row[MAXK];
    for (const Cand& f : L[fc]) {
        firstOrbit = symbolOrbit(f); if (!firstOrbit) continue;
        nFirst++;
        pick[fc] = &f; bool ok = true; TW = 0; int cnt[MAXK] = {0};
        for (int j = 0; j < K && ok; j++) if (j != fc) {
            row[j].resize((size_t)WL[j]); compat(f, RL[j].data(), WL[j], row[j].data());
            for (int w = 0; w < WL[j]; w++) cnt[j] += pcl(row[j][(size_t)w]);
            if (!cnt[j]) ok = false;
            off[j] = TW; WS[j] = (cnt[j] + 63) / 64; TW += WS[j];
        }
        if (!ok) continue;
        TW = (TW + 3) / 4 * 4;
        SL.resize((size_t)TW * 64); RS.assign((size_t)M * (size_t)Q * (size_t)TW, 0); have.assign(SL.size(), 0); stackBuf.assign((size_t)(K + 1) * (size_t)TW, 0);
        if (adj.size() < SL.size() * (size_t)TW) adj.resize(SL.size() * (size_t)TW);
        for (int j = 0; j < K; j++) if (j != fc) {
            size_t id = (size_t)off[j] * 64;
            for (int w = 0; w < WL[j]; w++) for (u64 b = row[j][(size_t)w]; b; b &= b - 1) {      // bits past the end of the list are zero: no row has them
                SL[id] = L[j][(size_t)w * 64 + (size_t)__builtin_ctzll(b)]; addMember(RS, TW, id, SL[id]); stackBuf[id >> 6] |= 1ULL << (id & 63); id++;
            }
        }
        dfs(0, (u32)((1u << K) - 1) & ~(1u << fc), stackBuf.data(), cnt, refine(f, sameNext));
    }
    uint8_t b[MAXM]; u128 aut = (u128)canonPattern(pat, K, b) * rowSym(pat), all = fact(M) * fact(K);
    if (all % aut) die("group order");
    mass += all / aut * unitLab;
}

int main(int argc, char** argv) {
    if (argc != 6) { fprintf(stderr, "usage: %s V M K SHARDS SHARD\n", argv[0]); return 2; }
    V = atoi(argv[1]); M = atoi(argv[2]); K = atoi(argv[3]); Q = V - 1;
    const long shards = atol(argv[4]), shard = atol(argv[5]);
    if (V < 3 || V > MAXV || K < 2 || K > MAXK || M < V * Q || M > MAXM || K * V > 32 || shards < 1 || shard < 0 || shard >= shards) die("bad parameters");
    DUMP = getenv("DUMP") && *getenv("DUMP") && strcmp(getenv("DUMP"), "0");
    const bool progress = getenv("PROGRESS") != nullptr;
    const long sample = getenv("SAMPLE") ? atol(getenv("SAMPLE")) : -1;
    const double t0 = cpu();
    vector<string> U = patterns(M * K / V, getenv("SEEDCHECK") != nullptr);
    const double t1 = cpu();
    // a unit goes to shard rank(mix(index)) mod SHARDS: a fixed shuffle, the same on every machine
    vector<std::pair<u64, u32>> order; for (size_t i = 0; i < U.size(); i++) order.push_back({mix(i + 12345), (u32)i});
    std::sort(order.begin(), order.end());
    u128 mass = 0; long done = 0, mine = 0; time_t last = time(nullptr); double worst = 0, sum = 0, sq = 0;
    for (size_t i = 0; i < order.size(); i++) if ((long)(i % (size_t)shards) == shard) mine++;
    for (size_t i = 0; i < order.size(); i++) {
        if ((long)(i % (size_t)shards) != shard) continue;
        if (sample >= 0 && done >= sample) break;
        double a = cpu(); unit(U[order[i].second], mass); a = cpu() - a; worst = std::max(worst, a); sum += a; sq += a * a; done++;
        if (progress && time(nullptr) - last >= 60) { last = time(nullptr); fprintf(stderr, "progress units %ld/%ld solutions %llu cpu %.0f s\n", done, mine, (unsigned long long)nSol, cpu() - t0); fflush(stderr); }
    }
    printf("INFO V=%d M=%d K=%d patterns=%zu (%.2f s) lists=%llu first=%llu nodes=", V, M, K, U.size(), t1 - t0, (unsigned long long)nCand, (unsigned long long)nFirst);
    for (int d = 0; d < K - 1; d++) printf("%s%llu", d ? "," : "", (unsigned long long)nNode[d]);
    printf(" cliques=%llu rarest0=%llu\n", (unsigned long long)nLeaf, (unsigned long long)nMinOk);
    printf("INFO cpu=%.2f s per unit mean=%.5f sd=%.5f max=%.3f\n", cpu() - t0, done ? sum / done : 0.0, done > 1 ? __builtin_sqrt(std::max(0.0, (sq - sum * sum / done) / (done - 1))) : 0.0, worst);
    printf("LABELLED %s\n", dec(mass).c_str());
    printf("SHARD %ld/%ld work=%ld of %zu solutions=%llu\n", shard, shards, done, U.size(), (unsigned long long)nSol);
    return 0;
}
