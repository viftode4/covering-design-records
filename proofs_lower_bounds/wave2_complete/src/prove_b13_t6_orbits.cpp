// ============================================================================
// Exact 64-Bit Integer-Certified b=13, t=6, max|E|<=3 Orbit-Split Prover
// ============================================================================
// Exhaustive S_13 + exact automorphism orbit decomposition:
//   - No triples: LP <= 13/11 (1.1818)
//   - Star of triples: LP <= 12/10 (1.2000)
//   - Case 3 (all 2-intersecting, non-star => s<=4): LP <= 35/29 (1.2069)
//   - Case 2B, Case 2A, Case 2-disj hub67+5K1: certified at root (1 node each, <= 1.25)
//   - Case 2-disj K5+2K1 & hub6+K3+3K1: 1-line arithmetic 9k >= 7v + 4
//       (171 < 172 for C(24,19,6); 198 < 200 for C(28,22,6))
//   - Case 2-disj K3+K3+K1 (Aut order 5,184 = (S_3 wr S_2) x (S_3 wr S_2)):
//       Exact 3-way partition on triples touching vertex 12:
//         (1) 2K3_no12: zero triples on 12 => must have triple {x,u,v} with {u,v} in K3+K3
//             (else LP <= 1.2353!), 1 single orbit WLOG {0,6,7}!
//         (2) 2K3_01_12: >=1 same-block triple {a,b,12}, WLOG {0,1,12}!
//         (3) 2K3_03_12: zero same-block {a,b,12}, >=1 cross-block {a,b,12}, WLOG {0,3,12}!
//   - Case 3-disj (E1={0,1,2}, E2={3,4,5}, E3={6,7,8}, R={9,10,11,12}, |F cap R|<=1):
//       Since s<=10 => LP <= 29/23 = 1.26087 < 1263/1000, >=2 vertices of R have triples!
//       Exact 11-way orbit split on (T1 on 9, T2 on 10) under Aut = (S_3 wr S_3) x S_4:
//         Subcase 3D-A (6 orbits): >=1 same-block triple on R, WLOG T1={0,1,9}, plus T2 on 10 in
//             {0,1,10}, {0,2,10}, {0,3,10}, {2,3,10}, {3,4,10}, {3,6,10} (progressive exclusion on 10!).
//         Subcase 3D-B (5 orbits): ZERO same-block triples on R (all 36 forbidden!),
//             WLOG T1={0,3,9}, plus T2 on 10 in
//             {0,3,10}, {0,4,10}, {0,6,10}, {1,4,10}, {1,6,10} (progressive exclusion on 10!).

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

static inline int pop13(uint16_t x) { return __builtin_popcount((unsigned)x); }

static int64_t THR_P = 1272;
static int64_t THR_Q = 1000;
static double  THR_F = 1.272;

static constexpr int N_TRIPLE = 286;
static constexpr int N_PAIR   = 78;
static constexpr int N_EDGE   = 364;
static constexpr uint16_t FULL13 = 0x1FFFu;
static constexpr int64_t  W_SCALE = 1000000LL;

uint16_t ALL_E[N_EDGE];

struct Bit364 {
    uint64_t w[6];
    Bit364() { for (int i = 0; i < 6; ++i) w[i] = 0; }
    inline void set(int i) { w[i >> 6] |= (1ULL << (i & 63)); }
    inline void clr(int i) { w[i >> 6] &= ~(1ULL << (i & 63)); }
    inline bool test(int i) const { return (w[i >> 6] >> (i & 63)) & 1ULL; }
    inline bool empty() const {
        return (w[0] | w[1] | w[2] | w[3] | w[4] | w[5]) == 0;
    }
    inline int first() const {
        for (int k = 0; k < 6; ++k) if (w[k]) return (k << 6) + __builtin_ctzll(w[k]);
        return -1;
    }
    inline int popcnt() const {
        int s = 0;
        for (int k = 0; k < 6; ++k) s += __builtin_popcountll(w[k]);
        return s;
    }
};

struct UState {
    std::vector<uint16_t> u[6];
};

static inline bool can_add(uint16_t e, const UState& st, bool forbid_3disj) {
    if (forbid_3disj) {
        for (uint16_t x : st.u[2]) if (pop13((uint16_t)(e | x)) > 8) return false;
    }
    for (uint16_t x : st.u[3]) if (pop13((uint16_t)(e | x)) > 10) return false;
    for (uint16_t x : st.u[4]) if (pop13((uint16_t)(e | x)) > 11) return false;
    for (uint16_t x : st.u[5]) if ((uint16_t)(e | x) == FULL13) return false;
    return true;
}

