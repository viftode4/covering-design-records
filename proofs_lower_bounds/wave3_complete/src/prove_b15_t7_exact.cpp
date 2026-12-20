// ============================================================================
// Exact 64-Bit Integer-Certified b=15, t=7, max|E|<=3 Prover (24-Thread)
// Targets:
//   - P/Q = 1235/1000 (< 21/17 = 1.235294 < 31/25 = 1.240000):
//       proves C(21,17,7)=16 (EXACT OPT!) and C(31,25,7)>=16!
//   - P/Q = 1227/1000 (< 27/22 = 1.227273):
//       proves C(27,22,7)=16 (EXACT OPT!) + cascade C(28,23,8)!
// ============================================================================
// Union limits: r1<=3, r2<=6, r3<=9, r4<=11, r5<=12, r6<=13, r7<=14.
// Exhaustive S_15 decomposition (all non-listed cases 1-line proved):
//   - No triples (<=15/13), Star (<=14/12), Case3 (<=41/35), Case2B (<=25/21), Case2A (<=24/20)
//   - Case 2-disj (no 3 disjoint triples, E1={0,1,2}, E2={3,4,5}, nu(G_R^proj)<=3 on |R|=9):
//       4/7 Tutte-Berge types have LP <= 11/9 = 1.2222 < 1.227 (DEAD AT ROOT!)
//       K5+K3+K1 & hub+2K3+2K1 have 5k >= 4v + 2 (85<86 for (21,17), 125<126 for (31,25), tie for (27,22))
//       3*K3 ({6,7,8},{9,10,11},{12,13,14}): 3 exact sub-orbits (3K3_no9_14, 3K3_0_910, 3K3_3_910)!
//   - Case 3-disj (E1={0,1,2}, E2={3,4,5}, E3={6,7,8}, |R|=6, r5<=12 => nu(G_R^proj)<=1):
//       Star(9): 5k >= 4v + 3 (85<87, 110<111, 125<127 -> DEAD IN 1 LINE FOR ALL THREE!)
//       K3+3K1 ({9,10,11} triangle, {12,13,14} independent):
//         Since {12,13,14} has no pairs, <=1 of {12,13,14} in supp3 => LP <= 34/28 = 1.2143 < 1.227!
//         Thus >=2 of {12,13,14} have triples (WLOG 12 & 13) => 11 exact orbits (6 in 3DA + 5 in 3DB)!

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

static inline int pop15(uint16_t x) { return __builtin_popcount((unsigned)x); }

static int64_t THR_P = 1235;
static int64_t THR_Q = 1000;
static double  THR_F = 1.235;

static constexpr int N_TRIPLE = 455; // C(15,3) = 7*64 + 7
static constexpr int N_PAIR   = 105; // C(15,2)
static constexpr int N_EDGE   = 560; // 8*64 + 48 -> 9 words
static constexpr uint16_t FULL15 = 0x7FFFu;
static constexpr int64_t  W_SCALE = 1000000LL;

uint16_t ALL_E[N_EDGE];

struct Bit560 {
    uint64_t w[9];
    Bit560() { for (int i = 0; i < 9; ++i) w[i] = 0; }
    inline void set(int i) { w[i >> 6] |= (1ULL << (i & 63)); }
    inline void clr(int i) { w[i >> 6] &= ~(1ULL << (i & 63)); }
    inline bool test(int i) const { return (w[i >> 6] >> (i & 63)) & 1ULL; }
    inline bool empty() const {
        uint64_t a = 0;
        for (int i = 0; i < 9; ++i) a |= w[i];
        return a == 0;
    }
    inline int first() const {
        for (int k = 0; k < 9; ++k) if (w[k]) return (k << 6) + __builtin_ctzll(w[k]);
        return -1;
    }
    inline int popcnt() const {
        int s = 0;
        for (int k = 0; k < 9; ++k) s += __builtin_popcountll(w[k]);
        return s;
    }
};

