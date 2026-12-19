// ============================================================================
// Exact, Self-Contained 64-Bit Integer-Certified Lower-Bound Prover
// Problem: Covering Designs C(v, k, 4) with b = 11 blocks and d_min >= 7
// ============================================================================
//
// Mathematical Foundation:
//   By complementation and the Non-Star Lifting Lemma (Lemma 3 in PROOF_THEOREM_B11_T4.md),
//   a covering design C(v, k, 4) <= 11 with C(v-1,k-1,3)>=7, C(v-2,k-2,2)>=4, C(v-3,k-3,1)>=2
//   exists if and only if there exists a complement hypergraph H <= {[11] choose 2,3,4}
//   satisfying:
//     (r=1) |E| <= 4                     for all E in H
//     (r=2) |A U B| <= 7                 for all A, B in H  (forces |A & B| >= 1 for 4-sets)
//     (r=3) |A U B U C| <= 9             for all A, B, C in H
//     (r=4) (A U B U C U D) != [11]      for all A, B, C, D in H
//   together with non-negative integer multiplicities m_E >= 0 (E in H U singletons U {empty})
//   satisfying sum_{E not ni i} m_E <= k (for all i in [11]) and sum_E m_E >= v.
//
// Soundness (100% Exact 64-Bit Integer Weak LP Duality - ZERO floating-point trust!):
//   Given a rational threshold P / Q (e.g. 1481 / 1000 or 1478 / 1000), floating-point MWU
//   is used ONLY as an untrusted heuristic oracle to suggest candidate weights w[0..10].
//   Before ANY pruning or clause extraction occurs, extract_clause_exact() quantizes w[i]
//   into exact non-negative integers W[i] in [0, 10^6] with total S = sum W[i] <= 1.1e7,
//   and certifies using PURE 64-bit integer arithmetic (no overflow: P*S < 10^13 << 2^63):
//     For all e in (chosen U singletons U {empty}):   P * comp_W(e) > Q * S
//   where comp_W(e) = sum_{i not in e} W[i].
//   Then V(W) = { idx in cand : P * comp_W(ALL_E[idx]) <= Q * S } is a 100% certified
//   hitting-set clause: any family H with chosen <= H <= chosen U cand avoiding V(W)
//   satisfies P * comp_W(e) > Q * S for all e in H U singletons U {empty}, hence:
//     k * S >= sum_e m_e * comp_W(e) > (Q / P) * S * sum_e m_e  ==>  v / k < P / Q!
//   Thus branching disjointly over V(W) (and pruning when V(W) is empty) is 100% exact.
//
// Exact S_11 Progressive Symmetry Decomposition (8 exhaustive cases):
//   Since Star-Killing gives LP <= 10/7 = 1.428571... < P/Q (for P/Q > 10/7),
//   every surviving H has empty 4-set intersection and |H_4| >= 3.
//   Splitting by m_min = min_{A != B in H_4} |A & B| in {1, 2, 3}:
//     Case 3   (m_min=3): {0,1,2,3}, {0,1,2,4}, {0,1,3,4}
//     Case 2A  (m_min=2): {0,1,2,3}, {0,1,4,5}, {2,3,4,5}
//     Case 2Bi (m_min=2): {0,1,2,3}, {0,1,4,5}, {1,2,4,6}
//     Case 2Bii(m_min=2): {0,1,2,3}, {0,1,4,5}, {1,2,3,4}
//     Case 1A  (m_min=1): {0,1,2,3}, {0,4,5,6}, {1,4,7,8}  (unique triple: A&B&C=0, |A|B|C|=9)
//     Case 1B  (m_min=1): {0,1,2,3}, {0,4,5,6}, {1,2,4,7}  (forbids Case 1A; unique: A&B&C=0, |A|B|C|=8)
//     Case 1C  (m_min=1): {0,1,2,3}, {0,4,5,6}, {1,2,4,5}  (forbids Case 1A & 1B)
//     Case 1D  (m_min=1): {0,1,2,3}, {0,4,5,6}, {1,2,3,4}  (forbids Case 1A & 1B)
//
// Build:
//   g++ -O3 -std=c++14 -pthread prove_b11_t4.cpp -o prove_b11_t4
// Usage:
//   prove_b11_t4 <P> <Q> [threads=28] [out_file=survivors.txt] [--only-23]
//   Example: prove_b11_t4 1481 1000 28 survivors_1481_1000.txt
//            prove_b11_t4 1478 1000 28 survivors_1478_1000.txt

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

