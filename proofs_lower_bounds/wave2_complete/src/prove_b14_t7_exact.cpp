// ============================================================================
// Exact 64-Bit Integer-Certified b=14, t=7, max|E|<=3 Prover
// Targets: C(22,18,7)=15 -> cascades to C(23,19,8)=19 (P/Q = 1221/1000 or 1215/1000)
// ============================================================================
// Pure 64-bit integer Weak LP Duality certification (P * comp_W > Q * S).
// Exhaustive S_14 decomposition:
//   - No triples: LP <= 14/12 = 7/6 (1.1667)
//   - Star of triples: LP <= 13/11 (1.1818)
//   - Case 3 (all triples 2-intersecting, non-star => supp <= 4): LP <= 38/32 = 1.1875
//   - Case 2B (pairwise intersecting, E1={0,1,2}, E2={0,3,4}, E3={1,2,3})
//   - Case 2A (pairwise intersecting, E1={0,1,2}, E2={0,3,4}, E3={1,3,5})
//   - Case 1 (disjoint E1={0,1,2}, E2={3,4,5}, R={6..13}, nu(G_R^proj) <= 2):
//       Exhaustive Tutte-Berge on |R|=8:
//       T1: K5 + 3K1, T2: K3 + K3 + 2K1, T3: hub6 + K3 + 4K1, T4: hub67 + 6K1.
// Constraints enforced: r=3<=8, r=4<=10, r=5<=11, r=6<=12, r=7<=13.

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

static inline int pop14(uint16_t x) { return __builtin_popcount((unsigned)x); }

static int64_t THR_P = 1221;
static int64_t THR_Q = 1000;
static double  THR_F = 1.221;

static constexpr int N_TRIPLE = 364; // C(14,3)
static constexpr int N_PAIR   = 91;  // C(14,2)
static constexpr int N_EDGE   = 455; // 364 + 91
static constexpr uint16_t FULL14 = 0x3FFFu;
static constexpr int64_t  W_SCALE = 1000000LL;
static constexpr int U_LIM[8] = {0, 3, 6, 8, 10, 11, 12, 13};

uint16_t ALL_E[N_EDGE];

struct Bit455 {
    uint64_t w[8];
    Bit455() { for (int i = 0; i < 8; ++i) w[i] = 0; }
    inline void set(int i) { w[i >> 6] |= (1ULL << (i & 63)); }
    inline void clr(int i) { w[i >> 6] &= ~(1ULL << (i & 63)); }
    inline bool test(int i) const { return (w[i >> 6] >> (i & 63)) & 1ULL; }
    inline bool empty() const {
        return (w[0] | w[1] | w[2] | w[3] | w[4] | w[5] | w[6] | w[7]) == 0;
    }
    inline int first() const {
        for (int k = 0; k < 8; ++k) if (w[k]) return (k << 6) + __builtin_ctzll(w[k]);
        return -1;
    }
    inline int popcnt() const {
        int s = 0;
        for (int k = 0; k < 8; ++k) s += __builtin_popcountll(w[k]);
        return s;
    }
    inline void and_with(const Bit455& o) {
        for (int k = 0; k < 8; ++k) w[k] &= o.w[k];
    }
};

Bit455 INTER1_OK[N_TRIPLE]; // for pairwise intersecting triples (Case 2A/2B)

struct UState {
    std::vector<uint16_t> u[7]; // u[1]..u[6]
};

static inline bool can_add(uint16_t e, const UState& st) {
    // Check r=3..7 against u[2]..u[6]
    for (uint16_t x : st.u[2]) if (pop14((uint16_t)(e | x)) > 8) return false;
    for (uint16_t x : st.u[3]) if (pop14((uint16_t)(e | x)) > 10) return false;
    for (uint16_t x : st.u[4]) if (pop14((uint16_t)(e | x)) > 11) return false;
    for (uint16_t x : st.u[5]) if (pop14((uint16_t)(e | x)) > 12) return false;
    for (uint16_t x : st.u[6]) if ((uint16_t)(e | x) == FULL14) return false;
    return true;
}