struct UState {
    std::vector<uint16_t> u[7]; // u[1]..u[6]
};

static inline bool can_add(uint16_t e, const UState& st, bool forbid_3disj) {
    if (forbid_3disj) {
        for (uint16_t x : st.u[2]) if (pop15((uint16_t)(e | x)) > 8) return false;
    }
    for (uint16_t x : st.u[3]) if (pop15((uint16_t)(e | x)) > 11) return false;
    for (uint16_t x : st.u[4]) if (pop15((uint16_t)(e | x)) > 12) return false;
    for (uint16_t x : st.u[5]) if (pop15((uint16_t)(e | x)) > 13) return false;
    for (uint16_t x : st.u[6]) if ((uint16_t)(e | x) == FULL15) return false;
    return true;
}

static UState extend_ustate(const UState& st, uint16_t e) {
    UState ns;
    uint64_t seen_prev[512]; // 32768 bits = 4 KB
    std::memset(seen_prev, 0, sizeof(seen_prev));

    ns.u[1] = st.u[1];
    {
        bool found = false;
        for (uint16_t x : ns.u[1]) {
            seen_prev[x >> 6] |= (1ULL << (x & 63));
            if (x == e) found = true;
        }
        if (!found) {
            ns.u[1].push_back(e);
            seen_prev[e >> 6] |= (1ULL << (e & 63));
        }
    }
    for (int r = 2; r <= 6; ++r) {
        uint64_t seen_cur[512];
        std::memcpy(seen_cur, seen_prev, sizeof(seen_prev));
        ns.u[r].reserve(st.u[r].size() + st.u[r - 1].size());
        for (uint16_t x : st.u[r]) {
            uint64_t bit = 1ULL << (x & 63);
            if (!(seen_cur[x >> 6] & bit)) {
                seen_cur[x >> 6] |= bit;
                ns.u[r].push_back(x);
            }
        }
        // Safe min popcount to ever reach r=7 (15), r=6 (14), r=5 (13), r=4 (12) with size<=3 edges:
        // r=6: need >= 12; r=5: need >= 9 (15-6); r=4: need >= 6 (15-9); r=3: need >= 3
        int min_p = (r == 6 ? 12 : (r == 5 ? 9 : (r == 4 ? 6 : 0)));
        for (uint16_t x : st.u[r - 1]) {
            uint16_t m = (uint16_t)(x | e);
            if (min_p && pop15(m) < min_p) continue;
            uint64_t bit = 1ULL << (m & 63);
            if (!(seen_cur[m >> 6] & bit)) {
                seen_cur[m >> 6] |= bit;
                ns.u[r].push_back(m);
            }
        }
        for (uint16_t x : ns.u[r]) seen_prev[x >> 6] |= (1ULL << (x & 63));
    }
    return ns;
}

static inline int64_t comp_W_int(uint16_t e, const int64_t W[15]) {
    int64_t c = 0;
    uint16_t comp = (uint16_t)(FULL15 ^ e);
    while (comp) { c += W[__builtin_ctz(comp)]; comp &= (uint16_t)(comp - 1); }
    return c;
}

static bool extract_clause_int(const int64_t W[15], const std::vector<uint16_t>& ch,
                               const Bit560& cand, std::vector<int>& out) {
    int64_t S = 0;
    for (int i = 0; i < 15; ++i) { if (W[i] < 0) return false; S += W[i]; }
    if (S <= 0) return false;
    const int64_t rhs = THR_Q * S;
    for (int i = 0; i < 15; ++i) if (THR_P * (S - W[i]) <= rhs) return false;
    for (uint16_t e : ch)        if (THR_P * comp_W_int(e, W) <= rhs) return false;
    out.clear();
    for (int k = 0; k < 9; ++k) {
        uint64_t b = cand.w[k];
        while (b) {
            int idx = (k << 6) | __builtin_ctzll(b);
            if (THR_P * comp_W_int(ALL_E[idx], W) <= rhs) out.push_back(idx);
            b &= b - 1;
        }
    }
    return true;
}