static inline int pop11(uint16_t x) { return __builtin_popcount((unsigned)x); }

// Exact rational threshold P / Q (default 1481 / 1000 = 1.481)
static int64_t THR_P = 1481;
static int64_t THR_Q = 1000;
static double  THR_F = 1.481; // used ONLY inside untrusted MWU oracle

static constexpr int N4     = 330;
static constexpr int N_EDGE = 550; // 0..329 size-4, 330..494 size-3, 495..549 size-2
static constexpr uint16_t FULL11 = 0x7FFu;
static constexpr int64_t  W_SCALE = 1000000LL; // 10^6 quantization scale

uint16_t ALL_E[N_EDGE];

struct Bit550 {
    uint64_t w[9];
    Bit550() { for (int i = 0; i < 9; ++i) w[i] = 0; }
    inline void set(int i) { w[i >> 6] |= (1ULL << (i & 63)); }
    inline void clr(int i) { w[i >> 6] &= ~(1ULL << (i & 63)); }
    inline bool test(int i) const { return (w[i >> 6] >> (i & 63)) & 1ULL; }
    inline bool empty() const {
        uint64_t x = 0;
        for (int i = 0; i < 9; ++i) x |= w[i];
        return x == 0;
    }
    inline int first() const {
        for (int k = 0; k < 9; ++k) if (w[k]) return (k << 6) + __builtin_ctzll(w[k]);
        return -1;
    }
    inline int popcnt() const {
        int c = 0;
        for (int i = 0; i < 9; ++i) c += __builtin_popcountll(w[i]);
        return c;
    }
    inline void and_with(const Bit550& o) {
        for (int i = 0; i < 9; ++i) w[i] &= o.w[i];
    }
};

Bit550 PAIR_OK[N_EDGE];
Bit550 INTER2_OK[N4];
Bit550 INTER3_OK[N4];

struct USet {
    uint64_t bm[32];
    std::vector<uint16_t> list;
    USet() { for (int i = 0; i < 32; ++i) bm[i] = 0; }
    inline void add(uint16_t m) {
        uint64_t bit = 1ULL << (m & 63);
        if (!(bm[m >> 6] & bit)) {
            bm[m >> 6] |= bit;
            list.push_back(m);
        }
    }
};

static inline bool can_add(uint16_t e, const USet& u2, const USet& u3,
                           const std::vector<uint16_t>& chosen4, int forbid_u4) {
    for (uint16_t x : u2.list) if (pop11((uint16_t)(e | x)) > 9) return false;
    for (uint16_t x : u3.list) if ((uint16_t)(e | x) == FULL11) return false;
    if (forbid_u4 <= 9 && pop11(e) == 4) {
        size_t n4 = chosen4.size();
        for (size_t i = 0; i < n4; ++i) {
            uint16_t a = chosen4[i];
            uint16_t ae = (uint16_t)(a & e);
            uint16_t aue = (uint16_t)(a | e);
            for (size_t j = i + 1; j < n4; ++j) {
                uint16_t b = chosen4[j];
                if ((ae & b) == 0 && pop11((uint16_t)(aue | b)) >= forbid_u4) return false;
            }
        }
    }
    return true;
}

static inline int64_t comp_W_int(uint16_t e, const int64_t W[11]) {
    int64_t c = 0;
    uint16_t comp = (uint16_t)(FULL11 ^ e);
    while (comp) { c += W[__builtin_ctz(comp)]; comp &= (uint16_t)(comp - 1); }
    return c;
}