static UState extend_ustate(const UState& st, uint16_t e) {
    UState ns;
    uint64_t seen_prev[256];
    std::memset(seen_prev, 0, sizeof(seen_prev));

    // r = 1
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

    // r = 2..6
    for (int r = 2; r <= 6; ++r) {
        uint64_t seen_cur[256];
        std::memcpy(seen_cur, seen_prev, sizeof(seen_prev)); // skip any mask already in u[<=r-1]
        ns.u[r].reserve(st.u[r].size() + st.u[r - 1].size());
        for (uint16_t x : st.u[r]) {
            uint64_t bit = 1ULL << (x & 63);
            if (!(seen_cur[x >> 6] & bit)) {
                seen_cur[x >> 6] |= bit;
                ns.u[r].push_back(x);
            }
        }
        // Only add unions with e using st.u[r-1] (since e | e == e is already in u[<=r-1])
        int min_pop_needed = 0;
        if (r == 6) min_pop_needed = 11; // need pop(x|e_new) == 14 => pop(x) >= 11
        else if (r == 5) min_pop_needed = 8;  // 14 - 6 = 8 (or 13 - 3 = 10)
        else if (r == 4) min_pop_needed = 5;  // 14 - 9 = 5 (or 12 - 3 = 9)
        for (uint16_t x : st.u[r - 1]) {
            uint16_t m = (uint16_t)(x | e);
            if (min_pop_needed && pop14(m) < min_pop_needed) continue;
            uint64_t bit = 1ULL << (m & 63);
            if (!(seen_cur[m >> 6] & bit)) {
                seen_cur[m >> 6] |= bit;
                ns.u[r].push_back(m);
            }
        }
        // Update seen_prev with newly added masks of level r
        for (uint16_t x : ns.u[r]) seen_prev[x >> 6] |= (1ULL << (x & 63));
    }
    return ns;
}

static inline int64_t comp_W_int(uint16_t e, const int64_t W[14]) {
    int64_t c = 0;
    uint16_t comp = (uint16_t)(FULL14 ^ e);
    while (comp) { c += W[__builtin_ctz(comp)]; comp &= (uint16_t)(comp - 1); }
    return c;
}

static bool extract_clause_int(const int64_t W[14], const std::vector<uint16_t>& chosen,
                               const Bit455& cand, std::vector<int>& out_clause) {
    int64_t S = 0;
    for (int i = 0; i < 14; ++i) {
        if (W[i] < 0) return false;
        S += W[i];
    }
    if (S <= 0) return false;
    const int64_t rhs = THR_Q * S;
    for (int i = 0; i < 14; ++i) if (THR_P * (S - W[i]) <= rhs) return false;
    for (uint16_t e : chosen)    if (THR_P * comp_W_int(e, W) <= rhs) return false;
    out_clause.clear();
    for (int k = 0; k < 8; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            int idx = (k << 6) | __builtin_ctzll(bits);
            if (THR_P * comp_W_int(ALL_E[idx], W) <= rhs) out_clause.push_back(idx);
            bits &= bits - 1;
        }
    }
    return true;
}

static bool extract_clause_from_double(const double w[14], const std::vector<uint16_t>& chosen,
                                       const Bit455& cand, std::vector<int>& out_clause) {
    double max_w = 0.0;
    for (int i = 0; i < 14; ++i) {
        if (!(w[i] >= 0.0)) return false;
        if (w[i] > max_w) max_w = w[i];
    }
    if (max_w <= 1e-15) return false;
    int64_t W[14];
    double scale = (double)W_SCALE / max_w;
    for (int i = 0; i < 14; ++i) {
        int64_t wi = (int64_t)(w[i] * scale + 0.5);
        W[i] = (wi < 0) ? 0 : wi;
    }
    return extract_clause_int(W, chosen, cand, out_clause);
}