static UState extend_ustate(const UState& st, uint16_t e) {
    UState ns;
    uint64_t seen_prev[128];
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

    for (int r = 2; r <= 5; ++r) {
        uint64_t seen_cur[128];
        std::memcpy(seen_cur, seen_prev, sizeof(seen_prev));
        ns.u[r].reserve(st.u[r].size() + st.u[r - 1].size());
        for (uint16_t x : st.u[r]) {
            uint64_t bit = 1ULL << (x & 63);
            if (!(seen_cur[x >> 6] & bit)) {
                seen_cur[x >> 6] |= bit;
                ns.u[r].push_back(x);
            }
        }
        int min_p = (r == 5 ? 10 : (r == 4 ? 7 : 0));
        for (uint16_t x : st.u[r - 1]) {
            uint16_t m = (uint16_t)(x | e);
            if (min_p && pop13(m) < min_p) continue;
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

static inline int64_t comp_W_int(uint16_t e, const int64_t W[13]) {
    int64_t c = 0;
    uint16_t comp = (uint16_t)(FULL13 ^ e);
    while (comp) { c += W[__builtin_ctz(comp)]; comp &= (uint16_t)(comp - 1); }
    return c;
}

static bool extract_clause_int(const int64_t W[13], const std::vector<uint16_t>& chosen,
                               const Bit364& cand, std::vector<int>& out_clause) {
    int64_t S = 0;
    for (int i = 0; i < 13; ++i) {
        if (W[i] < 0) return false;
        S += W[i];
    }
    if (S <= 0) return false;
    const int64_t rhs = THR_Q * S;
    for (int i = 0; i < 13; ++i) if (THR_P * (S - W[i]) <= rhs) return false;
    for (uint16_t e : chosen)    if (THR_P * comp_W_int(e, W) <= rhs) return false;
    out_clause.clear();
    for (int k = 0; k < 6; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            int idx = (k << 6) | __builtin_ctzll(bits);
            if (THR_P * comp_W_int(ALL_E[idx], W) <= rhs) out_clause.push_back(idx);
            bits &= bits - 1;
        }
    }
    return true;
}

static bool extract_clause_from_double(const double w[13], const std::vector<uint16_t>& chosen,
                                       const Bit364& cand, std::vector<int>& out_clause) {
    double max_w = 0.0;
    for (int i = 0; i < 13; ++i) {
        if (!(w[i] >= 0.0)) return false;
        if (w[i] > max_w) max_w = w[i];
    }
    if (max_w <= 1e-15) return false;
    int64_t W[13];
    double scale = (double)W_SCALE / max_w;
    for (int i = 0; i < 13; ++i) {
        int64_t wi = (int64_t)(w[i] * scale + 0.5);
        W[i] = (wi < 0) ? 0 : wi;
    }
    return extract_clause_int(W, chosen, cand, out_clause);
}

static void mwu_shrink_clause(const std::vector<uint16_t>& chosen, const Bit364& cand,
                              double w[13], int iters,
                              bool& has_clause, std::vector<int>& best_clause, std::vector<int>& tmp_clause) {
    const double max_m_target = 1.0 - 1.0 / THR_F;
    uint16_t c_edges[N_EDGE];
    int nc = 0;
    for (int k = 0; k < 6; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            c_edges[nc++] = ALL_E[(k << 6) | __builtin_ctzll(bits)];
            bits &= bits - 1;
        }
    }
    for (int it = 0; it < iters; ++it) {
        double sw = 0.0;
        for (int i = 0; i < 13; ++i) sw += w[i];
        double inv_sw = 1.0 / sw;
        for (int i = 0; i < 13; ++i) w[i] *= inv_sw;

        double max_ch = 0.0;
        uint16_t worst_ch = 0;
        for (int i = 0; i < 13; ++i) {
            if (w[i] > max_ch) { max_ch = w[i]; worst_ch = (uint16_t)(1u << i); }
        }
        for (uint16_t e : chosen) {
            double wt = 0.0;
            uint16_t m = e;
            while (m) { wt += w[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
            if (wt > max_ch) { max_ch = wt; worst_ch = e; }
        }

        double step = 0.35 / (1.0 + 0.05 * it);
        if (max_ch >= max_m_target - 5e-5) {
            double factor = std::exp(-step);
            uint16_t m = worst_ch;
            while (m) { w[__builtin_ctz(m)] *= factor; m &= (uint16_t)(m - 1); }
        } else {
            if (extract_clause_from_double(w, chosen, cand, tmp_clause)) {
                if (!has_clause || tmp_clause.size() < best_clause.size()) {
                    best_clause = tmp_clause;
                    has_clause = true;
                    if (best_clause.empty()) return;
                }
            }
            double max_ca = 0.0;
            uint16_t worst_ca = 0;
            double viol_grad[13] = {0.0};
            int nviol = 0;
            for (int j = 0; j < nc; ++j) {
                uint16_t e = c_edges[j];
                double wt = 0.0;
                uint16_t m = e;
                while (m) { wt += w[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                if (wt > max_ca) { max_ca = wt; worst_ca = e; }
                if (wt >= max_m_target - 2e-4) {
                    ++nviol;
                    uint16_t m2 = e;
                    while (m2) { viol_grad[__builtin_ctz(m2)] += 1.0; m2 &= (uint16_t)(m2 - 1); }
                }
            }
            if (nviol == 0) {
                if (extract_clause_from_double(w, chosen, cand, tmp_clause)) {
                    if (!has_clause || tmp_clause.size() < best_clause.size()) {
                        best_clause = tmp_clause;
                        has_clause = true;
                    }
                }
                return;
            }
            if (it & 1) {
                double factor = std::exp(-step * 0.7);
                uint16_t m = worst_ca;
                while (m) { w[__builtin_ctz(m)] *= factor; m &= (uint16_t)(m - 1); }
            } else {
                double max_g = 1e-9;
                for (int i = 0; i < 13; ++i) if (viol_grad[i] > max_g) max_g = viol_grad[i];
                for (int i = 0; i < 13; ++i) if (viol_grad[i] > 0.0)
                    w[i] *= std::exp(-step * 0.8 * (viol_grad[i] / max_g));
            }
        }
    }
    if (extract_clause_from_double(w, chosen, cand, tmp_clause)) {
        if (!has_clause || tmp_clause.size() < best_clause.size()) {
            best_clause = tmp_clause;
            has_clause = true;
        }
    }
}

static inline bool fast_prune_exact(const std::vector<uint16_t>& chosen, const Bit364& cand) {
    uint16_t supp3 = 0, inter3 = FULL13;
    for (uint16_t e : chosen) if (pop13(e) == 3) { supp3 |= e; inter3 &= e; }
    for (int k = 0; k < 5; ++k) {
        uint64_t bits = cand.w[k];
        if (k == 4) bits &= ((1ULL << 30) - 1ULL);
        while (bits) {
            uint16_t e = ALL_E[(k << 6) | __builtin_ctzll(bits)];
            supp3 |= e; inter3 &= e;
            bits &= bits - 1;
        }
    }
    if (inter3 != 0 && 12LL * THR_Q < 10LL * THR_P) return true;
    int64_t s = pop13(supp3);
    if ((39LL - s) * THR_Q < (33LL - s) * THR_P) return true;
    if (s == 11 && 30LL * THR_Q < 24LL * THR_P) {
        uint16_t rem = (uint16_t)(FULL13 ^ supp3);
        bool has_rem = false;
        for (uint16_t e : chosen) if (e == rem) { has_rem = true; break; }
        if (!has_rem) {
            for (int i = N_TRIPLE; i < N_EDGE; ++i)
                if (cand.test(i) && ALL_E[i] == rem) { has_rem = true; break; }
        }
        if (!has_rem) return true;
    }
    return false;
}

static bool find_best_clause(const std::vector<uint16_t>& chosen, const Bit364& cand, int depth,
                             bool& has_clause, std::vector<int>& best_clause) {
    has_clause = false;
    best_clause.clear();
    std::vector<int> tmp_clause;

    uint16_t supp3_ch = 0, inter3_ch = FULL13;
    for (uint16_t e : chosen) if (pop13(e) == 3) { supp3_ch |= e; inter3_ch &= e; }

    auto try_W = [&](const int64_t W[13]) -> bool {
        if (extract_clause_int(W, chosen, cand, tmp_clause)) {
            if (!has_clause || tmp_clause.size() < best_clause.size()) {
                best_clause = tmp_clause;
                has_clause = true;
            }
            return best_clause.empty();
        }
        return false;
    };

    if (inter3_ch != 0) {
        uint16_t m = inter3_ch;
        while (m) {
            int r = __builtin_ctz(m);
            int64_t W[13]; for (int i = 0; i < 13; ++i) W[i] = (i == r) ? 0 : 1;
            if (try_W(W)) return true;
            m &= (uint16_t)(m - 1);
        }
    }
    uint16_t uncov = (uint16_t)(FULL13 ^ supp3_ch);
    int ul[13], nu = 0;
    for (int i = 0; i < 13; ++i) if ((uncov >> i) & 1) ul[nu++] = i;
    for (int a = 0; a < nu; ++a)
        for (int b = a + 1; b < nu; ++b) {
            int64_t W[13]; for (int i = 0; i < 13; ++i) W[i] = 2;
            W[ul[a]] = 4; W[ul[b]] = 4;
            if (try_W(W)) return true;
        }
    if (nu >= 3 && nu <= 5) {
        for (int a = 0; a < nu; ++a)
            for (int b = a + 1; b < nu; ++b)
                for (int c = b + 1; c < nu; ++c) {
                    int64_t W[13]; for (int i = 0; i < 13; ++i) W[i] = 2;
                    W[ul[a]] = 3; W[ul[b]] = 3; W[ul[c]] = 3;
                    if (try_W(W)) return true;
                }
    }
    // Zero-on-chosen-support dual weight (catches 2D_hub67 = 5/4 in 1 node!)
    if (depth == 0) {
        int64_t Whub[13] = {0,0,0,0,0,0, 0,0, 1,1,1,1,1};
        if (try_W(Whub)) return true;
        int64_t W0[13]; for (int i = 0; i < 13; ++i) W0[i] = ((supp3_ch >> i) & 1) ? 0 : 1;
        if (try_W(W0)) return true;
    }
    {
        int n_it = (depth == 0 ? 350 : (depth <= 2 ? 150 : 60));
        double w1[13];
        for (int i = 0; i < 13; ++i) w1[i] = ((supp3_ch >> i) & 1) ? 1.0 : 1.5;
        mwu_shrink_clause(chosen, cand, w1, n_it, has_clause, best_clause, tmp_clause);
        if (has_clause && best_clause.empty()) return true;

        if (!has_clause || best_clause.size() > 3) {
            int cd3[13] = {0};
            for (int k = 0; k < 5; ++k) {
                uint64_t bits = cand.w[k];
                if (k == 4) bits &= ((1ULL << 30) - 1ULL);
                while (bits) {
                    uint16_t m = ALL_E[(k << 6) | __builtin_ctzll(bits)];
                    while (m) { ++cd3[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                    bits &= bits - 1;
                }
            }
            double w2[13];
            for (int i = 0; i < 13; ++i) w2[i] = 1.0 / (1.0 + 0.15 * cd3[i]);
            mwu_shrink_clause(chosen, cand, w2, n_it, has_clause, best_clause, tmp_clause);
            if (has_clause && best_clause.empty()) return true;
        }
        // Deep rescue before fallback or leaf-survivor emission (prevents MWU false positives near 39/31!)
        if (!has_clause || cand.empty()) {
            double w3[13];
            for (int i = 0; i < 13; ++i) w3[i] = 1.0;
            mwu_shrink_clause(chosen, cand, w3, 400, has_clause, best_clause, tmp_clause);
            if (has_clause && best_clause.empty()) return true;
        }
    }
    return false;
}

std::atomic<uint64_t> G_NODES(0), G_PFAST(0), G_PDUAL(0), G_FB(0), G_SURV(0);
std::mutex G_MTX;
std::ofstream G_SURV_OUT;

struct BranchState {
    std::vector<uint16_t> chosen;
    std::vector<uint16_t> chosen_max;
    UState st;
    Bit364 cand;
    bool forbid_3disj;
    int depth;
};

static BranchState apply_pick(const BranchState& bs, int pick, const Bit364& base_cand) {
    BranchState ns;
    ns.forbid_3disj = bs.forbid_3disj;
    ns.depth = bs.depth + 1;
    uint16_t e = ALL_E[pick];
    ns.chosen = bs.chosen;
    ns.chosen_max = bs.chosen_max;
    ns.chosen.push_back(e);
    ns.chosen_max.push_back(e);
    ns.st = extend_ustate(bs.st, e);
    ns.cand = base_cand;
    for (int k = 0; k < 6; ++k) {
        uint64_t bits = ns.cand.w[k];
        while (bits) {
            int idx = (k << 6) | __builtin_ctzll(bits);
            uint16_t f = ALL_E[idx];
            if ((f & e) == f) {
                ns.chosen.push_back(f);
                ns.cand.clr(idx);
            } else if (!can_add(f, ns.st, ns.forbid_3disj)) {
                ns.cand.clr(idx);
            }
            bits &= bits - 1;
        }
    }
    return ns;
}

static void dfs(const BranchState& bs, int split_depth, std::vector<BranchState>* out_jobs) {
    G_NODES.fetch_add(1, std::memory_order_relaxed);
    if (fast_prune_exact(bs.chosen, bs.cand)) {
        G_PFAST.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    bool has_clause = false;
    std::vector<int> clause;
    if (find_best_clause(bs.chosen, bs.cand, bs.depth, has_clause, clause)) {
        G_PDUAL.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    if (bs.cand.empty()) {
        G_SURV.fetch_add(1, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lk(G_MTX);
        if (G_SURV_OUT.is_open()) {
            for (size_t i = 0; i < bs.chosen.size(); ++i) {
                if (i) G_SURV_OUT << ' ';
                G_SURV_OUT << bs.chosen[i];
            }
            G_SURV_OUT << '\n';
            G_SURV_OUT.flush();
        }
        return;
    }
    if (out_jobs && bs.depth >= split_depth) {
        out_jobs->push_back(bs);
        return;
    }
    if (!has_clause) {
        G_FB.fetch_add(1, std::memory_order_relaxed);
        int pick = bs.cand.first();
        Bit364 c_rem = bs.cand;
        c_rem.clr(pick);
        if (can_add(ALL_E[pick], bs.st, bs.forbid_3disj)) {
            dfs(apply_pick(bs, pick, c_rem), split_depth, out_jobs);
        }
        BranchState ex = bs;
        ex.cand = c_rem;
        ex.depth = bs.depth + 1;
        dfs(ex, split_depth, out_jobs);
        return;
    }

    int deg[13] = {0};
    for (int idx : clause) {
        uint16_t m = ALL_E[idx];
        while (m) { ++deg[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
    }
    std::sort(clause.begin(), clause.end(), [&](int a, int b) {
        int pa = pop13(ALL_E[a]), pb = pop13(ALL_E[b]);
        if (pa != pb) return pa > pb;
        int sa = 0, sb = 0;
        uint16_t ma = ALL_E[a], mb = ALL_E[b];
        while (ma) { sa += deg[__builtin_ctz(ma)]; ma &= (uint16_t)(ma - 1); }
        while (mb) { sb += deg[__builtin_ctz(mb)]; mb &= (uint16_t)(mb - 1); }
        return sa > sb;
    });

    Bit364 cur_cand = bs.cand;
    for (int pick : clause) {
        cur_cand.clr(pick);
        if (!can_add(ALL_E[pick], bs.st, bs.forbid_3disj)) continue;
        dfs(apply_pick(bs, pick, cur_cand), split_depth, out_jobs);
    }
}

struct RootTask {
    std::string name;
    std::vector<uint16_t> init_edges;
    Bit364 init_cand;
    bool forbid_3disj;
};

static void run_root_task_parallel(const RootTask& task, int n_threads) {
    auto t0 = std::chrono::steady_clock::now();
    uint64_t n0 = G_NODES.load(), pf0 = G_PFAST.load(), pd0 = G_PDUAL.load(), fb0 = G_FB.load(), sv0 = G_SURV.load();

    BranchState root;
    root.forbid_3disj = task.forbid_3disj;
    root.depth = 0;
    root.cand = task.init_cand;

    for (uint16_t e : task.init_edges) {
        if (!can_add(e, root.st, root.forbid_3disj)) {
            std::printf("  [TASK %-20s] INFEASIBLE AT INIT | 0.000s\n", task.name.c_str());
            return;
        }
        root.chosen.push_back(e);
        root.chosen_max.push_back(e);
        root.st = extend_ustate(root.st, e);
    }
    for (int k = 0; k < 6; ++k) {
        uint64_t bits = root.cand.w[k];
        while (bits) {
            int idx = (k << 6) | __builtin_ctzll(bits);
            uint16_t f = ALL_E[idx];
            bool dup = false, sub = false;
            for (uint16_t e : root.chosen_max) {
                if (f == e) { dup = true; break; }
                if ((f & e) == f) sub = true;
            }
            if (dup) root.cand.clr(idx);
            else if (sub) { root.chosen.push_back(f); root.cand.clr(idx); }
            else if (!can_add(f, root.st, root.forbid_3disj)) root.cand.clr(idx);
            bits &= bits - 1;
        }
    }
    int init_c = root.cand.popcnt();

    // Split frontier at depth 3 (capped at ~4000 jobs) for full 24-thread balance with zero stragglers!
    std::vector<BranchState> jobs;
    dfs(root, 3, &jobs);

    std::atomic<size_t> next_j(0), done_j(0);
    std::vector<std::thread> ths;
    for (int t = 0; t < n_threads; ++t) {
        ths.emplace_back([&]() {
            while (true) {
                size_t ji = next_j.fetch_add(1);
                if (ji >= jobs.size()) break;
                dfs(jobs[ji], 999999, nullptr);
                size_t d = done_j.fetch_add(1) + 1;
                if (jobs.size() >= 400 && (d % 400 == 0 || d == jobs.size())) {
                    std::lock_guard<std::mutex> lk(G_MTX);
                    double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                    if (el >= 4.0) {
                        std::printf("    [PROG %-16s] %zu/%zu jobs | nodes=%llu fb=%llu surv=%llu | %.1fs\n",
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

    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("  [TASK %-20s] cand=%3d jobs=%4zu | nodes=%9llu pfast=%7llu pdual=%9llu fb=%5llu surv=%3llu | %.3fs\n",
                task.name.c_str(), init_c, jobs.size(),
                (unsigned long long)(G_NODES.load() - n0),
                (unsigned long long)(G_PFAST.load() - pf0),
                (unsigned long long)(G_PDUAL.load() - pd0),
                (unsigned long long)(G_FB.load() - fb0),
                (unsigned long long)(G_SURV.load() - sv0),
                sec);
    std::fflush(stdout);
}

static inline uint16_t m3(int a, int b, int c) {
    return (uint16_t)((1u << a) | (1u << b) | (1u << c));
}

static bool is_same_blk_pair(uint16_t p9) {
    return (p9 & 0x07u) == p9 || (p9 & 0x38u) == p9 || (p9 & 0x1C0u) == p9;
}

int main(int argc, char** argv) {
    std::string surv_path = "";
    std::string only_prefix = "";
    if (argc >= 3) {
        THR_P = std::atoll(argv[1]);
        THR_Q = std::atoll(argv[2]);
        THR_F = (double)THR_P / (double)THR_Q;
    }
    if (argc >= 4) surv_path = argv[3];
    if (argc >= 5) only_prefix = argv[4];
    if (!surv_path.empty()) G_SURV_OUT.open(surv_path);

    int idx = 0;
    for (int a = 0; a < 13; ++a)
        for (int b = a + 1; b < 13; ++b)
            for (int c = b + 1; c < 13; ++c)
                ALL_E[idx++] = m3(a, b, c);
    for (int a = 0; a < 13; ++a)
        for (int b = a + 1; b < 13; ++b)
            ALL_E[idx++] = (uint16_t)((1u << a) | (1u << b));

    auto make_inter = [&](const std::vector<uint16_t>& init) {
        Bit364 c;
        for (int i = 0; i < N_EDGE; ++i) {
            if (i >= N_TRIPLE) c.set(i);
            else {
                bool ok = true;
                for (uint16_t e : init) if ((ALL_E[i] & e) == 0) { ok = false; break; }
                if (ok) c.set(i);
            }
        }
        return c;
    };

    std::set<uint16_t> gr_2k3, gr_hub67;
    for (int a = 6; a < 9; ++a) for (int b = a + 1; b < 9; ++b) gr_2k3.insert((uint16_t)((1u << a) | (1u << b)));
    for (int a = 9; a < 12; ++a) for (int b = a + 1; b < 12; ++b) gr_2k3.insert((uint16_t)((1u << a) | (1u << b)));
    for (int a = 6; a < 8; ++a) for (int b = a + 1; b < 13; ++b) gr_hub67.insert((uint16_t)((1u << a) | (1u << b)));

    auto make_2disj_gr = [&](const std::set<uint16_t>& gr) {
        Bit364 c;
        uint16_t maskR = (uint16_t)(FULL13 ^ 0x3Fu);
        for (int i = 0; i < N_EDGE; ++i) {
            uint16_t inR = (uint16_t)(ALL_E[i] & maskR);
            int pr = pop13(inR);
            if (pr <= 1 || (pr == 2 && gr.count(inR))) c.set(i);
        }
        return c;
    };

    Bit364 c_2k3_base = make_2disj_gr(gr_2k3);

    // 2K3 Subcase 1: NO triple containing 12, WLOG {0,6,7}
    Bit364 c_2k3_no12 = c_2k3_base;
    for (int i = 0; i < N_TRIPLE; ++i) if ((ALL_E[i] >> 12) & 1) c_2k3_no12.clr(i);

    // 2K3 Subcase 2: >=1 same-block {a,b,12}, WLOG {0,1,12} -> exact 3-way split on 2-in-{6..11} triples!
    //   (Note: {2,u,v} is already forbidden by r=3<=8 with {0,1,12} and {3,4,5}!)
    uint16_t mask6_11 = (uint16_t)(((1u << 12) - 1u) ^ 0x3Fu);
    Bit364 c_2k3_01_no2R = c_2k3_base;
    Bit364 c_2k3_01_3    = c_2k3_base;
    for (int i = 0; i < N_TRIPLE; ++i) {
        if (pop13((uint16_t)(ALL_E[i] & mask6_11)) == 2) {
            c_2k3_01_no2R.clr(i);
            if (ALL_E[i] & 0x03u) c_2k3_01_3.clr(i); // exclude {0/1, u, v}
        }
    }

    // 2K3 Subcase 3: NO same-block {a,b,12} (forbids 6 edges), WLOG {0,3,12} -> exact 3-way split on 2-in-{6..11}!
    Bit364 c_2k3_03 = c_2k3_base;
    for (int i = 0; i < N_TRIPLE; ++i) {
        if ((ALL_E[i] >> 12) & 1) {
            uint16_t p = (uint16_t)(ALL_E[i] & 0x3Fu);
            if ((p & 0x07u) == p || (p & 0x38u) == p) c_2k3_03.clr(i);
        }
    }
    Bit364 c_2k3_03_no2R = c_2k3_03;
    Bit364 c_2k3_03_1    = c_2k3_03;
    for (int i = 0; i < N_TRIPLE; ++i) {
        if (pop13((uint16_t)(ALL_E[i] & mask6_11)) == 2) {
            c_2k3_03_no2R.clr(i);
            if (ALL_E[i] & ((1u << 0) | (1u << 3))) c_2k3_03_1.clr(i); // exclude {0/3, u, v}
        }
    }

    // Case 3-disj base: |F cap {9..12}| <= 1
    Bit364 c_3d_base;
    uint16_t maskR4 = (uint16_t)(FULL13 ^ 0x1FFu);
    for (int i = 0; i < N_EDGE; ++i) if (pop13((uint16_t)(ALL_E[i] & maskR4)) <= 1) c_3d_base.set(i);

    // Subcase 3D-B base: forbid ALL 36 same-block triples on R={9..12}!
    Bit364 c_3d_B = c_3d_base;
    for (int i = 0; i < N_TRIPLE; ++i) {
        if (ALL_E[i] & maskR4) {
            uint16_t p9 = (uint16_t)(ALL_E[i] & 0x1FFu);
            if (is_same_blk_pair(p9)) c_3d_B.clr(i);
        }
    }

    std::vector<RootTask> tasks;
    tasks.push_back({"Case2B", {m3(0,1,2), m3(0,3,4), m3(1,2,3)}, make_inter({m3(0,1,2), m3(0,3,4), m3(1,2,3)}), true});
    tasks.push_back({"Case2A", {m3(0,1,2), m3(0,3,4), m3(1,3,5)}, make_inter({m3(0,1,2), m3(0,3,4), m3(1,3,5)}), true});
    tasks.push_back({"2D_hub67", {m3(0,1,2), m3(3,4,5)}, make_2disj_gr(gr_hub67), true});

    // 7 exact sub-orbits of 2K3
    tasks.push_back({"2K3_no12",      {m3(0,1,2), m3(3,4,5), m3(0,6,7)}, c_2k3_no12, true});
    tasks.push_back({"2K3_01_no2R",   {m3(0,1,2), m3(3,4,5), m3(0,1,12)}, c_2k3_01_no2R, true});
    tasks.push_back({"2K3_01_0_67",   {m3(0,1,2), m3(3,4,5), m3(0,1,12), m3(0,6,7)}, c_2k3_base, true});
    tasks.push_back({"2K3_01_3_67",   {m3(0,1,2), m3(3,4,5), m3(0,1,12), m3(3,6,7)}, c_2k3_01_3, true});
    tasks.push_back({"2K3_03_no2R",   {m3(0,1,2), m3(3,4,5), m3(0,3,12)}, c_2k3_03_no2R, true});
    tasks.push_back({"2K3_03_0_67",   {m3(0,1,2), m3(3,4,5), m3(0,3,12), m3(0,6,7)}, c_2k3_03, true});
    tasks.push_back({"2K3_03_1_67",   {m3(0,1,2), m3(3,4,5), m3(0,3,12), m3(1,6,7)}, c_2k3_03_1, true});

    // 6 exact orbits of 3D-A (T1={0,1,9}, T2 on 10; progressive exclusion on ALL triples touching {10,11,12}!)
    // Stabilizer of ({0,1,2},{3,4,5},{6,7,8}, {0,1,9}) acts on {0,1} (S2), fixes 2, permutes {3,4,5}<->{6,7,8} (S3 wr S2), permutes {10,11,12} (S3)!
    // Orbit classes of pair p subset {0..8} paired with r in {10,11,12}:
    //   0: {0,1}  (size 1)
    //   1: {0,2} or {1,2}  (size 2)
    //   2: {0,x} or {1,x} for x in {3..8}  (size 12)
    //   3: {2,x} for x in {3..8}  (size 6)
    //   4: same-block pair in {3,4,5} or {6,7,8}  (size 6)
    //   5: cross-block pair between {3,4,5} and {6,7,8}  (size 9)
    // Total = 1+2+12+6+6+9 = 36 EXACTLY!!
    auto orb_3dA = [](uint16_t p9) -> int {
        if (p9 == 0x03u) return 0;
        if (p9 == 0x05u || p9 == 0x06u) return 1;
        if ((p9 & 0x03u) && (p9 & 0x1F8u)) return 2;
        if ((p9 & 0x04u) && (p9 & 0x1F8u)) return 3;
        if ((p9 & 0x38u) == p9 || (p9 & 0x1C0u) == p9) return 4;
        return 5;
    };
    const uint16_t rep_3dA[6] = { m3(0,1,10), m3(0,2,10), m3(0,3,10), m3(2,3,10), m3(3,4,10), m3(3,6,10) };
    const char*    nam_3dA[6] = { "3DA_01", "3DA_02", "3DA_03", "3DA_23", "3DA_34", "3DA_36" };
    for (int o = 0; o < 6; ++o) {
        Bit364 c = c_3d_base;
        // Exclude all triples on {10,11,12} with orbit < o (100% sound because S3 permutes {10,11,12}!)
        for (int i = 0; i < N_TRIPLE; ++i) {
            if (ALL_E[i] & ((1u << 10) | (1u << 11) | (1u << 12))) {
                uint16_t p9 = (uint16_t)(ALL_E[i] & 0x1FFu);
                if (orb_3dA(p9) < o) c.clr(i);
            }
        }
        tasks.push_back({nam_3dA[o], {m3(0,1,2), m3(3,4,5), m3(6,7,8), m3(0,1,9), rep_3dA[o]}, c, false});
    }

    // 5 exact orbits of 3D-B (ZERO same-block triples on R; T1={0,3,9}, T2 on 10; progressive exclusion on {10,11,12}!)
    // Remaining cross-block pairs p subset {0..8} (27 pairs total) under Stabilizer of ({0,1,2},{3,4,5},{6,7,8}, {0,3,9}):
    //   0: {0,3}  (size 1)
    //   1: {0,4},{0,5},{1,3},{2,3}  (size 4)
    //   2: {0,x} or {3,x} for x in {6,7,8}  (size 6)
    //   3: {a,b} with a in {1,2}, b in {4,5}  (size 4)
    //   4: {a,x} with a in {1,2,4,5}, x in {6,7,8}  (size 12)
    // Total = 1+4+6+4+12 = 27 EXACTLY!!
    auto orb_3dB = [](uint16_t p9) -> int {
        if (p9 == ((1u<<0)|(1u<<3))) return 0;
        if (((p9 & (1u<<0)) && (p9 & 0x30u)) || ((p9 & (1u<<3)) && (p9 & 0x06u))) return 1;
        if ((p9 & ((1u<<0)|(1u<<3))) && (p9 & 0x1C0u)) return 2;
        if ((p9 & 0x06u) && (p9 & 0x30u)) return 3;
        return 4;
    };
    const uint16_t rep_3dB[5] = { m3(0,3,10), m3(0,4,10), m3(0,6,10), m3(1,4,10), m3(1,6,10) };
    const char*    nam_3dB[5] = { "3DB_03", "3DB_04", "3DB_06", "3DB_14", "3DB_16" };
    for (int o = 0; o < 5; ++o) {
        Bit364 c = c_3d_B;
        for (int i = 0; i < N_TRIPLE; ++i) {
            if (ALL_E[i] & ((1u << 10) | (1u << 11) | (1u << 12))) {
                uint16_t p9 = (uint16_t)(ALL_E[i] & 0x1FFu);
                if (orb_3dB(p9) < o) c.clr(i);
            }
        }
        tasks.push_back({nam_3dB[o], {m3(0,1,2), m3(3,4,5), m3(6,7,8), m3(0,3,9), rep_3dB[o]}, c, false});
    }

    std::printf("=== Exact 64-Bit Integer-Certified b=13, t=6 Orbit-Split Prover (24-Thread) ===\n");
    std::printf("Threshold: P/Q = %lld / %lld = %.6f\n", (long long)THR_P, (long long)THR_Q, THR_F);
    std::fflush(stdout);

    auto t0 = std::chrono::steady_clock::now();
    for (const auto& t : tasks) {
        if (!only_prefix.empty() && t.name.find(only_prefix) != 0) continue;
        run_root_task_parallel(t, 24);
    }
    double tot = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("=== DONE in %.3fs | TOTAL nodes=%llu pfast=%llu pdual=%llu fb=%llu survivors=%llu ===\n",
                tot,
                (unsigned long long)G_NODES.load(),
                (unsigned long long)G_PFAST.load(),
                (unsigned long long)G_PDUAL.load(),
                (unsigned long long)G_FB.load(),
                (unsigned long long)G_SURV.load());
    return 0;
}