// 100% EXACT 64-BIT INTEGER WEAK-DUALITY CLAUSE CERTIFICATION (ZERO FLOATING-POINT TRUST!)
static bool extract_clause_int(const int64_t W[11], const std::vector<uint16_t>& chosen,
                               const Bit550& cand, std::vector<int>& out_clause) {
    int64_t S = 0;
    for (int i = 0; i < 11; ++i) {
        if (W[i] < 0) return false;
        S += W[i];
    }
    if (S <= 0) return false;
    const int64_t rhs = THR_Q * S; // Exact integer RHS: need THR_P * comp_W(e) > THR_Q * S

    // Verify all 11 singletons (and implicitly empty set, since W[i] >= 0 => S >= S - W[i])
    for (int i = 0; i < 11; ++i) {
        if (THR_P * (S - W[i]) <= rhs) return false;
    }
    // Verify all chosen edges
    for (uint16_t e : chosen) {
        if (THR_P * comp_W_int(e, W) <= rhs) return false;
    }
    // Certified! Collect every candidate edge that fails strict inequality
    out_clause.clear();
    for (int k = 0; k < 9; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            int idx = (k << 6) | __builtin_ctzll(bits);
            if (THR_P * comp_W_int(ALL_E[idx], W) <= rhs) out_clause.push_back(idx);
            bits &= bits - 1;
        }
    }
    return true;
}

// Quantize any floating-point oracle weights w[0..10] -> exact non-negative integers W[0..10] in [0, W_SCALE]
// and certify using pure 64-bit integer arithmetic!
static bool extract_clause_from_double(const double w[11], const std::vector<uint16_t>& chosen,
                                       const Bit550& cand, std::vector<int>& out_clause) {
    double max_w = 0.0;
    for (int i = 0; i < 11; ++i) {
        if (!(w[i] >= 0.0)) return false;
        if (w[i] > max_w) max_w = w[i];
    }
    if (max_w <= 1e-15) return false;
    int64_t W[11];
    double scale = (double)W_SCALE / max_w;
    for (int i = 0; i < 11; ++i) {
        int64_t wi = (int64_t)(w[i] * scale + 0.5);
        W[i] = (wi < 0) ? 0 : wi;
    }
    return extract_clause_int(W, chosen, cand, out_clause);
}