static void mwu_shrink_clause(const std::vector<uint16_t>& chosen, const Bit455& cand,
                              double w[14], int iters,
                              bool& has_clause, std::vector<int>& best_clause, std::vector<int>& tmp_clause) {
    const double max_m_target = 1.0 - 1.0 / THR_F;
    uint16_t c_edges[N_EDGE];
    int nc = 0;
    for (int k = 0; k < 8; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            c_edges[nc++] = ALL_E[(k << 6) | __builtin_ctzll(bits)];
            bits &= bits - 1;
        }
    }
    for (int it = 0; it < iters; ++it) {
        double sw = 0.0;
        for (int i = 0; i < 14; ++i) sw += w[i];
        double inv_sw = 1.0 / sw;
        for (int i = 0; i < 14; ++i) w[i] *= inv_sw;

        double max_ch = 0.0;
        uint16_t worst_ch = 0;
        for (int i = 0; i < 14; ++i) {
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
            double viol_grad[14] = {0.0};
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
                for (int i = 0; i < 14; ++i) if (viol_grad[i] > max_g) max_g = viol_grad[i];
                for (int i = 0; i < 14; ++i) if (viol_grad[i] > 0.0)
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

static inline bool fast_prune_exact(const std::vector<uint16_t>& chosen, const Bit455& cand) {
    uint16_t supp3 = 0, inter3 = FULL14;
    for (uint16_t e : chosen) if (pop14(e) == 3) { supp3 |= e; inter3 &= e; }
    for (int k = 0; k < 6; ++k) {
        uint64_t bits = cand.w[k];
        if (k == 5) bits &= ((1ULL << 44) - 1ULL); // 5*64 + 44 = 364
        while (bits) {
            uint16_t e = ALL_E[(k << 6) | __builtin_ctzll(bits)];
            supp3 |= e; inter3 &= e;
            bits &= bits - 1;
        }
    }
    // Star-Killing: 13/11 < P/Q
    if (inter3 != 0 && 13LL * THR_Q < 11LL * THR_P) return true;
    int64_t s = pop14(supp3);
    // 3-Set Support: (42-s)/(36-s) < P/Q
    if ((42LL - s) * THR_Q < (36LL - s) * THR_P) return true;
    return false;
}

static bool find_best_clause(const std::vector<uint16_t>& chosen, const Bit455& cand, int depth,
                             bool& has_clause, std::vector<int>& best_clause) {
    has_clause = false;
    best_clause.clear();
    std::vector<int> tmp_clause;

    uint16_t supp3_ch = 0, inter3_ch = FULL14;
    for (uint16_t e : chosen) if (pop14(e) == 3) { supp3_ch |= e; inter3_ch &= e; }

    auto try_W = [&](const int64_t W[14]) -> bool {
        if (extract_clause_int(W, chosen, cand, tmp_clause)) {
            if (!has_clause || tmp_clause.size() < best_clause.size()) {
                best_clause = tmp_clause;
                has_clause = true;
            }
            return best_clause.empty();
        }
        return false;
    };

    // 1. Star dual weights
    if (inter3_ch != 0) {
        uint16_t m = inter3_ch;
        while (m) {
            int r = __builtin_ctz(m);
            int64_t W[14]; for (int i = 0; i < 14; ++i) W[i] = (i == r) ? 0 : 1;
            if (try_W(W)) return true;
            m &= (uint16_t)(m - 1);
        }
    }
    // 2. Support weight (2 on supp3_ch, 3 outside)
    if (pop14(supp3_ch) <= 9) {
        int64_t W[14];
        for (int i = 0; i < 14; ++i) W[i] = ((supp3_ch >> i) & 1) ? 2 : 3;
        if (try_W(W)) return true;
    }
    // 3. MWU search (2 restarts)
    {
        double w1[14];
        for (int i = 0; i < 14; ++i) w1[i] = ((supp3_ch >> i) & 1) ? 1.0 : 1.5;
        mwu_shrink_clause(chosen, cand, w1, (depth <= 2 ? 150 : 65), has_clause, best_clause, tmp_clause);
        if (has_clause && best_clause.empty()) return true;

        if (!has_clause || best_clause.size() > 3) {
            int cd3[14] = {0};
            for (int k = 0; k < 6; ++k) {
                uint64_t bits = cand.w[k];
                if (k == 5) bits &= ((1ULL << 44) - 1ULL);
                while (bits) {
                    uint16_t m = ALL_E[(k << 6) | __builtin_ctzll(bits)];
                    while (m) { ++cd3[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                    bits &= bits - 1;
                }
            }
            double w2[14];
            for (int i = 0; i < 14; ++i) w2[i] = 1.0 / (1.0 + 0.15 * cd3[i]);
            mwu_shrink_clause(chosen, cand, w2, (depth <= 2 ? 150 : 65), has_clause, best_clause, tmp_clause);
            if (has_clause && best_clause.empty()) return true;
        }
        if (!has_clause || best_clause.size() > 6) {
            double w3[14];
            for (int i = 0; i < 14; ++i) w3[i] = 1.0;
            mwu_shrink_clause(chosen, cand, w3, (depth <= 2 ? 150 : 65), has_clause, best_clause, tmp_clause);
            if (has_clause && best_clause.empty()) return true;
        }
    }
    return false;
}

std::atomic<uint64_t> G_NODES(0), G_PFAST(0), G_PDUAL(0), G_FB(0), G_SURV(0);
std::mutex G_MTX;
std::ofstream G_SURV_OUT;

struct BranchCtx {
    int mode; // 0 = general (Case 1), 1 = pairwise intersecting triples (Case 2A/2B)
};

static void dfs(const std::vector<uint16_t>& chosen,
                const std::vector<uint16_t>& chosen_max,
                const UState& st,
                Bit455 cand,
                const BranchCtx& ctx,
                int depth) {
    G_NODES.fetch_add(1, std::memory_order_relaxed);

    if (fast_prune_exact(chosen, cand)) {
        G_PFAST.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    bool has_clause = false;
    std::vector<int> clause;
    if (find_best_clause(chosen, cand, depth, has_clause, clause)) {
        G_PDUAL.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    if (cand.empty()) {
        // Survivor! chosen alone exceeds THR_P / THR_Q
        G_SURV.fetch_add(1, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lk(G_MTX);
        if (G_SURV_OUT.is_open()) {
            for (size_t i = 0; i < chosen.size(); ++i) {
                if (i) G_SURV_OUT << ' ';
                G_SURV_OUT << chosen[i];
            }
            G_SURV_OUT << '\n';
            G_SURV_OUT.flush();
        }
        return;
    }

    if (!has_clause) {
        // Fallback: branch on highest-impact candidate edge (prefer triples first)
        G_FB.fetch_add(1, std::memory_order_relaxed);
        int pick = cand.first();
        cand.clr(pick);
        // Branch 1: include pick
        uint16_t e = ALL_E[pick];
        if (can_add(e, st)) {
            std::vector<uint16_t> ch2 = chosen;
            std::vector<uint16_t> cm2 = chosen_max;
            ch2.push_back(e);
            cm2.push_back(e);
            UState st2 = extend_ustate(st, e);
            Bit455 c2 = cand;
            if (ctx.mode == 1 && pick < N_TRIPLE) c2.and_with(INTER1_OK[pick]);
            // Filter c2 and auto-absorb sub-edges
            for (int k = 0; k < 8; ++k) {
                uint64_t bits = c2.w[k];
                while (bits) {
                    int idx = (k << 6) | __builtin_ctzll(bits);
                    uint16_t f = ALL_E[idx];
                    if ((f & e) == f) {
                        ch2.push_back(f);
                        c2.clr(idx);
                    } else if (!can_add(f, st2)) {
                        c2.clr(idx);
                    }
                    bits &= bits - 1;
                }
            }
            dfs(ch2, cm2, st2, c2, ctx, depth + 1);
        }
        // Branch 2: exclude pick
        dfs(chosen, chosen_max, st, cand, ctx, depth + 1);
        return;
    }

    // Order clause: triples first, then pairs, preferring edges with higher degree in clause
    int deg[14] = {0};
    for (int idx : clause) {
        uint16_t m = ALL_E[idx];
        while (m) { ++deg[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
    }
    std::sort(clause.begin(), clause.end(), [&](int a, int b) {
        int pa = pop14(ALL_E[a]), pb = pop14(ALL_E[b]);
        if (pa != pb) return pa > pb;
        int sa = 0, sb = 0;
        uint16_t ma = ALL_E[a], mb = ALL_E[b];
        while (ma) { sa += deg[__builtin_ctz(ma)]; ma &= (uint16_t)(ma - 1); }
        while (mb) { sb += deg[__builtin_ctz(mb)]; mb &= (uint16_t)(mb - 1); }
        return sa > sb;
    });

    Bit455 cur_cand = cand;
    for (int pick : clause) {
        cur_cand.clr(pick);
        uint16_t e = ALL_E[pick];
        if (!can_add(e, st)) continue;
        std::vector<uint16_t> ch2 = chosen;
        std::vector<uint16_t> cm2 = chosen_max;
        ch2.push_back(e);
        cm2.push_back(e);
        UState st2 = extend_ustate(st, e);
        Bit455 c2 = cur_cand;
        if (ctx.mode == 1 && pick < N_TRIPLE) c2.and_with(INTER1_OK[pick]);
        for (int k = 0; k < 8; ++k) {
            uint64_t bits = c2.w[k];
            while (bits) {
                int idx = (k << 6) | __builtin_ctzll(bits);
                uint16_t f = ALL_E[idx];
                if ((f & e) == f) {
                    ch2.push_back(f);
                    c2.clr(idx);
                } else if (!can_add(f, st2)) {
                    c2.clr(idx);
                }
                bits &= bits - 1;
            }
        }
        dfs(ch2, cm2, st2, c2, ctx, depth + 1);
    }
}

struct RootTask {
    std::string name;
    std::vector<uint16_t> init_edges;
    Bit455 init_cand;
    int mode;
};

static void run_root_task(const RootTask& task) {
    auto t0 = std::chrono::steady_clock::now();
    uint64_t n0 = G_NODES.load(), pf0 = G_PFAST.load(), pd0 = G_PDUAL.load(), fb0 = G_FB.load(), sv0 = G_SURV.load();

    UState st;
    std::vector<uint16_t> chosen;
    std::vector<uint16_t> chosen_max;
    Bit455 cand = task.init_cand;

    for (uint16_t e : task.init_edges) {
        if (!can_add(e, st)) {
            std::printf("  [TASK %-18s] INFEASIBLE AT INIT\n", task.name.c_str());
            return;
        }
        chosen.push_back(e);
        chosen_max.push_back(e);
        st = extend_ustate(st, e);
    }
    // Remove chosen edges & absorb sub-edges & filter by can_add and mode
    for (int k = 0; k < 8; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            int idx = (k << 6) | __builtin_ctzll(bits);
            uint16_t f = ALL_E[idx];
            bool dup = false, sub = false;
            for (uint16_t e : chosen_max) {
                if (f == e) { dup = true; break; }
                if ((f & e) == f) { sub = true; }
            }
            if (dup) {
                cand.clr(idx);
            } else if (sub) {
                chosen.push_back(f);
                cand.clr(idx);
            } else if (!can_add(f, st)) {
                cand.clr(idx);
            } else if (task.mode == 1 && idx < N_TRIPLE) {
                for (uint16_t e : chosen_max) {
                    if (pop14(e) == 3 && (f & e) == 0) { cand.clr(idx); break; }
                }
            }
            bits &= bits - 1;
        }
    }

    int init_c = cand.popcnt();
    BranchCtx ctx{task.mode};
    dfs(chosen, chosen_max, st, cand, ctx, 0);

    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("  [TASK %-18s] init_cand=%3d | nodes=%9llu pfast=%7llu pdual=%9llu fb=%6llu surv=%3llu | %.3fs\n",
                task.name.c_str(), init_c,
                (unsigned long long)(G_NODES.load() - n0),
                (unsigned long long)(G_PFAST.load() - pf0),
                (unsigned long long)(G_PDUAL.load() - pd0),
                (unsigned long long)(G_FB.load() - fb0),
                (unsigned long long)(G_SURV.load() - sv0),
                sec);
    std::fflush(stdout);
}

static Bit455 build_case1_cand(const std::set<uint16_t>& gr_pairs) {
    Bit455 c;
    uint16_t maskR = (uint16_t)(FULL14 ^ 0x3Fu); // bits 6..13
    for (int i = 0; i < N_EDGE; ++i) {
        uint16_t e = ALL_E[i];
        uint16_t inR = (uint16_t)(e & maskR);
        int pr = pop14(inR);
        if (pr <= 1) {
            c.set(i);
        } else if (pr == 2) {
            if (gr_pairs.count(inR)) c.set(i);
        }
        // pr == 3 forbidden by r=3 <= 8 with E1={0,1,2}, E2={3,4,5}
    }
    return c;
}

static std::set<uint16_t> make_gr(int hub_cnt, const std::vector<int>& comps) {
    std::set<uint16_t> g;
    for (int i = 0; i < hub_cnt; ++i)
        for (int j = i + 1; j < 8; ++j)
            g.insert((uint16_t)((1u << (6 + i)) | (1u << (6 + j))));
    int idx = 6 + hub_cnt;
    for (int sz : comps) {
        for (int a = idx; a < idx + sz; ++a)
            for (int b = a + 1; b < idx + sz; ++b)
                g.insert((uint16_t)((1u << a) | (1u << b)));
        idx += sz;
    }
    return g;
}

int main(int argc, char** argv) {
    std::string surv_path = "";
    std::string only_task = "";
    if (argc >= 3) {
        THR_P = std::atoll(argv[1]);
        THR_Q = std::atoll(argv[2]);
        THR_F = (double)THR_P / (double)THR_Q;
    }
    if (argc >= 4) surv_path = argv[3];
    if (argc >= 5) only_task = argv[4];

    if (!surv_path.empty()) G_SURV_OUT.open(surv_path);

    int idx = 0;
    for (int a = 0; a < 14; ++a)
        for (int b = a + 1; b < 14; ++b)
            for (int c = b + 1; c < 14; ++c)
                ALL_E[idx++] = (uint16_t)((1u << a) | (1u << b) | (1u << c));
    for (int a = 0; a < 14; ++a)
        for (int b = a + 1; b < 14; ++b)
            ALL_E[idx++] = (uint16_t)((1u << a) | (1u << b));

    for (int i = 0; i < N_TRIPLE; ++i) {
        for (int j = 0; j < N_EDGE; ++j) {
            if (j >= N_TRIPLE || (ALL_E[i] & ALL_E[j]) != 0) INTER1_OK[i].set(j);
        }
    }

    auto mask3 = [](int a, int b, int c) -> uint16_t {
        return (uint16_t)((1u << a) | (1u << b) | (1u << c));
    };

    Bit455 all_c;
    for (int i = 0; i < N_EDGE; ++i) all_c.set(i);

    std::vector<RootTask> tasks;
    tasks.push_back({"Case2B", {mask3(0,1,2), mask3(0,3,4), mask3(1,2,3)}, all_c, 1});
    tasks.push_back({"Case2A", {mask3(0,1,2), mask3(0,3,4), mask3(1,3,5)}, all_c, 1});
    tasks.push_back({"Case1_T4_hub67", {mask3(0,1,2), mask3(3,4,5)}, build_case1_cand(make_gr(2, {1,1,1,1,1,1})), 0});
    tasks.push_back({"Case1_T1_K5",    {mask3(0,1,2), mask3(3,4,5)}, build_case1_cand(make_gr(0, {5,1,1,1})), 0});
    tasks.push_back({"Case1_T3_hubK3", {mask3(0,1,2), mask3(3,4,5)}, build_case1_cand(make_gr(1, {3,1,1,1,1})), 0});
    tasks.push_back({"Case1_T2_2K3",   {mask3(0,1,2), mask3(3,4,5)}, build_case1_cand(make_gr(0, {3,3,1,1})), 0});

    std::printf("=== Exact 64-Bit Integer-Certified b=14, t=7, max|E|<=3 Prover ===\n");
    std::printf("Threshold: P/Q = %lld / %lld = %.6f\n", (long long)THR_P, (long long)THR_Q, THR_F);
    std::fflush(stdout);

    auto t0 = std::chrono::steady_clock::now();
    for (const auto& t : tasks) {
        if (!only_task.empty() && t.name != only_task) continue;
        run_root_task(t);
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
