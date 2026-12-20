// ============================================================================
// Exact 64-Bit Integer-Certified b=11, t=5, max|E|<=3 Prover
// Targets: C(24,18,5)=12, C(28,21,5)=12, C(32,24,5)=12 (P/Q=1333/1000)
//          and C(29,22,5)=12 (P/Q=1318/1000)
// ============================================================================
// Pure 64-bit integer Weak LP Duality certification (P * comp_W > Q * S) +
// Exhaustive S_11 orbit decomposition of Case3, Case2A/2B, Case1A (12 subcases), Case1B (23 subcases).

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

static inline int pop11(uint16_t x) { return __builtin_popcount((unsigned)x); }

static int64_t THR_P = 1333;
static int64_t THR_Q = 1000;
static double  THR_F = 1.333;

static constexpr int N_TRIPLE = 165;
static constexpr int N_EDGE   = 220;
static constexpr uint16_t FULL11 = 0x7FFu;
static constexpr int64_t  W_SCALE = 1000000LL;

uint16_t ALL_E[N_EDGE];

struct Bit220 {
    uint64_t w[4];
    Bit220() { w[0] = w[1] = w[2] = w[3] = 0; }
    inline void set(int i) { w[i >> 6] |= (1ULL << (i & 63)); }
    inline void clr(int i) { w[i >> 6] &= ~(1ULL << (i & 63)); }
    inline bool test(int i) const { return (w[i >> 6] >> (i & 63)) & 1ULL; }
    inline bool empty() const { return (w[0] | w[1] | w[2] | w[3]) == 0; }
    inline int first() const {
        for (int k = 0; k < 4; ++k) if (w[k]) return (k << 6) + __builtin_ctzll(w[k]);
        return -1;
    }
    inline int popcnt() const {
        return __builtin_popcountll(w[0]) + __builtin_popcountll(w[1]) +
               __builtin_popcountll(w[2]) + __builtin_popcountll(w[3]);
    }
    inline void and_with(const Bit220& o) {
        w[0] &= o.w[0]; w[1] &= o.w[1]; w[2] &= o.w[2]; w[3] &= o.w[3];
    }
};

Bit220 INTER1_OK[N_TRIPLE];
Bit220 INTER2_OK[N_TRIPLE];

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

static inline bool can_add(uint16_t e, const USet& u2, const USet& u3, const USet& u4) {
    for (uint16_t x : u2.list) if (pop11((uint16_t)(e | x)) > 8) return false;
    for (uint16_t x : u3.list) if (pop11((uint16_t)(e | x)) > 9) return false;
    for (uint16_t x : u4.list) if ((uint16_t)(e | x) == FULL11) return false;
    return true;
}

static inline int64_t comp_W_int(uint16_t e, const int64_t W[11]) {
    int64_t c = 0;
    uint16_t comp = (uint16_t)(FULL11 ^ e);
    while (comp) { c += W[__builtin_ctz(comp)]; comp &= (uint16_t)(comp - 1); }
    return c;
}

static bool extract_clause_int(const int64_t W[11], const std::vector<uint16_t>& chosen,
                               const Bit220& cand, std::vector<int>& out_clause) {
    int64_t S = 0;
    for (int i = 0; i < 11; ++i) {
        if (W[i] < 0) return false;
        S += W[i];
    }
    if (S <= 0) return false;
    const int64_t rhs = THR_Q * S;
    for (int i = 0; i < 11; ++i) if (THR_P * (S - W[i]) <= rhs) return false;
    for (uint16_t e : chosen)    if (THR_P * comp_W_int(e, W) <= rhs) return false;
    out_clause.clear();
    for (int k = 0; k < 4; ++k) {
        uint64_t bits = cand.w[k];
        while (bits) {
            int idx = (k << 6) | __builtin_ctzll(bits);
            if (THR_P * comp_W_int(ALL_E[idx], W) <= rhs) out_clause.push_back(idx);
            bits &= bits - 1;
        }
    }
    return true;
}