static bool extract_from_double(const double w[15], const std::vector<uint16_t>& ch,
                                const Bit560& cand, std::vector<int>& out) {
    double mx = 0.0;
    for (int i = 0; i < 15; ++i) { if (!(w[i] >= 0.0)) return false; if (w[i] > mx) mx = w[i]; }
    if (mx <= 1e-15) return false;
    int64_t W[15];
    double sc = (double)W_SCALE / mx;
    for (int i = 0; i < 15; ++i) {
        int64_t wi = (int64_t)(w[i] * sc + 0.5);
        W[i] = (wi < 0) ? 0 : wi;
    }
    return extract_clause_int(W, ch, cand, out);
}

static void mwu_shrink(const std::vector<uint16_t>& ch, const Bit560& cand, double w[15], int iters,
                       bool& has_c, std::vector<int>& best_c, std::vector<int>& tmp_c) {
    const double tgt = 1.0 - 1.0 / THR_F;
    uint16_t ce[N_EDGE]; int nc = 0;
    for (int k = 0; k < 9; ++k) {
        uint64_t b = cand.w[k];
        while (b) { ce[nc++] = ALL_E[(k << 6) | __builtin_ctzll(b)]; b &= b - 1; }
    }
    for (int it = 0; it < iters; ++it) {
        double sw = 0.0; for (int i = 0; i < 15; ++i) sw += w[i];
        double inv = 1.0 / sw; for (int i = 0; i < 15; ++i) w[i] *= inv;
        double mch = 0.0; uint16_t wch = 0;
        for (int i = 0; i < 15; ++i) if (w[i] > mch) { mch = w[i]; wch = (uint16_t)(1u << i); }
        for (uint16_t e : ch) {
            double wt = 0.0; uint16_t m = e;
            while (m) { wt += w[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
            if (wt > mch) { mch = wt; wch = e; }
        }
        double step = 0.35 / (1.0 + 0.05 * it);
        if (mch >= tgt - 5e-5) {
            double f = std::exp(-step); uint16_t m = wch;
            while (m) { w[__builtin_ctz(m)] *= f; m &= (uint16_t)(m - 1); }
        } else {
            if (extract_from_double(w, ch, cand, tmp_c)) {
                if (!has_c || tmp_c.size() < best_c.size()) {
                    best_c = tmp_c; has_c = true;
                    if (best_c.empty()) return;
                }
            }
            double mca = 0.0; uint16_t wca = 0; double vg[15] = {0.0}; int nv = 0;
            for (int j = 0; j < nc; ++j) {
                uint16_t e = ce[j]; double wt = 0.0; uint16_t m = e;
                while (m) { wt += w[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                if (wt > mca) { mca = wt; wca = e; }
                if (wt >= tgt - 2e-4) {
                    ++nv; uint16_t m2 = e;
                    while (m2) { vg[__builtin_ctz(m2)] += 1.0; m2 &= (uint16_t)(m2 - 1); }
                }
            }
            if (nv == 0) {
                if (extract_from_double(w, ch, cand, tmp_c)) {
                    if (!has_c || tmp_c.size() < best_c.size()) { best_c = tmp_c; has_c = true; }
                }
                return;
            }
            if (it & 1) {
                double f = std::exp(-step * 0.7); uint16_t m = wca;
                while (m) { w[__builtin_ctz(m)] *= f; m &= (uint16_t)(m - 1); }
            } else {
                double mg = 1e-9;
                for (int i = 0; i < 15; ++i) if (vg[i] > mg) mg = vg[i];
                for (int i = 0; i < 15; ++i) if (vg[i] > 0.0) w[i] *= std::exp(-step * 0.8 * (vg[i] / mg));
            }
        }
    }
    if (extract_from_double(w, ch, cand, tmp_c)) {
        if (!has_c || tmp_c.size() < best_c.size()) { best_c = tmp_c; has_c = true; }
    }
}

static inline bool fast_prune(const std::vector<uint16_t>& ch, const Bit560& cand) {
    uint16_t supp3 = 0, inter3 = FULL15;
    for (uint16_t e : ch) if (pop15(e) == 3) { supp3 |= e; inter3 &= e; }
    for (int k = 0; k < 8; ++k) {
        uint64_t b = cand.w[k];
        if (k == 7) b &= ((1ULL << 7) - 1ULL); // 7*64 + 7 = 455
        while (b) { uint16_t e = ALL_E[(k << 6) | __builtin_ctzll(b)]; supp3 |= e; inter3 &= e; b &= b - 1; }
    }
    // Star-Killing: 14/12 < P/Q
    if (inter3 != 0 && 14LL * THR_Q < 12LL * THR_P) return true;
    // Support s: (45-s)/(39-s) < P/Q (kills ALL s<=12 at 1227/1000!)
    int64_t s = pop15(supp3);
    if ((45LL - s) * THR_Q < (39LL - s) * THR_P) return true;
    // Pair-Absence at s==13: 34/28 = 17/14 < P/Q!
    if (s == 13 && 34LL * THR_Q < 28LL * THR_P) {
        uint16_t rem = (uint16_t)(FULL15 ^ supp3);
        bool has_rem = false;
        for (uint16_t e : ch) if (e == rem) { has_rem = true; break; }
        if (!has_rem) {
            for (int i = N_TRIPLE; i < N_EDGE; ++i)
                if (cand.test(i) && ALL_E[i] == rem) { has_rem = true; break; }
        }
        if (!has_rem) return true;
    }
    return false;
}

static bool find_best_clause(const std::vector<uint16_t>& ch, const Bit560& cand, int depth,
                             bool& has_c, std::vector<int>& best_c) {
    has_c = false; best_c.clear();
    std::vector<int> tmp_c;
    uint16_t s3 = 0;
    for (uint16_t e : ch) if (pop15(e) == 3) s3 |= e;

    auto try_W = [&](const int64_t W[15]) -> bool {
        if (extract_clause_int(W, ch, cand, tmp_c)) {
            if (!has_c || tmp_c.size() < best_c.size()) { best_c = tmp_c; has_c = true; }
            return best_c.empty();
        }
        return false;
    };

    // Fast dual weights on uncovered vertices outside s3
    uint16_t uncov = (uint16_t)(FULL15 ^ s3);
    int ul[15], nu = 0;
    for (int i = 0; i < 15; ++i) if ((uncov >> i) & 1) ul[nu++] = i;
    for (int a = 0; a < nu; ++a)
        for (int b = a + 1; b < nu; ++b) {
            int64_t W[15]; for (int i = 0; i < 15; ++i) W[i] = 2;
            W[ul[a]] = 4; W[ul[b]] = 4;
            if (try_W(W)) return true;
        }
    if (nu >= 3 && nu <= 6) {
        for (int a = 0; a < nu; ++a)
            for (int b = a + 1; b < nu; ++b)
                for (int c = b + 1; c < nu; ++c) {
                    int64_t W[15]; for (int i = 0; i < 15; ++i) W[i] = 2;
                    W[ul[a]] = 3; W[ul[b]] = 3; W[ul[c]] = 3;
                    if (try_W(W)) return true;
                }
    }

    int n_it = (depth == 0 ? 300 : (depth <= 2 ? 150 : 60));
    double w1[15];
    for (int i = 0; i < 15; ++i) w1[i] = ((s3 >> i) & 1) ? 1.0 : 1.5;
    mwu_shrink(ch, cand, w1, n_it, has_c, best_c, tmp_c);
    if (has_c && best_c.empty()) return true;

    if (!has_c || best_c.size() > 3) {
        int cd3[15] = {0};
        for (int k = 0; k < 8; ++k) {
            uint64_t b = cand.w[k];
            if (k == 7) b &= ((1ULL << 7) - 1ULL);
            while (b) {
                uint16_t m = ALL_E[(k << 6) | __builtin_ctzll(b)];
                while (m) { ++cd3[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                b &= b - 1;
            }
        }
        double w2[15];
        for (int i = 0; i < 15; ++i) w2[i] = 1.0 / (1.0 + 0.15 * cd3[i]);
        mwu_shrink(ch, cand, w2, n_it, has_c, best_c, tmp_c);
        if (has_c && best_c.empty()) return true;
    }
    if (!has_c || cand.empty()) {
        double w3[15]; for (int i = 0; i < 15; ++i) w3[i] = 1.0 + 0.02 * i;
        mwu_shrink(ch, cand, w3, 400, has_c, best_c, tmp_c);
        if (has_c && best_c.empty()) return true;
    }
    return false;
}

std::atomic<uint64_t> G_NODES(0), G_PFAST(0), G_PDUAL(0), G_FB(0), G_SURV(0);
std::mutex G_MTX;
std::ofstream G_SURV_OUT;

struct State {
    std::vector<uint16_t> ch, cm;
    UState st;
    Bit560 cand;
    bool forbid_3disj;
    int depth;
};

static State apply_pick(const State& s, int pick, const Bit560& base) {
    State ns; ns.forbid_3disj = s.forbid_3disj; ns.depth = s.depth + 1;
    uint16_t e = ALL_E[pick];
    ns.ch = s.ch; ns.cm = s.cm; ns.ch.push_back(e); ns.cm.push_back(e);
    ns.st = extend_ustate(s.st, e); ns.cand = base;
    for (int k = 0; k < 9; ++k) {
        uint64_t b = ns.cand.w[k];
        while (b) {
            int idx = (k << 6) | __builtin_ctzll(b);
            uint16_t f = ALL_E[idx];
            if ((f & e) == f) { ns.ch.push_back(f); ns.cand.clr(idx); }
            else if (!can_add(f, ns.st, ns.forbid_3disj)) ns.cand.clr(idx);
            b &= b - 1;
        }
    }
    return ns;
}

static void dfs(const State& s, int split_depth, std::vector<State>* jobs) {
    G_NODES.fetch_add(1, std::memory_order_relaxed);
    if (fast_prune(s.ch, s.cand)) { G_PFAST.fetch_add(1, std::memory_order_relaxed); return; }
    bool has_c = false; std::vector<int> cl;
    if (find_best_clause(s.ch, s.cand, s.depth, has_c, cl)) {
        G_PDUAL.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    if (s.cand.empty()) {
        G_SURV.fetch_add(1, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lk(G_MTX);
        if (G_SURV_OUT.is_open()) {
            for (size_t i = 0; i < s.ch.size(); ++i) { if (i) G_SURV_OUT << ' '; G_SURV_OUT << s.ch[i]; }
            G_SURV_OUT << '\n'; G_SURV_OUT.flush();
        }
        return;
    }
    if (jobs && s.depth >= split_depth) { jobs->push_back(s); return; }
    if (!has_c) {
        G_FB.fetch_add(1, std::memory_order_relaxed);
        int pick = s.cand.first(); Bit560 rem = s.cand; rem.clr(pick);
        if (can_add(ALL_E[pick], s.st, s.forbid_3disj)) dfs(apply_pick(s, pick, rem), split_depth, jobs);
        State ex = s; ex.cand = rem; ex.depth = s.depth + 1;
        dfs(ex, split_depth, jobs);
        return;
    }
    int deg[15] = {0};
    for (int idx : cl) { uint16_t m = ALL_E[idx]; while (m) { ++deg[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); } }
    std::sort(cl.begin(), cl.end(), [&](int a, int b) {
        int pa = pop15(ALL_E[a]), pb = pop15(ALL_E[b]);
        if (pa != pb) return pa > pb;
        int sa = 0, sb = 0;
        uint16_t ma = ALL_E[a], mb = ALL_E[b];
        while (ma) { sa += deg[__builtin_ctz(ma)]; ma &= (uint16_t)(ma - 1); }
        while (mb) { sb += deg[__builtin_ctz(mb)]; mb &= (uint16_t)(mb - 1); }
        return sa > sb;
    });
    Bit560 cur = s.cand;
    for (int pick : cl) {
        cur.clr(pick);
        if (!can_add(ALL_E[pick], s.st, s.forbid_3disj)) continue;
        dfs(apply_pick(s, pick, cur), split_depth, jobs);
    }
}

struct RootTask {
    std::string name;
    std::vector<uint16_t> init;
    Bit560 cand;
    bool forbid_3disj;
};

static inline uint16_t m3(int a, int b, int c) { return (uint16_t)((1u<<a)|(1u<<b)|(1u<<c)); }
static bool is_same_blk_pair(uint16_t p9) {
    return (p9 & 0x07u) == p9 || (p9 & 0x38u) == p9 || (p9 & 0x1C0u) == p9;
}

int main(int argc, char** argv) {
    std::string only_prefix = "";
    if (argc >= 3) { THR_P = std::atoll(argv[1]); THR_Q = std::atoll(argv[2]); THR_F = (double)THR_P / (double)THR_Q; }
    if (argc >= 4) G_SURV_OUT.open(argv[3]);
    if (argc >= 5) only_prefix = argv[4];

    int idx = 0;
    for (int a=0;a<15;++a) for (int b=a+1;b<15;++b) for (int c=b+1;c<15;++c) ALL_E[idx++] = m3(a,b,c);
    for (int a=0;a<15;++a) for (int b=a+1;b<15;++b) ALL_E[idx++] = (uint16_t)((1u<<a)|(1u<<b));

    // Build Case 2-disj 3*K3 ({6,7,8}, {9,10,11}, {12,13,14})
    std::set<uint16_t> gr_3k3;
    for (int off : {6, 9, 12})
        for (int a = off; a < off + 3; ++a)
            for (int b = a + 1; b < off + 3; ++b)
                gr_3k3.insert((uint16_t)((1u << a) | (1u << b)));

    Bit560 c_3k3;
    uint16_t maskR9 = (uint16_t)(FULL15 ^ 0x3Fu);
    for (int i = 0; i < N_EDGE; ++i) {
        uint16_t inR = (uint16_t)(ALL_E[i] & maskR9);
        int pr = pop15(inR);
        if (pr <= 1 || (pr == 2 && gr_3k3.count(inR))) c_3k3.set(i);
    }
    uint16_t mask9_14 = (uint16_t)(FULL15 ^ 0x1FFu);
    Bit560 c_3k3_no9_14 = c_3k3;
    Bit560 c_3k3_3_910  = c_3k3;
    for (int i = 0; i < N_TRIPLE; ++i) {
        if (pop15((uint16_t)(ALL_E[i] & mask9_14)) == 2) {
            c_3k3_no9_14.clr(i);
            if (ALL_E[i] & 1u) c_3k3_3_910.clr(i); // exclude {0, u, v} in {9..14}
        }
    }

    // Build Case 3-disj K3+3K1 ({9,10,11} triangle, {12,13,14} independent)
    std::set<uint16_t> gr_k3 = {(uint16_t)((1u<<9)|(1u<<10)), (uint16_t)((1u<<9)|(1u<<11)), (uint16_t)((1u<<10)|(1u<<11))};
    Bit560 c_3d_base;
    for (int i = 0; i < N_EDGE; ++i) {
        uint16_t inR = (uint16_t)(ALL_E[i] & mask9_14);
        int pr = pop15(inR);
        if (pr <= 1 || (pr == 2 && gr_k3.count(inR))) c_3d_base.set(i);
    }
    uint16_t mask12_14 = (uint16_t)((1u<<12)|(1u<<13)|(1u<<14));
    Bit560 c_3d_B = c_3d_base;
    for (int i = 0; i < N_TRIPLE; ++i) {
        if (ALL_E[i] & mask12_14) {
            uint16_t p9 = (uint16_t)(ALL_E[i] & 0x1FFu);
            if (is_same_blk_pair(p9)) c_3d_B.clr(i);
        }
    }

    std::vector<RootTask> tasks;
    // 3 exact sub-orbits of Case 2-disj 3*K3 (given {0,6,7} WLOG)
    tasks.push_back({"3K3_no9_14", {m3(0,1,2), m3(3,4,5), m3(0,6,7)}, c_3k3_no9_14, true});
    tasks.push_back({"3K3_0_910",  {m3(0,1,2), m3(3,4,5), m3(0,6,7), m3(0,9,10)}, c_3k3, true});
    tasks.push_back({"3K3_3_910",  {m3(0,1,2), m3(3,4,5), m3(0,6,7), m3(3,9,10)}, c_3k3_3_910, true});

    // 11 exact orbits of Case 3-disj K3+3K1 on (T1 on 12, T2 on 13; progressive exclusion on {13,14}!)
    auto orb_3dA = [](uint16_t p9) -> int {
        if (p9 == 0x03u) return 0;
        if (p9 == 0x05u || p9 == 0x06u) return 1;
        if ((p9 & 0x03u) && (p9 & 0x1F8u)) return 2;
        if ((p9 & 0x04u) && (p9 & 0x1F8u)) return 3;
        if ((p9 & 0x38u) == p9 || (p9 & 0x1C0u) == p9) return 4;
        return 5;
    };
    const uint16_t rep_3dA[6] = { m3(0,1,13), m3(0,2,13), m3(0,3,13), m3(2,3,13), m3(3,4,13), m3(3,6,13) };
    const char*    nam_3dA[6] = { "3DA_01", "3DA_02", "3DA_03", "3DA_23", "3DA_34", "3DA_36" };
    for (int o = 0; o < 6; ++o) {
        Bit560 c = c_3d_base;
        for (int i = 0; i < N_TRIPLE; ++i) {
            if (ALL_E[i] & ((1u << 13) | (1u << 14))) {
                uint16_t p9 = (uint16_t)(ALL_E[i] & 0x1FFu);
                if (orb_3dA(p9) < o) c.clr(i);
            }
        }
        tasks.push_back({nam_3dA[o], {m3(0,1,2), m3(3,4,5), m3(6,7,8), m3(0,1,12), rep_3dA[o]}, c, false});
    }

    auto orb_3dB = [](uint16_t p9) -> int {
        if (p9 == ((1u<<0)|(1u<<3))) return 0;
        if (((p9 & (1u<<0)) && (p9 & 0x30u)) || ((p9 & (1u<<3)) && (p9 & 0x06u))) return 1;
        if ((p9 & ((1u<<0)|(1u<<3))) && (p9 & 0x1C0u)) return 2;
        if ((p9 & 0x06u) && (p9 & 0x30u)) return 3;
        return 4;
    };
    const uint16_t rep_3dB[5] = { m3(0,3,13), m3(0,4,13), m3(0,6,13), m3(1,4,13), m3(1,6,13) };
    const char*    nam_3dB[5] = { "3DB_03", "3DB_04", "3DB_06", "3DB_14", "3DB_16" };
    for (int o = 0; o < 5; ++o) {
        Bit560 c = c_3d_B;
        for (int i = 0; i < N_TRIPLE; ++i) {
            if (ALL_E[i] & ((1u << 13) | (1u << 14))) {
                uint16_t p9 = (uint16_t)(ALL_E[i] & 0x1FFu);
                if (orb_3dB(p9) < o) c.clr(i);
            }
        }
        tasks.push_back({nam_3dB[o], {m3(0,1,2), m3(3,4,5), m3(6,7,8), m3(0,3,12), rep_3dB[o]}, c, false});
    }

    std::printf("=== Exact 64-Bit Integer-Certified b=15, t=7, max|E|<=3 Prover (24-Thread) ===\n");
    std::printf("Threshold: P/Q = %lld / %lld = %.6f\n", (long long)THR_P, (long long)THR_Q, THR_F);
    std::fflush(stdout);

    auto t0 = std::chrono::steady_clock::now();
    for (auto& task : tasks) {
        if (!only_prefix.empty() && task.name.find(only_prefix) != 0) continue;
        auto tc = std::chrono::steady_clock::now();
        uint64_t n0=G_NODES.load(), pf0=G_PFAST.load(), pd0=G_PDUAL.load(), fb0=G_FB.load(), sv0=G_SURV.load();

        State root; root.forbid_3disj = task.forbid_3disj; root.depth = 0; root.cand = task.cand;
        bool init_ok = true;
        for (uint16_t e : task.init) {
            if (!can_add(e, root.st, root.forbid_3disj)) { init_ok = false; break; }
            root.ch.push_back(e); root.cm.push_back(e);
            root.st = extend_ustate(root.st, e);
        }
        if (!init_ok) {
            std::printf("  [TASK %-14s] INFEASIBLE AT INIT | 0.000s\n", task.name.c_str());
            continue;
        }
        for (int k = 0; k < 9; ++k) {
            uint64_t b = root.cand.w[k];
            while (b) {
                int i = (k << 6) | __builtin_ctzll(b);
                uint16_t f = ALL_E[i];
                bool dup = false, sub = false;
                for (uint16_t e : root.cm) { if (f == e) dup = true; else if ((f & e) == f) sub = true; }
                if (dup) root.cand.clr(i);
                else if (sub) { root.ch.push_back(f); root.cand.clr(i); }
                else if (!can_add(f, root.st, root.forbid_3disj)) root.cand.clr(i);
                b &= b - 1;
            }
        }
        int ic = root.cand.popcnt();
        std::vector<State> jobs;
        dfs(root, 2, &jobs);
        std::atomic<size_t> nj(0), dj(0);
        std::vector<std::thread> ths;
        for (int t = 0; t < 24; ++t) {
            ths.emplace_back([&]() {
                while (true) {
                    size_t j = nj.fetch_add(1);
                    if (j >= jobs.size()) break;
                    dfs(jobs[j], 999999, nullptr);
                    size_t d = dj.fetch_add(1) + 1;
                    if (jobs.size() >= 400 && (d % 400 == 0 || d == jobs.size())) {
                        std::lock_guard<std::mutex> lk(G_MTX);
                        double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - tc).count();
                        if (el >= 4.0) {
                            std::printf("    [PROG %-12s] %zu/%zu jobs | nodes=%llu fb=%llu surv=%llu | %.1fs\n",
                                        task.name.c_str(), d, jobs.size(),
                                        (unsigned long long)(G_NODES.load() - n0),
                                        (unsigned long long)(G_FB.load() - fb0),
                                        (unsigned long long)(G_SURV.load() - sv0), el);
                            std::fflush(stdout);
                        }
                    }
                }
            });
        }
        for (auto& th : ths) th.join();
        double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - tc).count();
        std::printf("  [TASK %-14s] cand=%3d jobs=%5zu | nodes=%9llu pfast=%6llu pdual=%9llu fb=%5llu surv=%4llu | %.3fs\n",
                    task.name.c_str(), ic, jobs.size(),
                    (unsigned long long)(G_NODES.load() - n0), (unsigned long long)(G_PFAST.load() - pf0),
                    (unsigned long long)(G_PDUAL.load() - pd0), (unsigned long long)(G_FB.load() - fb0),
                    (unsigned long long)(G_SURV.load() - sv0), sec);
        std::fflush(stdout);
    }
    double tot = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("=== DONE in %.3fs | TOTAL nodes=%llu pfast=%llu pdual=%llu fb=%llu survivors=%llu ===\n",
                tot, (unsigned long long)G_NODES.load(), (unsigned long long)G_PFAST.load(),
                (unsigned long long)G_PDUAL.load(), (unsigned long long)G_FB.load(), (unsigned long long)G_SURV.load());
    return 0;
}