// Untrusted MWU heuristic oracle to search for tight dual vectors; every accepted vector is integer-certified!
static void mwu_shrink_clause(const std::vector<uint16_t>& chosen, const Bit550& cand,
                              double w[11], int iters,
                              bool& has_clause, std::vector<int>& best_clause, std::vector<int>& tmp_clause) {
    const double max_m_target = 1.0 - 1.0 / THR_F;
    uint16_t c_edges[N_EDGE];
    int nc = 0;
    for (int k = 0; k < 9; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            c_edges[nc++] = ALL_E[(k << 6) | __builtin_ctzll(bits)];
            bits &= bits - 1;
        }
    }

    for (int it = 0; it < iters; ++it) {
        double sw = 0.0;
        for (int i = 0; i < 11; ++i) sw += w[i];
        double inv_sw = 1.0 / sw;
        for (int i = 0; i < 11; ++i) w[i] *= inv_sw;

        double max_ch = 0.0;
        uint16_t worst_ch = 0;
        for (int i = 0; i < 11; ++i) {
            if (w[i] > max_ch) { max_ch = w[i]; worst_ch = (uint16_t)(1u << i); }
        }
        for (uint16_t e : chosen) {
            double wt = 0.0;
            uint16_t m = e;
            while (m) { wt += w[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
            if (wt > max_ch) { max_ch = wt; worst_ch = e; }
        }

        double step = 0.35 / (1.0 + 0.06 * it);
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
            double viol_grad[11] = {0.0};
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
                for (int i = 0; i < 11; ++i) if (viol_grad[i] > max_g) max_g = viol_grad[i];
                for (int i = 0; i < 11; ++i) if (viol_grad[i] > 0.0)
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

static bool find_best_clause(const std::vector<uint16_t>& chosen, const std::vector<uint16_t>& chosen4,
                             const Bit550& cand, int depth,
                             bool& has_clause, std::vector<int>& best_clause) {
    has_clause = false;
    best_clause.clear();
    std::vector<int> tmp_clause;

    uint16_t supp4_ch = 0, inter4_ch = FULL11;
    for (uint16_t e : chosen4) { supp4_ch |= e; inter4_ch &= e; }

    auto try_W = [&](const int64_t W[11]) -> bool {
        if (extract_clause_int(W, chosen, cand, tmp_clause)) {
            if (!has_clause || tmp_clause.size() < best_clause.size()) {
                best_clause = tmp_clause;
                has_clause = true;
            }
            return best_clause.empty();
        }
        return false;
    };

    // Exact integer Star-Killing duals (10/7)
    if (inter4_ch != 0) {
        uint16_t m = inter4_ch;
        while (m) {
            int r = __builtin_ctz(m);
            int64_t W[11]; for (int i = 0; i < 11; ++i) W[i] = (i == r) ? 0 : 1;
            if (try_W(W)) return true;
            m &= (uint16_t)(m - 1);
        }
    }
    // Exact integer 4-Set Support dual ((44-s)/(32-s))
    {
        int64_t W[11]; for (int i = 0; i < 11; ++i) W[i] = ((supp4_ch >> i) & 1) ? 3 : 4;
        if (try_W(W)) return true;
    }
    // Exact integer Pair-Absence duals (39/27 = 13/9)
    {
        uint16_t uncov = (uint16_t)(FULL11 ^ supp4_ch);
        int ul[11], nu = 0;
        for (int i = 0; i < 11; ++i) if ((uncov >> i) & 1) ul[nu++] = i;
        for (int a = 0; a < nu; ++a)
            for (int b = a + 1; b < nu; ++b) {
                int64_t W[11]; for (int i = 0; i < 11; ++i) W[i] = 3;
                W[ul[a]] = 6; W[ul[b]] = 6;
                if (try_W(W)) return true;
            }
    }
    // MWU-guided integer-certified duals (2 seeds)
    {
        double w1[11];
        for (int i = 0; i < 11; ++i) w1[i] = ((supp4_ch >> i) & 1) ? 1.0 : 1.4;
        mwu_shrink_clause(chosen, cand, w1, (depth <= 2 ? 120 : 55), has_clause, best_clause, tmp_clause);
        if (has_clause && best_clause.empty()) return true;

        if (!has_clause || best_clause.size() > 3) {
            int cd4[11] = {0};
            for (int k = 0; k < 6; ++k) {
                uint64_t bits = cand.w[k];
                if (k == 5) bits &= ((1ULL << 10) - 1ULL);
                while (bits) {
                    uint16_t m = ALL_E[(k << 6) | __builtin_ctzll(bits)];
                    while (m) { ++cd4[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                    bits &= bits - 1;
                }
            }
            double w2[11];
            for (int i = 0; i < 11; ++i) w2[i] = 1.0 / (1.0 + 0.15 * cd4[i]);
            mwu_shrink_clause(chosen, cand, w2, (depth <= 2 ? 120 : 55), has_clause, best_clause, tmp_clause);
            if (has_clause && best_clause.empty()) return true;
        }
    }
    return false;
}

std::atomic<uint64_t> G_NODES(0), G_PFAST(0), G_PDUAL(0), G_FB(0), G_SURV(0);
std::mutex G_MTX;
std::vector<std::vector<uint16_t>> G_SURVIVORS;

struct WorkerStats {
    uint64_t nodes = 0, pfast = 0, pdual = 0, fb = 0, surv = 0;
};

// Pure exact integer fast checks (Star-Killing 10/7, Support (44-s)/(32-s), Pair-Absence 39/27)
static inline bool fast_prune_exact(const std::vector<uint16_t>& chosen, const std::vector<uint16_t>& chosen4, const Bit550& cand) {
    uint16_t supp4_all = 0, inter4_all = FULL11;
    for (uint16_t e : chosen4) { supp4_all |= e; inter4_all &= e; }
    for (int k = 0; k < 6; ++k) {
        uint64_t bits = cand.w[k];
        if (k == 5) bits &= ((1ULL << 10) - 1ULL);
        while (bits) {
            uint16_t e = ALL_E[(k << 6) | __builtin_ctzll(bits)];
            supp4_all |= e;
            inter4_all &= e;
            bits &= bits - 1;
        }
    }
    // Star-Killing: 10/7 < P/Q  <=>  10*Q < 7*P
    if (inter4_all != 0 && 10LL * THR_Q < 7LL * THR_P) return true;
    int64_t s_all = pop11(supp4_all);
    // 4-Set Support: (44-s)/(32-s) < P/Q  <=>  (44-s)*Q < (32-s)*P
    if ((44LL - s_all) * THR_Q < (32LL - s_all) * THR_P) return true;
    // Pair-Absence at s_all == 9: 39/27 < P/Q  <=>  39*Q < 27*P
    if (s_all == 9 && 39LL * THR_Q < 27LL * THR_P) {
        uint16_t rem = (uint16_t)(FULL11 ^ supp4_all);
        bool has_rem = false;
        for (uint16_t e : chosen) if ((e & rem) == rem) { has_rem = true; break; }
        if (!has_rem) {
            for (int k = 5; k < 9 && !has_rem; ++k) {
                uint64_t bits = cand.w[k];
                while (bits) {
                    int id = (k << 6) | __builtin_ctzll(bits);
                    if (id >= N4 && (ALL_E[id] & rem) == rem) { has_rem = true; break; }
                    bits &= bits - 1;
                }
            }
        }
        if (!has_rem) return true;
    }
    return false;
}

void dfs(std::vector<uint16_t>& chosen, std::vector<uint16_t>& chosen4, const USet& u2, const USet& u3,
         Bit550 cand, int min_inter4, int forbid_u4, int depth, WorkerStats& st) {
    ++st.nodes;
    if (fast_prune_exact(chosen, chosen4, cand)) { ++st.pfast; return; }

    bool has_clause = false;
    std::vector<int> best_clause;
    if (find_best_clause(chosen, chosen4, cand, depth, has_clause, best_clause)) {
        ++st.pdual;
        return;
    }

    if (cand.empty()) {
        ++st.surv;
        std::lock_guard<std::mutex> lk(G_MTX);
        G_SURVIVORS.push_back(chosen);
        return;
    }

    auto step_include = [&](int v, const Bit550& base_cand) {
        uint16_t ev = ALL_E[v];
        USet nu2 = u2, nu3 = u3;
        for (uint16_t x : u2.list) nu3.add((uint16_t)(x | ev));
        for (uint16_t a : chosen)  nu2.add((uint16_t)(a | ev));

        size_t old_sz = chosen.size(), old_sz4 = chosen4.size();
        chosen.push_back(ev);
        if (v < N4) chosen4.push_back(ev);

        Bit550 ncand = base_cand;
        ncand.and_with(PAIR_OK[v]);
        if (v < N4) {
            if (min_inter4 == 2) ncand.and_with(INTER2_OK[v]);
            else if (min_inter4 == 3) ncand.and_with(INTER3_OK[v]);
        }

        Bit550 fcand;
        for (int k = 0; k < 9; ++k) {
            uint64_t bits = ncand.w[k];
            while (bits) {
                int id = (k << 6) | __builtin_ctzll(bits);
                uint16_t ei = ALL_E[id];
                if ((ei & ev) == ei) chosen.push_back(ei);
                else if (can_add(ei, nu2, nu3, chosen4, forbid_u4)) fcand.set(id);
                bits &= bits - 1;
            }
        }
        dfs(chosen, chosen4, nu2, nu3, fcand, min_inter4, forbid_u4, depth + 1, st);
        chosen.resize(old_sz);
        chosen4.resize(old_sz4);
    };

    if (has_clause) {
        std::sort(best_clause.begin(), best_clause.end());
        Bit550 rem_cand = cand;
        for (int v : best_clause) {
            rem_cand.clr(v);
            step_include(v, rem_cand);
        }
        return;
    }

    ++st.fb;
    int v = cand.first();
    cand.clr(v);
    step_include(v, cand);
    dfs(chosen, chosen4, u2, u3, cand, min_inter4, forbid_u4, depth + 1, st);
}

struct Task {
    std::vector<uint16_t> chosen, chosen4;
    USet u2, u3;
    Bit550 cand;
    int min_inter4, forbid_u4;
};

static inline uint16_t mk4(int a, int b, int c, int d) {
    return (uint16_t)((1u << a) | (1u << b) | (1u << c) | (1u << d));
}

static void expand_task(const Task& tk, std::vector<Task>& out_tasks, WorkerStats& st) {
    if (fast_prune_exact(tk.chosen, tk.chosen4, tk.cand)) { ++st.pfast; return; }
    bool has_clause = false;
    std::vector<int> cl;
    if (find_best_clause(tk.chosen, tk.chosen4, tk.cand, 1, has_clause, cl)) { ++st.pdual; return; }
    if (tk.cand.empty()) {
        ++st.surv;
        std::lock_guard<std::mutex> lk(G_MTX);
        G_SURVIVORS.push_back(tk.chosen);
        return;
    }
    if (!has_clause) {
        out_tasks.push_back(tk);
        return;
    }
    std::sort(cl.begin(), cl.end());
    Bit550 rem_cand = tk.cand;
    for (int v : cl) {
        rem_cand.clr(v);
        uint16_t ev = ALL_E[v];
        Task ch;
        ch.chosen = tk.chosen; ch.chosen4 = tk.chosen4;
        ch.u2 = tk.u2; ch.u3 = tk.u3;
        ch.min_inter4 = tk.min_inter4; ch.forbid_u4 = tk.forbid_u4;
        for (uint16_t x : tk.u2.list) ch.u3.add((uint16_t)(x | ev));
        for (uint16_t a : tk.chosen)  ch.u2.add((uint16_t)(a | ev));
        ch.chosen.push_back(ev);
        if (v < N4) ch.chosen4.push_back(ev);
        Bit550 ncand = rem_cand;
        ncand.and_with(PAIR_OK[v]);
        if (v < N4) {
            if (tk.min_inter4 == 2) ncand.and_with(INTER2_OK[v]);
            else if (tk.min_inter4 == 3) ncand.and_with(INTER3_OK[v]);
        }
        for (int k = 0; k < 9; ++k) {
            uint64_t bits = ncand.w[k];
            while (bits) {
                int id = (k << 6) | __builtin_ctzll(bits);
                uint16_t ei = ALL_E[id];
                if ((ei & ev) == ei) ch.chosen.push_back(ei);
                else if (can_add(ei, ch.u2, ch.u3, ch.chosen4, ch.forbid_u4)) ch.cand.set(id);
                bits &= bits - 1;
            }
        }
        out_tasks.push_back(std::move(ch));
    }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("Usage: prove_b11_t4 <P> <Q> [threads=28] [out_file=survivors.txt] [--only-23]\n");
        return 1;
    }
    THR_P = std::atoll(argv[1]);
    THR_Q = std::atoll(argv[2]);
    THR_F = (double)THR_P / (double)THR_Q;
    if (THR_Q <= 0 || 10LL * THR_Q >= 7LL * THR_P) {
        std::printf("ERROR: Require P/Q > 10/7 (Star-Killing bound)!\n");
        return 1;
    }
    int n_threads = (argc >= 4) ? std::atoi(argv[3]) : 28;
    std::string out_file = (argc >= 5) ? argv[4] : "survivors.txt";
    bool only_23 = (argc >= 6 && std::string(argv[5]) == "--only-23");

    auto t0 = std::chrono::steady_clock::now();
    std::printf("=== Exact 64-Bit Integer-Certified b=11, t=4 Prover ===\n");
    std::printf("Threshold: P/Q = %lld/%lld (%.6f), threads=%d, out=%s\n",
                (long long)THR_P, (long long)THR_Q, THR_F, n_threads, out_file.c_str());
    std::fflush(stdout);

    int idx = 0;
    for (int a = 0; a < 11; ++a)
        for (int b = a + 1; b < 11; ++b)
            for (int c = b + 1; c < 11; ++c)
                for (int d = c + 1; d < 11; ++d)
                    ALL_E[idx++] = mk4(a, b, c, d);
    for (int a = 0; a < 11; ++a)
        for (int b = a + 1; b < 11; ++b)
            for (int c = b + 1; c < 11; ++c)
                ALL_E[idx++] = (uint16_t)((1u << a) | (1u << b) | (1u << c));
    for (int a = 0; a < 11; ++a)
        for (int b = a + 1; b < 11; ++b)
            ALL_E[idx++] = (uint16_t)((1u << a) | (1u << b));

    for (int i = 0; i < N_EDGE; ++i)
        for (int j = 0; j < N_EDGE; ++j)
            if (i != j && pop11((uint16_t)(ALL_E[i] | ALL_E[j])) <= 7) PAIR_OK[i].set(j);
    for (int i = 0; i < N4; ++i)
        for (int j = 0; j < N_EDGE; ++j) {
            if (j >= N4 || pop11((uint16_t)(ALL_E[i] & ALL_E[j])) >= 2) INTER2_OK[i].set(j);
            if (j >= N4 || pop11((uint16_t)(ALL_E[i] & ALL_E[j])) >= 3) INTER3_OK[i].set(j);
        }

    auto run_case = [&](const char* name, std::vector<uint16_t> init4, int min_inter4, int forbid_u4, bool expand_d2) {
        auto ts = std::chrono::steady_clock::now();
        Task root;
        root.min_inter4 = min_inter4;
        root.forbid_u4  = forbid_u4;
        for (uint16_t e : init4) {
            for (uint16_t x : root.u2.list) root.u3.add((uint16_t)(x | e));
            for (uint16_t a : root.chosen)  root.u2.add((uint16_t)(a | e));
            root.chosen.push_back(e);
            root.chosen4.push_back(e);
        }
        for (int i = 0; i < N_EDGE; ++i) {
            uint16_t ei = ALL_E[i];
            bool already = false, sub_of_init = false;
            for (uint16_t e : init4) {
                if (ei == e) already = true;
                if ((ei & e) == ei && ei != e) sub_of_init = true;
            }
            if (already) continue;
            if (sub_of_init) { root.chosen.push_back(ei); continue; }
            bool ok = true;
            for (uint16_t e : init4) {
                if (pop11((uint16_t)(ei | e)) > 7) { ok = false; break; }
                if (i < N4 && pop11((uint16_t)(ei & e)) < min_inter4) { ok = false; break; }
            }
            if (!ok) continue;
            if (can_add(ei, root.u2, root.u3, root.chosen4, forbid_u4)) root.cand.set(i);
        }

        WorkerStats prep_st;
        std::vector<Task> d1_tasks;
        expand_task(root, d1_tasks, prep_st);
        if (d1_tasks.empty()) {
            std::printf("[DONE %-13s] pruned at root! init_cand=%d time=0.000s\n", name, root.cand.popcnt());
            std::fflush(stdout);
            return;
        }

        std::vector<Task> tasks;
        if (expand_d2) {
            size_t split_k = std::min(d1_tasks.size(), (size_t)40);
            for (size_t i = 0; i < d1_tasks.size(); ++i) {
                if (i < split_k) expand_task(d1_tasks[i], tasks, prep_st);
                else tasks.push_back(std::move(d1_tasks[i]));
            }
        } else {
            tasks = std::move(d1_tasks);
        }

        std::atomic<size_t> next_task(0), done_task(0);
        std::vector<WorkerStats> wstats(n_threads);
        std::vector<std::thread> pool;
        for (int t = 0; t < n_threads; ++t) {
            pool.emplace_back([&, t]() {
                while (true) {
                    size_t ti = next_task.fetch_add(1);
                    if (ti >= tasks.size()) break;
                    auto& tk = tasks[ti];
                    dfs(tk.chosen, tk.chosen4, tk.u2, tk.u3, tk.cand, tk.min_inter4, tk.forbid_u4, 2, wstats[t]);
                    done_task.fetch_add(1);
                }
            });
        }
        for (auto& th : pool) th.join();

        uint64_t cn = prep_st.nodes, cpf = prep_st.pfast, cpd = prep_st.pdual, cfb = prep_st.fb, csv = prep_st.surv;
        for (const auto& s : wstats) { cn += s.nodes; cpf += s.pfast; cpd += s.pdual; cfb += s.fb; csv += s.surv; }
        G_NODES += cn; G_PFAST += cpf; G_PDUAL += cpd; G_FB += cfb; G_SURV += csv;
        double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - ts).count();
        std::printf("[DONE %-13s] init_cand=%3d forbid_u4=%2d tasks=%4zu nodes=%8llu pfast=%4llu pdual=%8llu fb=%llu survivors=%llu time=%.3fs\n",
                    name, root.cand.popcnt(), forbid_u4, tasks.size(),
                    (unsigned long long)cn, (unsigned long long)cpf, (unsigned long long)cpd,
                    (unsigned long long)cfb, (unsigned long long)csv, dt);
        std::fflush(stdout);
    };

    run_case("Case3_0134",    {mk4(0,1,2,3), mk4(0,1,2,4), mk4(0,1,3,4)}, 3, 10, false);
    run_case("Case2A_2345",   {mk4(0,1,2,3), mk4(0,1,4,5), mk4(2,3,4,5)}, 2, 10, false);
    run_case("Case2Bi_1246",  {mk4(0,1,2,3), mk4(0,1,4,5), mk4(1,2,4,6)}, 2, 10, false);
    run_case("Case2Bii_1234", {mk4(0,1,2,3), mk4(0,1,4,5), mk4(1,2,3,4)}, 2, 10, false);
    if (!only_23) {
        run_case("Case1A_1478", {mk4(0,1,2,3), mk4(0,4,5,6), mk4(1,4,7,8)}, 1, 10, true);
        run_case("Case1B_1247", {mk4(0,1,2,3), mk4(0,4,5,6), mk4(1,2,4,7)}, 1,  9, true);
        run_case("Case1C_1245", {mk4(0,1,2,3), mk4(0,4,5,6), mk4(1,2,4,5)}, 1,  8, true);
        run_case("Case1D_1234", {mk4(0,1,2,3), mk4(0,4,5,6), mk4(1,2,3,4)}, 1,  8, true);
    }

    double dt_all = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("TOTAL: P/Q=%lld/%lld nodes=%llu pfast=%llu pdual=%llu fb=%llu survivors=%llu time=%.3fs\n",
                (long long)THR_P, (long long)THR_Q,
                (unsigned long long)G_NODES.load(), (unsigned long long)G_PFAST.load(),
                (unsigned long long)G_PDUAL.load(), (unsigned long long)G_FB.load(),
                (unsigned long long)G_SURV.load(), dt_all);
    std::fflush(stdout);

    std::ofstream out(out_file);
    for (const auto& f : G_SURVIVORS) {
        std::vector<uint16_t> sf = f;
        std::sort(sf.begin(), sf.end());
        for (size_t i = 0; i < sf.size(); ++i) {
            if (i) out << ' ';
            out << (int)sf[i];
        }
        out << '\n';
    }
    return 0;
}