static bool extract_clause_from_double(const double w[11], const std::vector<uint16_t>& chosen,
                                       const Bit220& cand, std::vector<int>& out_clause) {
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

static void mwu_shrink_clause(const std::vector<uint16_t>& chosen, const Bit220& cand,
                              double w[11], int iters,
                              bool& has_clause, std::vector<int>& best_clause, std::vector<int>& tmp_clause) {
    const double max_m_target = 1.0 - 1.0 / THR_F;
    uint16_t c_edges[N_EDGE];
    int nc = 0;
    for (int k = 0; k < 4; ++k) {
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

static inline bool fast_prune_exact(const std::vector<uint16_t>& chosen, const Bit220& cand) {
    uint16_t supp3 = 0, inter3 = FULL11;
    for (uint16_t e : chosen) if (pop11(e) == 3) { supp3 |= e; inter3 &= e; }
    for (int k = 0; k < 3; ++k) {
        uint64_t bits = cand.w[k];
        if (k == 2) bits &= ((1ULL << 37) - 1ULL);
        while (bits) {
            uint16_t e = ALL_E[(k << 6) | __builtin_ctzll(bits)];
            supp3 |= e; inter3 &= e;
            bits &= bits - 1;
        }
    }
    // Star-Killing: 10/8 < P/Q
    if (inter3 != 0 && 10LL * THR_Q < 8LL * THR_P) return true;
    int64_t s = pop11(supp3);
    // 3-Set Support: (33-s)/(27-s) < P/Q
    if ((33LL - s) * THR_Q < (27LL - s) * THR_P) return true;
    // Pair-Absence at s==9: 26/20 < P/Q
    if (s == 9 && 26LL * THR_Q < 20LL * THR_P) {
        uint16_t rem = (uint16_t)(FULL11 ^ supp3);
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

static bool find_best_clause(const std::vector<uint16_t>& chosen, const Bit220& cand, int depth,
                             bool& has_clause, std::vector<int>& best_clause) {
    has_clause = false;
    best_clause.clear();
    std::vector<int> tmp_clause;

    uint16_t supp3_ch = 0, inter3_ch = FULL11;
    for (uint16_t e : chosen) if (pop11(e) == 3) { supp3_ch |= e; inter3_ch &= e; }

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

    if (inter3_ch != 0) {
        uint16_t m = inter3_ch;
        while (m) {
            int r = __builtin_ctz(m);
            int64_t W[11]; for (int i = 0; i < 11; ++i) W[i] = (i == r) ? 0 : 1;
            if (try_W(W)) return true;
            m &= (uint16_t)(m - 1);
        }
    }
    uint16_t uncov = (uint16_t)(FULL11 ^ supp3_ch);
    int ul[11], nu = 0;
    for (int i = 0; i < 11; ++i) if ((uncov >> i) & 1) ul[nu++] = i;
    for (int a = 0; a < nu; ++a)
        for (int b = a + 1; b < nu; ++b) {
            int64_t W[11]; for (int i = 0; i < 11; ++i) W[i] = 2;
            W[ul[a]] = 4; W[ul[b]] = 4;
            if (try_W(W)) return true;
        }
    if (nu >= 3 && nu <= 5) {
        for (int a = 0; a < nu; ++a)
            for (int b = a + 1; b < nu; ++b)
                for (int c = b + 1; c < nu; ++c) {
                    int64_t W[11]; for (int i = 0; i < 11; ++i) W[i] = 2;
                    W[ul[a]] = 3; W[ul[b]] = 3; W[ul[c]] = 3;
                    if (try_W(W)) return true;
                }
    }
    {
        double w1[11];
        for (int i = 0; i < 11; ++i) w1[i] = ((supp3_ch >> i) & 1) ? 1.0 : 1.4;
        mwu_shrink_clause(chosen, cand, w1, (depth <= 2 ? 120 : 55), has_clause, best_clause, tmp_clause);
        if (has_clause && best_clause.empty()) return true;

        if (!has_clause || best_clause.size() > 3) {
            int cd3[11] = {0};
            for (int k = 0; k < 3; ++k) {
                uint64_t bits = cand.w[k];
                if (k == 2) bits &= ((1ULL << 37) - 1ULL);
                while (bits) {
                    uint16_t m = ALL_E[(k << 6) | __builtin_ctzll(bits)];
                    while (m) { ++cd3[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                    bits &= bits - 1;
                }
            }
            double w2[11];
            for (int i = 0; i < 11; ++i) w2[i] = 1.0 / (1.0 + 0.2 * cd3[i]);
            mwu_shrink_clause(chosen, cand, w2, (depth <= 2 ? 120 : 55), has_clause, best_clause, tmp_clause);
            if (has_clause && best_clause.empty()) return true;
        }
    }
    return false;
}

std::atomic<uint64_t> G_NODES(0), G_PFAST(0), G_PDUAL(0), G_FB(0), G_SURV(0);
std::mutex G_MTX;
std::vector<std::vector<uint16_t>> G_SURVIVORS;

struct WorkerStats { uint64_t nodes = 0, pfast = 0, pdual = 0, fb = 0, surv = 0; };

void dfs(std::vector<uint16_t>& chosen, const USet& u2, const USet& u3, const USet& u4,
         Bit220 cand, int min_inter3, int depth, WorkerStats& st) {
    ++st.nodes;
    if (fast_prune_exact(chosen, cand)) { ++st.pfast; return; }

    bool has_clause = false;
    std::vector<int> best_clause;
    if (find_best_clause(chosen, cand, depth, has_clause, best_clause)) { ++st.pdual; return; }

    if (cand.empty()) {
        ++st.surv;
        std::lock_guard<std::mutex> lk(G_MTX);
        G_SURVIVORS.push_back(chosen);
        return;
    }

    auto step_include = [&](int v, const Bit220& base_cand) {
        uint16_t ev = ALL_E[v];
        USet nu2 = u2, nu3 = u3, nu4 = u4;
        for (uint16_t x : u3.list) nu4.add((uint16_t)(x | ev));
        for (uint16_t x : u2.list) nu3.add((uint16_t)(x | ev));
        for (uint16_t a : chosen)  nu2.add((uint16_t)(a | ev));

        size_t old_sz = chosen.size();
        chosen.push_back(ev);

        Bit220 ncand = base_cand;
        if (v < N_TRIPLE) {
            if (min_inter3 == 1) ncand.and_with(INTER1_OK[v]);
            else if (min_inter3 == 2) ncand.and_with(INTER2_OK[v]);
        }

        Bit220 fcand;
        for (int k = 0; k < 4; ++k) {
            uint64_t bits = ncand.w[k];
            while (bits) {
                int id = (k << 6) | __builtin_ctzll(bits);
                uint16_t ei = ALL_E[id];
                if ((ei & ev) == ei) chosen.push_back(ei);
                else if (can_add(ei, nu2, nu3, nu4)) fcand.set(id);
                bits &= bits - 1;
            }
        }
        dfs(chosen, nu2, nu3, nu4, fcand, min_inter3, depth + 1, st);
        chosen.resize(old_sz);
    };

    if (has_clause) {
        std::sort(best_clause.begin(), best_clause.end());
        Bit220 rem_cand = cand;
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
    dfs(chosen, u2, u3, u4, cand, min_inter3, depth + 1, st);
}

struct Task {
    std::vector<uint16_t> chosen;
    USet u2, u3, u4;
    Bit220 cand;
    int min_inter3;
};

static inline uint16_t mk3(int a, int b, int c) {
    return (uint16_t)((1u << a) | (1u << b) | (1u << c));
}

static void expand_task(const Task& tk, std::vector<Task>& out_tasks, WorkerStats& st) {
    if (fast_prune_exact(tk.chosen, tk.cand)) { ++st.pfast; return; }
    bool has_clause = false;
    std::vector<int> cl;
    if (find_best_clause(tk.chosen, tk.cand, 1, has_clause, cl)) { ++st.pdual; return; }
    if (tk.cand.empty()) {
        ++st.surv;
        std::lock_guard<std::mutex> lk(G_MTX);
        G_SURVIVORS.push_back(tk.chosen);
        return;
    }
    if (!has_clause) { out_tasks.push_back(tk); return; }
    std::sort(cl.begin(), cl.end());
    Bit220 rem_cand = tk.cand;
    for (int v : cl) {
        rem_cand.clr(v);
        uint16_t ev = ALL_E[v];
        Task ch;
        ch.chosen = tk.chosen;
        ch.u2 = tk.u2; ch.u3 = tk.u3; ch.u4 = tk.u4;
        ch.min_inter3 = tk.min_inter3;
        for (uint16_t x : tk.u3.list) ch.u4.add((uint16_t)(x | ev));
        for (uint16_t x : tk.u2.list) ch.u3.add((uint16_t)(x | ev));
        for (uint16_t a : tk.chosen)  ch.u2.add((uint16_t)(a | ev));
        ch.chosen.push_back(ev);
        Bit220 ncand = rem_cand;
        if (v < N_TRIPLE) {
            if (tk.min_inter3 == 1) ncand.and_with(INTER1_OK[v]);
            else if (tk.min_inter3 == 2) ncand.and_with(INTER2_OK[v]);
        }
        for (int k = 0; k < 4; ++k) {
            uint64_t bits = ncand.w[k];
            while (bits) {
                int id = (k << 6) | __builtin_ctzll(bits);
                uint16_t ei = ALL_E[id];
                if ((ei & ev) == ei) ch.chosen.push_back(ei);
                else if (can_add(ei, ch.u2, ch.u3, ch.u4)) ch.cand.set(id);
                bits &= bits - 1;
            }
        }
        out_tasks.push_back(std::move(ch));
    }
}

// Compute exact orbit of `rep` under Stabilizer of `fixed_edge` in Aut({0,1,2},{3,4,5}) (fixing 6..10)
static std::set<uint16_t> stab_orbit(uint16_t fixed_edge, uint16_t rep) {
    std::set<uint16_t> orb;
    int p1[3] = {0, 1, 2}, p2[3] = {3, 4, 5};
    for (int sw = 0; sw < 2; ++sw) {
        std::sort(p1, p1 + 3);
        do {
            std::sort(p2, p2 + 3);
            do {
                int mp[11];
                for (int i = 0; i < 11; ++i) mp[i] = i;
                for (int i = 0; i < 3; ++i) {
                    mp[i]     = sw ? p2[i] : p1[i];
                    mp[3 + i] = sw ? p1[i] : p2[i];
                }
                auto apply = [&](uint16_t e) {
                    uint16_t r = 0;
                    for (int i = 0; i < 11; ++i) if ((e >> i) & 1) r |= (uint16_t)(1u << mp[i]);
                    return r;
                };
                if (fixed_edge == 0 || apply(fixed_edge) == fixed_edge) {
                    orb.insert(apply(rep));
                }
            } while (std::next_permutation(p2, p2 + 3));
        } while (std::next_permutation(p1, p1 + 3));
    }
    return orb;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("Usage: prove_b11_t5_exact <P> <Q> [threads=28] [out_file=survivors_b11_t5.txt]\n");
        return 1;
    }
    THR_P = std::atoll(argv[1]);
    THR_Q = std::atoll(argv[2]);
    THR_F = (double)THR_P / (double)THR_Q;
    if (THR_Q <= 0 || 25LL * THR_Q >= 19LL * THR_P) {
        std::printf("ERROR: Require P/Q > 25/19 = 1.315789!\n");
        return 1;
    }
    int n_threads = (argc >= 4) ? std::atoi(argv[3]) : 28;
    std::string out_file = (argc >= 5) ? argv[4] : "survivors_b11_t5.txt";

    auto t0 = std::chrono::steady_clock::now();
    std::printf("=== Exact 64-Bit Integer-Certified b=11, t=5, max|E|<=3 Prover ===\n");
    std::printf("Threshold: P/Q = %lld/%lld (%.6f), threads=%d, out=%s\n",
                (long long)THR_P, (long long)THR_Q, THR_F, n_threads, out_file.c_str());
    std::fflush(stdout);

    int idx = 0;
    for (int a = 0; a < 11; ++a)
        for (int b = a + 1; b < 11; ++b)
            for (int c = b + 1; c < 11; ++c)
                ALL_E[idx++] = mk3(a, b, c);
    for (int a = 0; a < 11; ++a)
        for (int b = a + 1; b < 11; ++b)
            ALL_E[idx++] = (uint16_t)((1u << a) | (1u << b));

    for (int i = 0; i < N_TRIPLE; ++i)
        for (int j = 0; j < N_EDGE; ++j) {
            if (j >= N_TRIPLE || pop11((uint16_t)(ALL_E[i] & ALL_E[j])) >= 1) INTER1_OK[i].set(j);
            if (j >= N_TRIPLE || pop11((uint16_t)(ALL_E[i] & ALL_E[j])) >= 2) INTER2_OK[i].set(j);
        }

    const uint16_t MASK_R   = (1u<<6)|(1u<<7)|(1u<<8)|(1u<<9)|(1u<<10);
    const uint16_t MASK_910 = (1u<<9)|(1u<<10);
    const uint16_t MASK_710 = (1u<<7)|(1u<<8)|(1u<<9)|(1u<<10);

    auto run_case = [&](const char* name, std::vector<uint16_t> init3, int min_inter3, int r_mode,
                        const std::set<uint16_t>& extra_forbid, bool expand_d2) {
        auto ts = std::chrono::steady_clock::now();
        Task root;
        root.min_inter3 = min_inter3;
        for (uint16_t e : init3) {
            for (uint16_t x : root.u3.list) root.u4.add((uint16_t)(x | e));
            for (uint16_t x : root.u2.list) root.u3.add((uint16_t)(x | e));
            for (uint16_t a : root.chosen)  root.u2.add((uint16_t)(a | e));
            root.chosen.push_back(e);
        }
        for (int i = 0; i < N_EDGE; ++i) {
            uint16_t ei = ALL_E[i];
            if (extra_forbid.count(ei)) continue;
            bool already = false, sub_of_init = false;
            for (uint16_t e : init3) {
                if (ei == e) already = true;
                if ((ei & e) == ei && ei != e) sub_of_init = true;
            }
            if (already) continue;
            if (sub_of_init) { root.chosen.push_back(ei); continue; }
            if (min_inter3 > 0 && i < N_TRIPLE) {
                bool ok = true;
                for (uint16_t e : init3) if (pop11((uint16_t)(ei & e)) < min_inter3) { ok = false; break; }
                if (!ok) continue;
            }
            if (r_mode == 1) {
                if (pop11((uint16_t)(ei & MASK_R)) >= 2 && (ei & MASK_910) != 0) continue;
            } else if (r_mode == 2) {
                if (pop11((uint16_t)(ei & MASK_710)) >= 2) continue;
            }
            if (can_add(ei, root.u2, root.u3, root.u4)) root.cand.set(i);
        }

        WorkerStats prep_st;
        std::vector<Task> d1_tasks;
        expand_task(root, d1_tasks, prep_st);
        if (d1_tasks.empty()) {
            std::printf("[DONE %-18s] pruned at root! cand=%3d time=0.000s\n", name, root.cand.popcnt());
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

        std::atomic<size_t> next_task(0);
        std::vector<WorkerStats> wstats(n_threads);
        std::vector<std::thread> pool;
        for (int t = 0; t < n_threads; ++t) {
            pool.emplace_back([&, t]() {
                while (true) {
                    size_t ti = next_task.fetch_add(1);
                    if (ti >= tasks.size()) break;
                    auto& tk = tasks[ti];
                    dfs(tk.chosen, tk.u2, tk.u3, tk.u4, tk.cand, tk.min_inter3, 2, wstats[t]);
                }
            });
        }
        for (auto& th : pool) th.join();

        uint64_t cn = prep_st.nodes, cpf = prep_st.pfast, cpd = prep_st.pdual, cfb = prep_st.fb, csv = prep_st.surv;
        for (const auto& s : wstats) { cn += s.nodes; cpf += s.pfast; cpd += s.pdual; cfb += s.fb; csv += s.surv; }
        G_NODES += cn; G_PFAST += cpf; G_PDUAL += cpd; G_FB += cfb; G_SURV += csv;
        double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - ts).count();
        std::printf("[DONE %-18s] cand=%3d tasks=%4zu nodes=%9llu pdual=%9llu fb=%4llu surv=%4llu time=%.3fs\n",
                    name, root.cand.popcnt(), tasks.size(),
                    (unsigned long long)cn, (unsigned long long)cpd,
                    (unsigned long long)cfb, (unsigned long long)csv, dt);
        std::fflush(stdout);
    };

    const std::set<uint16_t> EMPTY_F;
    // 1. Intersecting cases (instant!)
    run_case("Case3_2inter", {mk3(0,1,2), mk3(0,1,3)}, 2, 0, EMPTY_F, false);
    run_case("Case2A_135",   {mk3(0,1,2), mk3(0,3,4), mk3(1,3,5)}, 1, 0, EMPTY_F, false);
    run_case("Case2B_123",   {mk3(0,1,2), mk3(0,3,4), mk3(1,2,3)}, 1, 0, EMPTY_F, false);

    // 2. Case 1A (disjoint {0,1,2},{3,4,5}, pairs in R lie in {6,7,8})
    const uint16_t E1 = mk3(0,1,2), E2 = mk3(3,4,5);
    // All 15 triples touching 10 (with 2 verts in {0..5})
    std::set<uint16_t> all_tri10;
    for (int a = 0; a < 6; ++a)
        for (int b = a + 1; b < 6; ++b)
            all_tri10.insert(mk3(a, b, 10));

    // Case 1A-i: T3 = {0,1,9}
    {
        uint16_t t3 = mk3(0,1,9);
        run_case("C1A_019_no10", {E1, E2, t3}, 0, 1, all_tri10, true);
        uint16_t t4_reps[5] = {mk3(0,1,10), mk3(0,2,10), mk3(0,3,10), mk3(2,3,10), mk3(3,4,10)};
        const char* t4_names[5] = {"C1A_019_0110","C1A_019_0210","C1A_019_0310","C1A_019_2310","C1A_019_3410"};
        std::set<uint16_t> prev;
        for (int i = 0; i < 5; ++i) {
            auto orb = stab_orbit(t3, t4_reps[i]);
            run_case(t4_names[i], {E1, E2, t3, t4_reps[i]}, 0, 1, prev, true);
            prev.insert(orb.begin(), orb.end());
        }
        if (prev.size() != 15) { std::printf("INTERNAL ERR C1A_019\n"); return 2; }
    }
    // Case 1A-ii: T3 = {0,3,9} (forbids orbit of {0,1,9}!)
    {
        auto forb_019 = stab_orbit(0, mk3(0,1,9)); // 6 triples
        uint16_t t3 = mk3(0,3,9);
        std::set<uint16_t> f_no10 = forb_019; f_no10.insert(all_tri10.begin(), all_tri10.end());
        run_case("C1A_039_no10", {E1, E2, t3}, 0, 1, f_no10, true);
        uint16_t t4_reps[5] = {mk3(0,3,10), mk3(0,1,10), mk3(1,2,10), mk3(1,3,10), mk3(1,4,10)};
        const char* t4_names[5] = {"C1A_039_0310","C1A_039_0110","C1A_039_1210","C1A_039_1310","C1A_039_1410"};
        std::set<uint16_t> prev = forb_019;
        size_t cnt10 = 0;
        for (int i = 0; i < 5; ++i) {
            auto orb = stab_orbit(t3, t4_reps[i]);
            cnt10 += orb.size();
            run_case(t4_names[i], {E1, E2, t3, t4_reps[i]}, 0, 1, prev, true);
            prev.insert(orb.begin(), orb.end());
        }
        if (cnt10 != 15) { std::printf("INTERNAL ERR C1A_039\n"); return 2; }
    }

    // 3. Case 1B (disjoint {0,1,2},{3,4,5}, pairs in R contain 6 -> no edge has >=2 in {7,8,9,10})
    // WLOG 7, 8, 9 all appear in 3-sets! Split on T7 (3 orbits) and T8 (8+7+8 = 23 sub-orbits)!
    {
        struct BSpec { const char* tag; uint16_t t7; std::vector<uint16_t> t8s; };
        std::vector<BSpec> bspecs = {
            {"017", mk3(0,1,7), {mk3(0,1,8),mk3(0,2,8),mk3(0,3,8),mk3(0,6,8),mk3(2,3,8),mk3(2,6,8),mk3(3,4,8),mk3(3,6,8)}},
            {"037", mk3(0,3,7), {mk3(0,3,8),mk3(0,1,8),mk3(1,3,8),mk3(0,6,8),mk3(1,2,8),mk3(1,4,8),mk3(1,6,8)}},
            {"067", mk3(0,6,7), {mk3(0,6,8),mk3(0,1,8),mk3(0,3,8),mk3(1,2,8),mk3(1,3,8),mk3(1,6,8),mk3(3,4,8),mk3(3,6,8)}},
        };
        std::set<uint16_t> prev_t7;
        for (const auto& bs : bspecs) {
            std::set<uint16_t> prev = prev_t7;
            size_t cnt8 = 0;
            for (size_t j = 0; j < bs.t8s.size(); ++j) {
                auto orb8 = stab_orbit(bs.t7, bs.t8s[j]);
                cnt8 += orb8.size();
                char cname[32];
                std::snprintf(cname, sizeof(cname), "C1B_%s_%zu", bs.tag, j);
                run_case(cname, {E1, E2, bs.t7, bs.t8s[j]}, 0, 2, prev, true);
                prev.insert(orb8.begin(), orb8.end());
            }
            if (cnt8 != 21) { std::printf("INTERNAL ERR C1B_%s cnt8=%zu\n", bs.tag, cnt8); return 2; }
            auto orb7 = stab_orbit(0, bs.t7);
            prev_t7.insert(orb7.begin(), orb7.end());
        }
        if (prev_t7.size() != 21) { std::printf("INTERNAL ERR C1B prev_t7=%zu\n", prev_t7.size()); return 2; }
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
