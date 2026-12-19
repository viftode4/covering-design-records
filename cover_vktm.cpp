// High-speed exact incremental local search for lottery covering designs C(v,k,t,m) with m = t + 1, v <= 64.
// Core features:
//  1) Exact dual-layer state: m-subset cov_m / owner_xor_m / weight_m + t-subset aggregated U[T] + break_total[b][e].
//  2) Single-pass shared evaluation for fixed (B, y):
//       Pass 1: C(k, t-1) subsets S c B -> exact make_w for all x in B simultaneously.
//       Pass 2: C(k, t)   subsets T c B -> exact break_w correction for all x in B simultaneously.
//  3) Anti-drift 1<->2 transition check: popcnt(mask[u] & m_mask[M]) == t before touching break_total[u].
//  4) Dynamic clause weighting + exact weight decay via dense weighted_list (w > 1), syncing U[T] and break_total.
//  5) Fast flat open-addressing hash set for duplicate-block interception + U[T]-based 128-sample greedy cold start.
//  6) Three portfolio search modes:
//       --mode sa      : Macro block-descent + unweighted Simulated Annealing (focused M + block moves) + reheat.
//       --mode wlsm    : Macro block-descent + gentle multi-M clause-weighted Tabu + weighted_list decay.
//       --mode hybrid  : Macro block-descent + SA cooling -> gentle WLSM endgame when uncov is small/stagnant.
//  7) Warm-start shrink mode (--init <file>) with optional LNS extra drop-and-refill.
//  8) Full per-step brute-force invariant check under -DDEBUG_VERIFY_EVERY_STEP.

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#if defined(__cplusplus) && __cplusplus >= 202002L
#include <bit>
static inline int popcnt64(uint64_t x) { return std::popcount(x); }
static inline int ctz64(uint64_t x) { return std::countr_zero(x); }
#else
static inline int popcnt64(uint64_t x) { return __builtin_popcountll(x); }
static inline int ctz64(uint64_t x) { return __builtin_ctzll(x); }
#endif

// Fast splitmix64 + xoshiro256** PRNG
struct Rng {
    uint64_t s[4];
    explicit Rng(uint64_t seed = 1) {
        auto sm = [&]() {
            uint64_t z = (seed += 0x9E3779B97F4A7C15ULL);
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
            return z ^ (z >> 31);
        };
        for (int i = 0; i < 4; ++i) s[i] = sm();
    }
    static inline uint64_t rotl(const uint64_t x, int k) {
        return (x << k) | (x >> (64 - k));
    }
    inline uint64_t next_u64() {
        const uint64_t result = rotl(s[1] * 5, 7) * 9;
        const uint64_t t = s[1] << 17;
        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];
        s[2] ^= t;
        s[3] = rotl(s[3], 45);
        return result;
    }
    inline uint32_t next_u32(uint32_t bound) {
        return (uint32_t)(((__uint128_t)next_u64() * bound) >> 64);
    }
    inline double next_f64() {
        return (double)(next_u64() >> 11) * (1.0 / 9007199254740992.0);
    }
};

// Flat open-addressing hash set for non-zero uint64_t block bitmasks
struct MaskHashSet {
    std::vector<uint64_t> table;
    uint32_t mask_sz = 0;
    uint32_t count = 0;

    static inline uint64_t mix(uint64_t k) {
        k ^= k >> 33;
        k *= 0xff51afd7ed558ccdULL;
        k ^= k >> 33;
        k *= 0xc4ceb9fe1a85ec53ULL;
        k ^= k >> 33;
        return k;
    }

    void init(uint32_t expected_b) {
        uint32_t cap = 64;
        while (cap < expected_b * 8u) cap <<= 1;
        table.assign(cap, 0ULL);
        mask_sz = cap - 1;
        count = 0;
    }

    inline bool contains(uint64_t key) const {
        uint32_t h = (uint32_t)mix(key) & mask_sz;
        while (true) {
            uint64_t v = table[h];
            if (v == key) return true;
            if (v == 0ULL) return false;
            h = (h + 1) & mask_sz;
        }
    }

    inline bool insert(uint64_t key) {
        uint32_t h = (uint32_t)mix(key) & mask_sz;
        while (true) {
            uint64_t v = table[h];
            if (v == key) return false;
            if (v == 0ULL) {
                table[h] = key;
                ++count;
                return true;
            }
            h = (h + 1) & mask_sz;
        }
    }

    inline void erase(uint64_t key) {
        uint32_t h = (uint32_t)mix(key) & mask_sz;
        while (table[h] != key) {
            if (table[h] == 0ULL) return;
            h = (h + 1) & mask_sz;
        }
        --count;
        uint32_t hole = h;
        uint32_t cur = (hole + 1) & mask_sz;
        while (table[cur] != 0ULL) {
            uint32_t ideal = (uint32_t)mix(table[cur]) & mask_sz;
            bool should_move = ((cur - ideal) & mask_sz) >= ((cur - hole) & mask_sz);
            if (should_move) {
                table[hole] = table[cur];
                hole = cur;
            }
            cur = (cur + 1) & mask_sz;
        }
        table[hole] = 0ULL;
    }
};

enum SearchMode {
    MODE_SA = 0,
    MODE_WLSM = 1,
    MODE_HYBRID = 2,
    MODE_METRO = 3
};

struct Solver {
    static constexpr int MAX_V = 64;
    static constexpr int MAX_K = 16;
    static constexpr int MAX_M = 8;

    int V, K, T, M, B;
    uint32_t N_m = 0;
    uint32_t N_t = 0;
    uint32_t C[MAX_V + 1][MAX_M + 3];

    // Precomputed combination index tables (stride-packed)
    std::vector<int> comb_k_tm1;   int n_k_tm1 = 0;
    std::vector<int> comb_k_t;     int n_k_t = 0;
    std::vector<int> comb_k_m;     int n_k_m = 0;
    std::vector<int> comb_km1_tm1; int n_km1_tm1 = 0;
    std::vector<int> comb_km1_t;   int n_km1_t = 0;

    // m-subset state
    std::vector<uint64_t> m_mask;
    std::vector<uint16_t> cov_m;
    std::vector<uint16_t> owner_xor_m;
    std::vector<uint32_t> weight_m;

    // Dense uncovered list (cov_m == 0)
    std::vector<uint32_t> uncov_list;
    std::vector<int32_t> uncov_pos;
    uint64_t total_uncov_w = 0;

    // Dense weighted list (weight_m > 1)
    std::vector<uint32_t> weighted_list;
    std::vector<int32_t> weighted_pos;

    // t-subset exact uncovered weight sum U[T]
    std::vector<uint64_t> U;

    // Block state
    std::vector<uint64_t> block_mask;
    std::vector<int> blocks;           // B * MAX_K, sorted per block
    std::vector<uint64_t> break_total; // B * MAX_V
    MaskHashSet block_set;

    // Tabu state: tabu_until[bi * V + elem]
    std::vector<uint64_t> tabu_until;

    // Config & stats
    Rng rng;
    SearchMode mode = MODE_HYBRID;
    int tabu_tenure = 10;
    int greedy_samples = 128;
    int decay_every = 150;
    int sideways_limit = 5;
    int batch_m = 4;
    double temp_start = 4.0;
    double temp_end = 0.20;
    double temp_cur = 4.0;
    double cool_rate = 0.999985;
    double cool_sec = 0.0; // if > 0, use time-based exponential cooling over cool_sec
    uint64_t reheat_patience = 80000;
    int wlsm_switch_uncov = 80;
    bool wlsm_active = false;
    bool do_macro_descent = true;

    uint64_t total_bumps = 0;
    uint64_t total_decays = 0;
    uint64_t total_commits = 0;
    uint64_t total_reheats = 0;

    Solver(int v, int k, int t, int m, int b, uint64_t seed)
        : V(v), K(k), T(t), M(m), B(b), rng(seed) {
        if (V < 4 || V > MAX_V || K < 2 || K > MAX_K || T < 2 || T >= K || M != T + 1 || M > MAX_M) {
            std::cerr << "Unsupported parameters for cover_vktm: v=" << V
                      << " k=" << K << " t=" << T << " m=" << M << " (requires v<=64, m=t+1, k<=16, m<=8)\n";
            std::exit(2);
        }
        std::memset(C, 0, sizeof(C));
        for (int n = 0; n <= V; ++n) {
            C[n][0] = 1;
            for (int r = 1; r <= M + 2 && r <= n; ++r) {
                C[n][r] = C[n - 1][r - 1] + C[n - 1][r];
            }
        }
        N_m = C[V][M];
        N_t = C[V][T];

        build_comb_table(K, T - 1, comb_k_tm1, n_k_tm1);
        build_comb_table(K, T,     comb_k_t,   n_k_t);
        build_comb_table(K, M,     comb_k_m,   n_k_m);
        build_comb_table(K - 1, T - 1, comb_km1_tm1, n_km1_tm1);
        build_comb_table(K - 1, T,     comb_km1_t,   n_km1_t);

        m_mask.resize(N_m);
        build_m_masks();

        cov_m.assign(N_m, 0);
        owner_xor_m.assign(N_m, 0);
        weight_m.assign(N_m, 1);

        uncov_list.resize(N_m);
        uncov_pos.resize(N_m);
        for (uint32_t i = 0; i < N_m; ++i) {
            uncov_list[i] = i;
            uncov_pos[i] = (int32_t)i;
        }
        total_uncov_w = N_m;

        weighted_list.clear();
        weighted_list.reserve(std::min<uint32_t>(N_m, 65536u));
        weighted_pos.assign(N_m, -1);

        U.assign(N_t, (uint64_t)(V - T));

        block_mask.assign(B, 0ULL);
        blocks.assign((size_t)B * MAX_K, 0);
        break_total.assign((size_t)B * MAX_V, 0ULL);
        block_set.init((uint32_t)B);
        tabu_until.assign((size_t)B * V, 0ULL);
    }

    static void build_comb_table(int n, int r, std::vector<int>& out, int& cnt) {
        out.clear();
        cnt = 0;
        if (r < 0 || r > n) return;
        std::vector<int> a(r);
        for (int i = 0; i < r; ++i) a[i] = i;
        while (true) {
            for (int i = 0; i < r; ++i) out.push_back(a[i]);
            ++cnt;
            int p = r - 1;
            while (p >= 0 && a[p] == n - r + p) --p;
            if (p < 0) break;
            ++a[p];
            for (int j = p + 1; j < r; ++j) a[j] = a[j - 1] + 1;
        }
    }

    void build_m_masks() {
        int a[MAX_M];
        for (int i = 0; i < M; ++i) a[i] = i;
        while (true) {
            uint32_t rk = 0;
            uint64_t mk = 0;
            for (int i = 0; i < M; ++i) {
                rk += C[a[i]][i + 1];
                mk |= (1ULL << a[i]);
            }
            m_mask[rk] = mk;
            int p = M - 1;
            while (p >= 0 && a[p] == V - M + p) --p;
            if (p < 0) break;
            ++a[p];
            for (int j = p + 1; j < M; ++j) a[j] = a[j - 1] + 1;
        }
    }

    inline uint32_t rank_sorted(const int* s, int len) const {
        uint32_t r = 0;
        for (int i = 0; i < len && i < MAX_M; ++i) r += C[s[i]][i + 1];
        return r;
    }

    inline uint32_t rank_insert1(const int* s, int len, int y) const {
        uint32_t r = 0;
        int i = 0;
        while (i < len && s[i] < y) {
            r += C[s[i]][i + 1];
            ++i;
        }
        r += C[y][i + 1];
        while (i < len) {
            r += C[s[i]][i + 2];
            ++i;
        }
        return r;
    }

    inline uint32_t rank_insert2(const int* s, int len, int a, int b) const {
        uint32_t r = 0;
        int i = 0, out = 1;
        while (i < len && s[i] < a) { r += C[s[i]][out++]; ++i; }
        r += C[a][out++];
        while (i < len && s[i] < b) { r += C[s[i]][out++]; ++i; }
        r += C[b][out++];
        while (i < len) { r += C[s[i]][out++]; ++i; }
        return r;
    }

    inline void update_U_for_m_elems(const int* me, int64_t delta) {
        uint32_t pref[MAX_M + 2] = {0};
        uint32_t suff[MAX_M + 2] = {0};
        for (int i = 0; i < M; ++i) {
            pref[i + 1] = pref[i] + C[me[i]][i + 1];
        }
        for (int i = M - 1; i >= 1; --i) {
            suff[i] = suff[i + 1] + C[me[i]][i];
        }
        suff[0] = suff[1];
        for (int skip = 0; skip < M; ++skip) {
            uint32_t trk = pref[skip] + suff[skip + 1];
            U[trk] = (uint64_t)((int64_t)U[trk] + delta);
        }
    }

    inline void update_U_for_mid(uint32_t mid, int64_t delta) {
        int me[MAX_M] = {0};
        uint64_t mk = m_mask[mid];
        int cnt = 0;
        while (mk) {
            me[cnt++] = ctz64(mk);
            mk &= mk - 1;
        }
        update_U_for_m_elems(me, delta);
    }

    inline void uncov_add(uint32_t mid) {
        assert(uncov_pos[mid] < 0);
        uncov_pos[mid] = (int32_t)uncov_list.size();
        uncov_list.push_back(mid);
        total_uncov_w += weight_m[mid];
    }

    inline void uncov_remove(uint32_t mid) {
        int32_t p = uncov_pos[mid];
        assert(p >= 0);
        uint32_t last = uncov_list.back();
        uncov_list[(size_t)p] = last;
        uncov_pos[last] = p;
        uncov_list.pop_back();
        uncov_pos[mid] = -1;
        total_uncov_w -= weight_m[mid];
    }

    inline void weighted_add(uint32_t mid) {
        if (weighted_pos[mid] < 0) {
            weighted_pos[mid] = (int32_t)weighted_list.size();
            weighted_list.push_back(mid);
        }
    }

    inline void weighted_remove(uint32_t mid) {
        int32_t p = weighted_pos[mid];
        if (p >= 0) {
            uint32_t last = weighted_list.back();
            weighted_list[(size_t)p] = last;
            weighted_pos[last] = p;
            weighted_list.pop_back();
            weighted_pos[mid] = -1;
        }
    }

    inline void add_weight_delta(uint32_t mid, int64_t delta) {
        if (delta == 0) return;
        int64_t nw = (int64_t)weight_m[mid] + delta;
        assert(nw >= 1);
        weight_m[mid] = (uint32_t)nw;
        if (nw > 1) weighted_add(mid);
        else weighted_remove(mid);

        uint16_t c = cov_m[mid];
        if (c == 0) {
            total_uncov_w = (uint64_t)((int64_t)total_uncov_w + delta);
            update_U_for_mid(mid, delta);
        } else if (c == 1) {
            int u = owner_xor_m[mid];
            uint64_t inter = block_mask[u] & m_mask[mid];
            if (popcnt64(inter) == T) {
                uint64_t* bt_u = &break_total[(size_t)u * MAX_V];
                while (inter) {
                    int e = ctz64(inter);
                    bt_u[e] = (uint64_t)((int64_t)bt_u[e] + delta);
                    inter &= inter - 1;
                }
            }
        }
    }

    void add_block_at(int bi, const int* blk) {
        assert(block_mask[bi] == 0ULL);
        uint64_t bm = 0ULL;
        int* dst = &blocks[(size_t)bi * MAX_K];
        for (int i = 0; i < K; ++i) {
            dst[i] = blk[i];
            bm |= (1ULL << blk[i]);
        }
        assert(!block_set.contains(bm));
        block_mask[bi] = bm;
        block_set.insert(bm);

        uint64_t* bt_bi = &break_total[(size_t)bi * MAX_V];
        int v_out[MAX_V];
        int n_out = 0;
        for (int e = 0; e < V; ++e) {
            if (!((bm >> e) & 1ULL)) v_out[n_out++] = e;
        }

        // 1) m-subsets fully inside B (|B & M| = T+1 -> NOT fragile in bi)
        int m_vals[MAX_M] = {0};
        for (int ci = 0; ci < n_k_m; ++ci) {
            const int* idx = &comb_k_m[ci * M];
            for (int j = 0; j < M; ++j) m_vals[j] = blk[idx[j]];
            uint32_t mid = rank_sorted(m_vals, M);
            uint16_t c = cov_m[mid];
            uint32_t w = weight_m[mid];
            if (c == 0) {
                uncov_remove(mid);
                update_U_for_m_elems(m_vals, -(int64_t)w);
            } else if (c == 1) {
                int u = owner_xor_m[mid];
                uint64_t inter = block_mask[u] & m_mask[mid];
                if (popcnt64(inter) == T) {
                    uint64_t* bt_u = &break_total[(size_t)u * MAX_V];
                    while (inter) {
                        int e = ctz64(inter);
                        bt_u[e] -= w;
                        inter &= inter - 1;
                    }
                }
            }
            cov_m[mid] = (uint16_t)(c + 1);
            owner_xor_m[mid] ^= (uint16_t)bi;
        }

        // 2) m-subsets M = T_sub u {r} (|B & M| = T -> fragile if 0->1)
        int t_vals[MAX_M] = {0};
        uint32_t pref[MAX_M + 2] = {0}, suff[MAX_M + 2] = {0};
        for (int ci = 0; ci < n_k_t; ++ci) {
            const int* idx = &comb_k_t[ci * T];
            for (int j = 0; j < T; ++j) t_vals[j] = blk[idx[j]];
            pref[0] = 0;
            for (int j = 0; j < T; ++j) pref[j + 1] = pref[j] + C[t_vals[j]][j + 1];
            suff[T] = 0;
            for (int j = T - 1; j >= 0; --j) suff[j] = suff[j + 1] + C[t_vals[j]][j + 2];

            int pos = 0;
            for (int ri = 0; ri < n_out; ++ri) {
                int r = v_out[ri];
                while (pos < T && t_vals[pos] < r) ++pos;
                uint32_t mid = pref[pos] + C[r][pos + 1] + suff[pos];
                uint16_t c = cov_m[mid];
                uint32_t w = weight_m[mid];
                if (c == 0) {
                    uncov_remove(mid);
                    update_U_for_mid(mid, -(int64_t)w);
                    for (int j = 0; j < T; ++j) bt_bi[t_vals[j]] += w;
                } else if (c == 1) {
                    int u = owner_xor_m[mid];
                    uint64_t inter = block_mask[u] & m_mask[mid];
                    if (popcnt64(inter) == T) {
                        uint64_t* bt_u = &break_total[(size_t)u * MAX_V];
                        while (inter) {
                            int e = ctz64(inter);
                            bt_u[e] -= w;
                            inter &= inter - 1;
                        }
                    }
                }
                cov_m[mid] = (uint16_t)(c + 1);
                owner_xor_m[mid] ^= (uint16_t)bi;
            }
        }
    }

    inline uint64_t score_candidate_block(const int* blk) const {
        uint64_t sum_u = 0;
        int vals[MAX_M] = {0};
        for (int ci = 0; ci < n_k_t; ++ci) {
            const int* idx = &comb_k_t[ci * T];
            for (int j = 0; j < T; ++j) vals[j] = blk[idx[j]];
            sum_u += U[rank_sorted(vals, T)];
        }
        uint64_t overlap = 0;
        for (int ci = 0; ci < n_k_m; ++ci) {
            const int* idx = &comb_k_m[ci * M];
            for (int j = 0; j < M; ++j) vals[j] = blk[idx[j]];
            uint32_t mid = rank_sorted(vals, M);
            if (cov_m[mid] == 0) overlap += weight_m[mid];
        }
        return sum_u - (uint64_t)T * overlap;
    }

    void sample_random_block(int* out_blk, uint64_t& out_mask) {
        int perm[MAX_V];
        for (int i = 0; i < V; ++i) perm[i] = i;
        while (true) {
            uint64_t mk = 0;
            for (int i = 0; i < K; ++i) {
                int j = i + (int)rng.next_u32((uint32_t)(V - i));
                std::swap(perm[i], perm[j]);
                out_blk[i] = perm[i];
                mk |= (1ULL << perm[i]);
            }
            if (!block_set.contains(mk)) {
                std::sort(out_blk, out_blk + K);
                out_mask = mk;
                return;
            }
        }
    }

    void init_random_cold_start() {
        int blk[MAX_K];
        for (int bi = 0; bi < B; ++bi) {
            uint64_t mk = 0;
            sample_random_block(blk, mk);
            add_block_at(bi, blk);
        }
    }

    void init_greedy_cold_start() {
        int cand[MAX_K];
        int best_blk[MAX_K];
        for (int bi = 0; bi < B; ++bi) {
            if (uncov_list.empty()) {
                uint64_t mk = 0;
                sample_random_block(best_blk, mk);
                add_block_at(bi, best_blk);
                continue;
            }
            uint64_t best_sc = 0;
            bool has_best = false;
            for (int s = 0; s < greedy_samples; ++s) {
                uint64_t mk = 0;
                sample_random_block(cand, mk);
                uint64_t sc = score_candidate_block(cand);
                if (!has_best || sc > best_sc) {
                    best_sc = sc;
                    has_best = true;
                    std::memcpy(best_blk, cand, sizeof(int) * K);
                }
            }
            add_block_at(bi, best_blk);
        }
    }

    bool init_from_file(const std::string& path, int lns_extra_drop) {
        std::ifstream in(path);
        if (!in) {
            std::cerr << "Cannot open init file: " << path << "\n";
            return false;
        }
        std::vector<std::vector<int>> loaded;
        std::string line;
        int lno = 0;
        while (std::getline(in, line)) {
            ++lno;
            if (lno == 1 && line.size() >= 3 &&
                (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB &&
                (unsigned char)line[2] == 0xBF) {
                line.erase(0, 3);
            }
            size_t pos = line.find_first_not_of(" \t\r\n");
            if (pos == std::string::npos || line[pos] == '#') continue;
            for (char& ch : line) if (ch == ',' || ch == ';' || ch == '\t') ch = ' ';
            std::istringstream iss(line);
            std::vector<int> blk;
            int val;
            while (iss >> val) blk.push_back(val - 1);
            if ((int)blk.size() != K) continue;
            std::sort(blk.begin(), blk.end());
            loaded.push_back(std::move(blk));
        }
        if ((int)loaded.size() < B) {
            std::cerr << "Init file has only " << loaded.size() << " blocks, need >= " << B << "\n";
            return false;
        }

        int n_load = (int)loaded.size();
        std::vector<uint64_t> lmasks(n_load, 0ULL);
        for (int i = 0; i < n_load; ++i) {
            for (int x : loaded[i]) lmasks[i] |= (1ULL << x);
        }
        std::vector<uint8_t> alive(n_load, 1);
        int alive_cnt = n_load;
        int keep_target = std::max(0, B - lns_extra_drop);

        std::vector<uint16_t> lcov(N_m, 0);
        std::vector<uint16_t> lxor(N_m, 0);
        for (uint32_t mid = 0; mid < N_m; ++mid) {
            uint64_t mm = m_mask[mid];
            uint16_t c = 0, xo = 0;
            for (int i = 0; i < n_load; ++i) {
                if (popcnt64(lmasks[i] & mm) >= T) {
                    ++c;
                    xo ^= (uint16_t)i;
                }
            }
            lcov[mid] = c;
            lxor[mid] = xo;
        }

        while (alive_cnt > keep_target) {
            std::vector<uint32_t> uniq(n_load, 0);
            for (uint32_t mid = 0; mid < N_m; ++mid) {
                if (lcov[mid] == 1) ++uniq[lxor[mid]];
            }
            std::vector<std::pair<uint32_t, int>> cands;
            cands.reserve(alive_cnt);
            for (int i = 0; i < n_load; ++i) {
                if (alive[i]) cands.push_back({uniq[i], i});
            }
            std::sort(cands.begin(), cands.end());
            int pool = std::min<int>((int)cands.size(), (alive_cnt == B + 1 && lns_extra_drop == 0) ? 4 : 6);
            int drop_i = cands[rng.next_u32((uint32_t)pool)].second;
            alive[drop_i] = 0;
            --alive_cnt;
            uint64_t dm = lmasks[drop_i];
            for (uint32_t mid = 0; mid < N_m; ++mid) {
                if (popcnt64(dm & m_mask[mid]) >= T) {
                    --lcov[mid];
                    lxor[mid] ^= (uint16_t)drop_i;
                }
            }
        }

        int bi = 0;
        for (int i = 0; i < n_load; ++i) {
            if (alive[i]) add_block_at(bi++, loaded[i].data());
        }
        int cand[MAX_K], best_blk[MAX_K];
        while (bi < B) {
            uint64_t best_sc = 0;
            bool has_best = false;
            for (int s = 0; s < greedy_samples; ++s) {
                uint64_t mk = 0;
                sample_random_block(cand, mk);
                uint64_t sc = score_candidate_block(cand);
                if (!has_best || sc > best_sc) {
                    best_sc = sc;
                    has_best = true;
                    std::memcpy(best_blk, cand, sizeof(int) * K);
                }
            }
            add_block_at(bi++, best_blk);
        }
        return true;
    }

    // Commit exact 1-point swap: in block bi, replace B[x_pos] -> y
    void commit_swap(int bi, int x_pos, int y) {
        ++total_commits;
        int* blk = &blocks[(size_t)bi * MAX_K];
        int x = blk[x_pos];
        uint64_t old_bm = block_mask[bi];
        uint64_t new_bm = (old_bm ^ (1ULL << x)) | (1ULL << y);
        assert(!block_set.contains(new_bm));
        uint64_t* bt_bi = &break_total[(size_t)bi * MAX_V];

        int bx[MAX_K];
        int bx_len = 0;
        for (int i = 0; i < K; ++i) {
            if (i != x_pos) bx[bx_len++] = blk[i];
        }
        uint64_t excl = old_bm | (1ULL << y);
        int v_out[MAX_V];
        int n_out = 0;
        for (int e = 0; e < V; ++e) {
            if (!((excl >> e) & 1ULL)) v_out[n_out++] = e;
        }

        const int tm1 = T - 1;
        int s_vals[MAX_M] = {0};
        int ts_x[MAX_M] = {0}, ts_y[MAX_M] = {0};
        uint32_t pref[MAX_M + 2] = {0}, suff[MAX_M + 2] = {0};

        // Step (i): Lost coverage: M = S u {x, r}, S c Bx, r in V_out
        for (int ci = 0; ci < n_km1_tm1; ++ci) {
            const int* idx = &comb_km1_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = bx[idx[j]];
            int p = 0, ti = 0;
            while (p < tm1 && s_vals[p] < x) ts_x[ti++] = s_vals[p++];
            ts_x[ti++] = x;
            while (p < tm1) ts_x[ti++] = s_vals[p++];

            pref[0] = 0;
            for (int j = 0; j < T; ++j) pref[j + 1] = pref[j] + C[ts_x[j]][j + 1];
            suff[T] = 0;
            for (int j = T - 1; j >= 0; --j) suff[j] = suff[j + 1] + C[ts_x[j]][j + 2];

            int pos = 0;
            for (int ri = 0; ri < n_out; ++ri) {
                int r = v_out[ri];
                while (pos < T && ts_x[pos] < r) ++pos;
                uint32_t mid = pref[pos] + C[r][pos + 1] + suff[pos];
                uint16_t c = cov_m[mid];
                uint32_t w = weight_m[mid];
                cov_m[mid] = (uint16_t)(c - 1);
                owner_xor_m[mid] ^= (uint16_t)bi;
                if (c == 1) {
                    for (int j = 0; j < T; ++j) bt_bi[ts_x[j]] -= w;
                    uncov_add(mid);
                    update_U_for_mid(mid, (int64_t)w);
                } else if (c == 2) {
                    int u = owner_xor_m[mid];
                    uint64_t inter = block_mask[u] & m_mask[mid];
                    if (popcnt64(inter) == T) {
                        uint64_t* bt_u = &break_total[(size_t)u * MAX_V];
                        while (inter) {
                            int e = ctz64(inter);
                            bt_u[e] += w;
                            inter &= inter - 1;
                        }
                    }
                }
            }
        }

        // Step (ii): Gained coverage: M = S u {y, r}, S c Bx, r in V_out
        for (int ci = 0; ci < n_km1_tm1; ++ci) {
            const int* idx = &comb_km1_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = bx[idx[j]];
            int p = 0, ti = 0;
            while (p < tm1 && s_vals[p] < y) ts_y[ti++] = s_vals[p++];
            ts_y[ti++] = y;
            while (p < tm1) ts_y[ti++] = s_vals[p++];

            pref[0] = 0;
            for (int j = 0; j < T; ++j) pref[j + 1] = pref[j] + C[ts_y[j]][j + 1];
            suff[T] = 0;
            for (int j = T - 1; j >= 0; --j) suff[j] = suff[j + 1] + C[ts_y[j]][j + 2];

            int pos = 0;
            for (int ri = 0; ri < n_out; ++ri) {
                int r = v_out[ri];
                while (pos < T && ts_y[pos] < r) ++pos;
                uint32_t mid = pref[pos] + C[r][pos + 1] + suff[pos];
                uint16_t c = cov_m[mid];
                uint32_t w = weight_m[mid];
                if (c == 0) {
                    uncov_remove(mid);
                    update_U_for_mid(mid, -(int64_t)w);
                    for (int j = 0; j < T; ++j) bt_bi[ts_y[j]] += w;
                } else if (c == 1) {
                    int u = owner_xor_m[mid];
                    uint64_t inter = block_mask[u] & m_mask[mid];
                    if (popcnt64(inter) == T) {
                        uint64_t* bt_u = &break_total[(size_t)u * MAX_V];
                        while (inter) {
                            int e = ctz64(inter);
                            bt_u[e] -= w;
                            inter &= inter - 1;
                        }
                    }
                }
                cov_m[mid] = (uint16_t)(c + 1);
                owner_xor_m[mid] ^= (uint16_t)bi;
            }
        }

        // Step (iii): Staying-covered fragility transitions inside bi (cov_m == 1 && owner == bi)
        int t_sub[MAX_M] = {0};
        for (int ci = 0; ci < n_km1_t; ++ci) {
            const int* idx = &comb_km1_t[ci * T];
            for (int j = 0; j < T; ++j) t_sub[j] = bx[idx[j]];

            uint32_t mid_a = rank_insert1(t_sub, T, x);
            if (cov_m[mid_a] == 1 && owner_xor_m[mid_a] == bi) {
                uint32_t w = weight_m[mid_a];
                for (int j = 0; j < T; ++j) bt_bi[t_sub[j]] += w;
            }

            uint32_t mid_b = rank_insert1(t_sub, T, y);
            if (cov_m[mid_b] == 1 && owner_xor_m[mid_b] == bi) {
                uint32_t w = weight_m[mid_b];
                for (int j = 0; j < T; ++j) bt_bi[t_sub[j]] -= w;
            }
        }

        int lo_xy = (x < y) ? x : y;
        int hi_xy = (x < y) ? y : x;
        for (int ci = 0; ci < n_km1_tm1; ++ci) {
            const int* idx = &comb_km1_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = bx[idx[j]];
            uint32_t mid_c = rank_insert2(s_vals, tm1, lo_xy, hi_xy);
            if (cov_m[mid_c] == 1 && owner_xor_m[mid_c] == bi) {
                uint32_t w = weight_m[mid_c];
                bt_bi[x] -= w;
                bt_bi[y] += w;
            }
        }

        // Step (iv): Update block mask, hash set, and sorted element array
        block_set.erase(old_bm);
        block_mask[bi] = new_bm;
        block_set.insert(new_bm);

        int pos = 0, out_i = 0;
        while (pos < K - 1 && bx[pos] < y) blk[out_i++] = bx[pos++];
        blk[out_i++] = y;
        while (pos < K - 1) blk[out_i++] = bx[pos++];

        assert(bt_bi[x] == 0ULL);
    }

    // Bump weights on ALL uncovered subsets when small (RWLS breakout), else sample from uncov_list!
    void bump_weights_on(const uint32_t* mids, int n_mids) {
        ++total_bumps;
        size_t nu = uncov_list.size();
        if (nu == 0) return;
        if (nu <= 64) {
            for (size_t i = 0; i < nu; ++i) {
                add_weight_delta(uncov_list[i], +1);
            }
        } else {
            int bumped = 0;
            for (int i = 0; i < n_mids; ++i) {
                if (cov_m[mids[i]] == 0) {
                    add_weight_delta(mids[i], +1);
                    ++bumped;
                }
            }
            for (int s = bumped; s < 16; ++s) {
                add_weight_delta(uncov_list[rng.next_u32((uint32_t)nu)], +1);
            }
        }
        if (decay_every > 0 && (total_bumps % (uint64_t)decay_every == 0)) {
            decay_weights();
        }
    }

    void decay_weights() {
        ++total_decays;
        for (int i = (int)weighted_list.size() - 1; i >= 0; --i) {
            uint32_t mid = weighted_list[(size_t)i];
            uint32_t old_w = weight_m[mid];
            uint32_t new_w = (old_w + 1u) >> 1;
            int64_t delta = (int64_t)new_w - (int64_t)old_w;
            add_weight_delta(mid, delta);
        }
    }

#ifdef DEBUG_VERIFY_EVERY_STEP
    void verify_move_delta_brute(int bi, int x_pos, int y, int64_t eval_make, int64_t eval_break) const {
        uint64_t old_bm = block_mask[bi];
        int x = blocks[(size_t)bi * MAX_K + x_pos];
        uint64_t new_bm = (old_bm ^ (1ULL << x)) | (1ULL << y);
        int64_t bf_make = 0, bf_break = 0;
        for (uint32_t mid = 0; mid < N_m; ++mid) {
            uint64_t mm = m_mask[mid];
            bool old_c = popcnt64(old_bm & mm) >= T;
            bool new_c = popcnt64(new_bm & mm) >= T;
            if (!old_c && new_c && cov_m[mid] == 0) bf_make += weight_m[mid];
            if (old_c && !new_c && cov_m[mid] == 1) bf_break += weight_m[mid];
        }
        if (eval_make != bf_make || eval_break != bf_break) {
            std::cerr << "MOVE EVAL MISMATCH! make=" << eval_make << " vs bf=" << bf_make
                      << " | break=" << eval_break << " vs bf=" << bf_break << "\n";
            std::abort();
        }
    }

    void verify_state_full(uint64_t step) const {
        assert(block_set.count == (uint32_t)B);
        for (int bi = 0; bi < B; ++bi) {
            uint64_t mk = 0;
            const int* blk = &blocks[(size_t)bi * MAX_K];
            for (int i = 0; i < K; ++i) {
                assert(blk[i] >= 0 && blk[i] < V);
                if (i > 0) assert(blk[i] > blk[i - 1]);
                mk |= (1ULL << blk[i]);
            }
            assert(mk == block_mask[bi]);
            assert(block_set.contains(mk));
        }

        std::vector<uint64_t> U_ref(N_t, 0ULL);
        std::vector<uint64_t> bt_ref((size_t)B * MAX_V, 0ULL);
        size_t uncov_cnt_ref = 0;
        size_t weighted_cnt_ref = 0;
        uint64_t total_uw_ref = 0;

        for (uint32_t mid = 0; mid < N_m; ++mid) {
            uint64_t mm = m_mask[mid];
            uint16_t c = 0, xo = 0;
            for (int bi = 0; bi < B; ++bi) {
                if (popcnt64(block_mask[bi] & mm) >= T) {
                    ++c;
                    xo ^= (uint16_t)bi;
                }
            }
            if (c != cov_m[mid] || xo != owner_xor_m[mid]) {
                std::cerr << "COV/XOR MISMATCH at step=" << step << " mid=" << mid << "\n";
                std::abort();
            }
            uint32_t w = weight_m[mid];
            assert(w >= 1);
            if (w > 1) {
                ++weighted_cnt_ref;
                assert(weighted_pos[mid] >= 0 && weighted_list[(size_t)weighted_pos[mid]] == mid);
            } else {
                assert(weighted_pos[mid] == -1);
            }
            if (c == 0) {
                ++uncov_cnt_ref;
                total_uw_ref += w;
                assert(uncov_pos[mid] >= 0 && uncov_list[(size_t)uncov_pos[mid]] == mid);
                int me[MAX_M], cnt = 0;
                uint64_t tmp = mm;
                while (tmp) { me[cnt++] = ctz64(tmp); tmp &= tmp - 1; }
                for (int skip = 0; skip < M; ++skip) {
                    int ts[MAX_M], ti = 0;
                    for (int j = 0; j < M; ++j) if (j != skip) ts[ti++] = me[j];
                    U_ref[rank_sorted(ts, T)] += w;
                }
            } else {
                assert(uncov_pos[mid] == -1);
                if (c == 1) {
                    uint64_t inter = block_mask[xo] & mm;
                    if (popcnt64(inter) == T) {
                        while (inter) {
                            int e = ctz64(inter);
                            bt_ref[(size_t)xo * MAX_V + e] += w;
                            inter &= inter - 1;
                        }
                    }
                }
            }
        }
        assert(uncov_cnt_ref == uncov_list.size());
        assert(weighted_cnt_ref == weighted_list.size());
        assert(total_uw_ref == total_uncov_w);
        if (U_ref != U) {
            std::cerr << "U[T] MISMATCH at step=" << step << "\n";
            std::abort();
        }
        if (bt_ref != break_total) {
            std::cerr << "BREAK_TOTAL MISMATCH at step=" << step << "\n";
            std::abort();
        }
    }
#endif

    // Single-pass shared evaluator for fixed (bi, y), writing make_all, make_with[0..K-1], save_x[0..K-1]
    inline void eval_pair_shared(
        int bi, int y,
        uint64_t& make_all,
        uint64_t* make_with,
        uint64_t* save_x
    ) const {
        const int* blk = &blocks[(size_t)bi * MAX_K];
        const int tm1 = T - 1;
        int s_vals[MAX_M] = {0};
        int t_vals[MAX_M] = {0};

        // PASS 1: C(K, T-1) subsets S c B -> exact make_w for all x in B
        make_all = 0;
        for (int p = 0; p < K; ++p) make_with[p] = 0;
        for (int ci = 0; ci < n_k_tm1; ++ci) {
            const int* idx = &comb_k_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = blk[idx[j]];
            uint64_t u = U[rank_insert1(s_vals, tm1, y)];
            if (u != 0) {
                make_all += u;
                for (int j = 0; j < tm1; ++j) make_with[idx[j]] += u;
            }
        }

        // PASS 2: C(K, T) subsets T_sub c B -> exact break_w correction for all x in B
        for (int p = 0; p < K; ++p) save_x[p] = 0;
        for (int ci = 0; ci < n_k_t; ++ci) {
            const int* idx = &comb_k_t[ci * T];
            for (int j = 0; j < T; ++j) t_vals[j] = blk[idx[j]];
            uint32_t mrank = rank_insert1(t_vals, T, y);
            if (cov_m[mrank] == 1 && owner_xor_m[mrank] == bi) {
                uint32_t w = weight_m[mrank];
                for (int j = 0; j < T; ++j) save_x[idx[j]] += w;
            }
        }
    }

    // Fast steepest unweighted block-sweep macro descent right after init (drives uncov down 5-10x in <0.2s)
    void run_macro_descent(int max_passes = 25) {
        std::vector<int> order(B);
        for (int i = 0; i < B; ++i) order[i] = i;
        uint64_t make_with[MAX_K], save_x[MAX_K];

        for (int pass = 0; pass < max_passes && !uncov_list.empty(); ++pass) {
            // Shuffle block order
            for (int i = B - 1; i > 0; --i) {
                std::swap(order[i], order[rng.next_u32((uint32_t)(i + 1))]);
            }
            int improved_blocks = 0;
            for (int oi = 0; oi < B && !uncov_list.empty(); ++oi) {
                int bi = order[oi];
                uint64_t bm = block_mask[bi];
                const int* blk = &blocks[(size_t)bi * MAX_K];
                const uint64_t* bt_bi = &break_total[(size_t)bi * MAX_V];

                int best_xp = -1, best_y = -1;
                int64_t best_dw = 0; // strictly < 0 only
#ifdef DEBUG_VERIFY_EVERY_STEP
                int64_t best_mw = 0, best_bw = 0;
#endif
                uint32_t ties = 0;

                for (int y = 0; y < V; ++y) {
                    if ((bm >> y) & 1ULL) continue;
                    uint64_t make_all = 0;
                    eval_pair_shared(bi, y, make_all, make_with, save_x);
                    if (make_all == 0) continue; // cannot improve without making at least 1

                    for (int xp = 0; xp < K; ++xp) {
                        int x = blk[xp];
                        int64_t mw = (int64_t)(make_all - make_with[xp]);
                        if (mw <= 0) continue;
                        int64_t bw = (int64_t)(bt_bi[x] - save_x[xp]);
                        int64_t dw = bw - mw;
                        if (dw < best_dw) {
                            uint64_t new_bm = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(new_bm)) continue;
                            best_dw = dw; best_xp = xp; best_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                            best_mw = mw; best_bw = bw;
#endif
                            ties = 1;
                        } else if (dw == best_dw && dw < 0) {
                            uint64_t new_bm = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(new_bm)) continue;
                            if (rng.next_u32(++ties) == 0) {
                                best_xp = xp; best_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                                best_mw = mw; best_bw = bw;
#endif
                            }
                        }
                    }
                }
                if (best_xp >= 0) {
#ifdef DEBUG_VERIFY_EVERY_STEP
                    verify_move_delta_brute(bi, best_xp, best_y, best_mw, best_bw);
#endif
                    commit_swap(bi, best_xp, best_y);
#ifdef DEBUG_VERIFY_EVERY_STEP
                    verify_state_full(total_commits);
#endif
                    ++improved_blocks;
                }
            }
            if (improved_blocks == 0) break;
        }
    }

    // Fast single-proposal exact evaluator for (bi, x_pos -> y): only C(K-1, T-1) lookups!
    inline void eval_single_move(
        int bi, int x_pos, int y,
        int64_t& out_make, int64_t& out_break
    ) const {
        const int* blk = &blocks[(size_t)bi * MAX_K];
        const int x = blk[x_pos];
        int bx[MAX_K];
        int bx_len = 0;
        for (int i = 0; i < K; ++i) {
            if (i != x_pos) bx[bx_len++] = blk[i];
        }
        const int tm1 = T - 1;
        const int lo_xy = (x < y) ? x : y;
        const int hi_xy = (x < y) ? y : x;
        int s_vals[MAX_M] = {0};
        uint64_t mw = 0;
        uint64_t save = 0;
        for (int ci = 0; ci < n_km1_tm1; ++ci) {
            const int* idx = &comb_km1_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = bx[idx[j]];
            mw += U[rank_insert1(s_vals, tm1, y)];
            uint32_t mrank = rank_insert2(s_vals, tm1, lo_xy, hi_xy);
            if (cov_m[mrank] == 1 && owner_xor_m[mrank] == bi) {
                save += weight_m[mrank];
            }
        }
        out_make = (int64_t)mw;
        out_break = (int64_t)(break_total[(size_t)bi * MAX_V + x] - save);
    }

    // Nurmela-Ostergard true single-neighbor Metropolis SA:
    // Evaluates ONE random move (bi, x -> y) in C(K-1, T-1) ops (~15 ops for k=7,t=3!)
    // Preserves true thermal exploration so blocks can melt out of glassy basins & crystallize.
    bool step_metro() {
        size_t nu = uncov_list.size();
        if (nu == 0) return false;

        int bi = -1, xp = -1, y = -1;
        // Mix: when T is hot, pure random (bi, x, y) melts structure fast;
        // also mix focused uncovered-M random neighbor (50% when nu < 2000, 25% otherwise)
        bool use_focused = (nu <= 500) ? (rng.next_u32(4) != 0) : (rng.next_u32(4) == 0);
        if (use_focused) {
            uint32_t mid = uncov_list[rng.next_u32((uint32_t)nu)];
            uint64_t mm = m_mask[mid];
            // Pick a random starting block and find first block with |B & M| == T - 1
            int start = (int)rng.next_u32((uint32_t)B);
            for (int off = 0; off < B; ++off) {
                int cand_b = start + off;
                if (cand_b >= B) cand_b -= B;
                uint64_t bm = block_mask[cand_b];
                if (popcnt64(bm & mm) == T - 1) {
                    bi = cand_b;
                    // Pick random y in M \ B (2 choices)
                    uint64_t add_c = mm & ~bm;
                    int y0 = ctz64(add_c);
                    add_c &= add_c - 1;
                    int y1 = add_c ? ctz64(add_c) : y0;
                    y = (rng.next_u32(2) == 0) ? y0 : y1;
                    // Pick random x in B \ M
                    const int* blk = &blocks[(size_t)bi * MAX_K];
                    int xps[MAX_K], nx = 0;
                    uint64_t rem_c = bm & ~mm;
                    for (int p = 0; p < K; ++p) {
                        if ((rem_c >> blk[p]) & 1ULL) xps[nx++] = p;
                    }
                    xp = xps[rng.next_u32((uint32_t)nx)];
                    break;
                }
            }
        }
        if (bi < 0) {
            bi = (int)rng.next_u32((uint32_t)B);
            uint64_t bm = block_mask[bi];
            xp = (int)rng.next_u32((uint32_t)K);
            // Pick random y not in B
            do {
                y = (int)rng.next_u32((uint32_t)V);
            } while ((bm >> y) & 1ULL);
        }

        uint64_t bm = block_mask[bi];
        int x = blocks[(size_t)bi * MAX_K + xp];
        uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
        if (block_set.contains(nb)) {
            if (cool_sec <= 0.0) {
                temp_cur *= cool_rate;
                if (temp_cur < temp_end) temp_cur = temp_end;
            }
            return false;
        }

        int64_t mw = 0, bw = 0;
        eval_single_move(bi, xp, y, mw, bw);
        int64_t dw = bw - mw;

        if (cool_sec <= 0.0) {
            temp_cur *= cool_rate;
            if (temp_cur < temp_end) temp_cur = temp_end;
        }

        bool accept = (dw <= 0);
        if (!accept) {
            double prob = std::exp(-(double)dw / temp_cur);
            if (rng.next_f64() < prob) accept = true;
        }
        if (!accept) return false;

#ifdef DEBUG_VERIFY_EVERY_STEP
        verify_move_delta_brute(bi, xp, y, mw, bw);
#endif
        commit_swap(bi, xp, y);
        return true;
    }

    // One search step in SA mode (unweighted, Metropolis rejection avoids uphill destruction!)
    bool step_sa(uint64_t step) {
        size_t nu = uncov_list.size();
        if (nu == 0) return false;

        uint64_t make_with[MAX_K], save_x[MAX_K];

        // 80% Focused uncovered-M neighborhood, 20% random-block full-y sweep (global escape!)
        int best_bi = -1, best_xp = -1, best_y = -1;
        int64_t best_dw = (1LL << 60);
        int64_t best_mw = 0, best_bw = 0;
        uint32_t ties = 0;

        if (rng.next_u32(5) != 0) {
            uint32_t mid = uncov_list[rng.next_u32((uint32_t)nu)];
            uint64_t mm = m_mask[mid];
            for (int bi = 0; bi < B; ++bi) {
                uint64_t bm = block_mask[bi];
                if (popcnt64(bm & mm) != T - 1) continue;
                const int* blk = &blocks[(size_t)bi * MAX_K];
                const uint64_t* bt_bi = &break_total[(size_t)bi * MAX_V];
                uint64_t add_cands = mm & ~bm;
                uint64_t rem_allowed = bm & ~mm;
                while (add_cands) {
                    int y = ctz64(add_cands);
                    add_cands &= add_cands - 1;
                    uint64_t make_all = 0;
                    eval_pair_shared(bi, y, make_all, make_with, save_x);
                    for (int xp = 0; xp < K; ++xp) {
                        int x = blk[xp];
                        if (!((rem_allowed >> x) & 1ULL)) continue;
                        int64_t mw = (int64_t)(make_all - make_with[xp]);
                        int64_t bw = (int64_t)(bt_bi[x] - save_x[xp]);
                        int64_t dw = bw - mw;
                        if (dw < best_dw) {
                            uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(nb)) continue;
                            best_dw = dw; best_bi = bi; best_xp = xp; best_y = y;
                            best_mw = mw; best_bw = bw; ties = 1;
                        } else if (dw == best_dw) {
                            uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(nb)) continue;
                            if (rng.next_u32(++ties) == 0) {
                                best_bi = bi; best_xp = xp; best_y = y;
                                best_mw = mw; best_bw = bw;
                            }
                        }
                    }
                }
            }
        } else {
            int bi = (int)rng.next_u32((uint32_t)B);
            uint64_t bm = block_mask[bi];
            const int* blk = &blocks[(size_t)bi * MAX_K];
            const uint64_t* bt_bi = &break_total[(size_t)bi * MAX_V];
            for (int y = 0; y < V; ++y) {
                if ((bm >> y) & 1ULL) continue;
                uint64_t make_all = 0;
                eval_pair_shared(bi, y, make_all, make_with, save_x);
                for (int xp = 0; xp < K; ++xp) {
                    int x = blk[xp];
                    int64_t mw = (int64_t)(make_all - make_with[xp]);
                    int64_t bw = (int64_t)(bt_bi[x] - save_x[xp]);
                    int64_t dw = bw - mw;
                    if (dw < best_dw) {
                        uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                        if (block_set.contains(nb)) continue;
                        best_dw = dw; best_bi = bi; best_xp = xp; best_y = y;
                        best_mw = mw; best_bw = bw; ties = 1;
                    } else if (dw == best_dw) {
                        uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                        if (block_set.contains(nb)) continue;
                        if (rng.next_u32(++ties) == 0) {
                            best_bi = bi; best_xp = xp; best_y = y;
                            best_mw = mw; best_bw = bw;
                        }
                    }
                }
            }
        }

        // Cool temperature every step
        temp_cur *= cool_rate;
        if (temp_cur < temp_end) temp_cur = temp_end;

        if (best_bi < 0) return false;

        bool accept = (best_dw <= 0);
        if (!accept) {
            double prob = std::exp(-(double)best_dw / temp_cur);
            if (rng.next_f64() < prob) accept = true;
        }
        if (!accept) return false;

#ifdef DEBUG_VERIFY_EVERY_STEP
        verify_move_delta_brute(best_bi, best_xp, best_y, best_mw, best_bw);
#endif
        int removed_x = blocks[(size_t)best_bi * MAX_K + best_xp];
        commit_swap(best_bi, best_xp, best_y);
        tabu_until[(size_t)best_bi * V + removed_x] = step + (uint64_t)tabu_tenure;
        return true;
    }

    // One search step in gentle multi-M WLSM Tabu mode
    bool step_wlsm(uint64_t step, int& sideways_streak) {
        size_t nu = uncov_list.size();
        if (nu == 0) return false;

        int n_batch = (nu > 20) ? batch_m : 1;
        if (n_batch > 8) n_batch = 8;
        uint32_t batch_mids[8];
        for (int i = 0; i < n_batch; ++i) {
            uint32_t mid = uncov_list[rng.next_u32((uint32_t)nu)];
            if (i == 0 && nu > 1 && rng.next_u32(4) == 0) {
                uint32_t best_w = weight_m[mid];
                for (int s = 0; s < 7; ++s) {
                    uint32_t c = uncov_list[rng.next_u32((uint32_t)nu)];
                    if (weight_m[c] > best_w) { best_w = weight_m[c]; mid = c; }
                }
            }
            batch_mids[i] = mid;
        }

        int best_bi = -1, best_xp = -1, best_y = -1;
        int64_t best_dw = (1LL << 60);
        int64_t best_mw = 0, best_bw = 0;
        uint32_t best_ties = 0;

        int tb_bi = -1, tb_xp = -1, tb_y = -1;
        int64_t tb_dw = (1LL << 60);
        int64_t tb_mw = 0, tb_bw = 0;
        uint32_t tb_ties = 0;

        uint64_t make_with[MAX_K], save_x[MAX_K];

        for (int m_i = 0; m_i < n_batch; ++m_i) {
            uint64_t mm = m_mask[batch_mids[m_i]];
            for (int bi = 0; bi < B; ++bi) {
                uint64_t bm = block_mask[bi];
                if (popcnt64(bm & mm) != T - 1) continue;
                const int* blk = &blocks[(size_t)bi * MAX_K];
                const uint64_t* bt_bi = &break_total[(size_t)bi * MAX_V];
                const uint64_t* tabu_bi = &tabu_until[(size_t)bi * V];

                uint64_t add_cands = mm & ~bm;
                uint64_t rem_allowed = bm & ~mm;
                while (add_cands) {
                    int y = ctz64(add_cands);
                    add_cands &= add_cands - 1;
                    uint64_t make_all = 0;
                    eval_pair_shared(bi, y, make_all, make_with, save_x);
                    bool y_tabu = (tabu_bi[y] > step);
                    for (int xp = 0; xp < K; ++xp) {
                        int x = blk[xp];
                        if (!((rem_allowed >> x) & 1ULL)) continue;
                        int64_t mw = (int64_t)(make_all - make_with[xp]);
                        int64_t bw = (int64_t)(bt_bi[x] - save_x[xp]);
                        int64_t dw = bw - mw;
                        bool is_tabu = y_tabu && !(bw == 0 && mw > 0);
                        if (!is_tabu) {
                            if (dw < best_dw) {
                                uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                                if (block_set.contains(nb)) continue;
                                best_dw = dw; best_bi = bi; best_xp = xp; best_y = y;
                                best_mw = mw; best_bw = bw; best_ties = 1;
                            } else if (dw == best_dw) {
                                uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                                if (block_set.contains(nb)) continue;
                                if (rng.next_u32(++best_ties) == 0) {
                                    best_bi = bi; best_xp = xp; best_y = y;
                                    best_mw = mw; best_bw = bw;
                                }
                            }
                        } else {
                            if (dw < tb_dw) {
                                uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                                if (block_set.contains(nb)) continue;
                                tb_dw = dw; tb_bi = bi; tb_xp = xp; tb_y = y;
                                tb_mw = mw; tb_bw = bw; tb_ties = 1;
                            } else if (dw == tb_dw) {
                                uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                                if (block_set.contains(nb)) continue;
                                if (rng.next_u32(++tb_ties) == 0) {
                                    tb_bi = bi; tb_xp = xp; tb_y = y;
                                    tb_mw = mw; tb_bw = bw;
                                }
                            }
                        }
                    }
                }
            }
            // Early exit batch as soon as we find a strictly improving move!
            if (best_dw < 0) break;
        }

        if (best_bi < 0 && tb_bi >= 0) {
            best_bi = tb_bi; best_xp = tb_xp; best_y = tb_y;
            best_dw = tb_dw; best_mw = tb_mw; best_bw = tb_bw;
        }

        if (best_bi < 0) {
            bump_weights_on(batch_mids, n_batch);
            return false;
        }

#ifdef DEBUG_VERIFY_EVERY_STEP
        verify_move_delta_brute(best_bi, best_xp, best_y, best_mw, best_bw);
#endif
        int removed_x = blocks[(size_t)best_bi * MAX_K + best_xp];
        commit_swap(best_bi, best_xp, best_y);
        tabu_until[(size_t)best_bi * V + removed_x] = step + (uint64_t)tabu_tenure + rng.next_u32(3);

        if (best_dw > 0) {
            bump_weights_on(batch_mids, n_batch);
            sideways_streak = 0;
        } else if (best_dw == 0) {
            if (++sideways_streak >= sideways_limit) {
                bump_weights_on(batch_mids, n_batch);
                sideways_streak = 0;
            }
        } else {
            sideways_streak = 0;
        }
        return true;
    }

    bool save_solution_1based(const std::string& path) const {
        std::ofstream out(path);
        if (!out) return false;
        std::vector<int> order(B);
        for (int i = 0; i < B; ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            const int* ba = &blocks[(size_t)a * MAX_K];
            const int* bb = &blocks[(size_t)b * MAX_K];
            for (int j = 0; j < K; ++j) {
                if (ba[j] != bb[j]) return ba[j] < bb[j];
            }
            return false;
        });
        for (int bi : order) {
            const int* blk = &blocks[(size_t)bi * MAX_K];
            for (int j = 0; j < K; ++j) {
                if (j > 0) out << ' ';
                out << (blk[j] + 1);
            }
            out << '\n';
        }
        return out.good();
    }
};

int main(int argc, char** argv) {
    if (argc < 6) {
        std::cerr << "Usage: cover_vktm <v> <k> <t> <m> <b> [options]\n"
                  << "Options:\n"
                  << "  --mode sa|wlsm|hybrid|metro  Search mode (default hybrid)\n"
                  << "  --rand-init                  Pure random initial blocks (skip greedy)\n"
                  << "  --seed N               PRNG seed (default 1)\n"
                  << "  --time SEC             Max wall seconds (default 60)\n"
                  << "  --max-steps N          Max search steps (default 0 = unlimited)\n"
                  << "  --tenure N             Tabu tenure (default 10)\n"
                  << "  --decay N              Decay weights every N bumps (default 150)\n"
                  << "  --batch N              Uncovered-M batch size in WLSM (default 4)\n"
                  << "  --temp-start F         SA initial temperature (default 4.0)\n"
                  << "  --temp-end F           SA min temperature (default 0.20)\n"
                  << "  --cool F               SA cooling factor per step (default 0.999985)\n"
                  << "  --cool-sec SEC         Time-based exponential cooling cycle in seconds (0=per-step)\n"
                  << "  --reheat N             SA reheat patience steps (default 80000)\n"
                  << "  --switch-u N           Hybrid SA->WLSM switch threshold (default 80)\n"
                  << "  --greedy N             Greedy candidate samples per block (default 128)\n"
                  << "  --no-macro             Skip initial block-sweep macro descent\n"
                  << "  --init FILE            Warm-start 1-based .txt cover\n"
                  << "  --lns-drop N           Extra blocks dropped & refilled on warm start (default 0)\n"
                  << "  --out FILE             Output 1-based .txt solution on success\n"
                  << "  --report-sec SEC       Progress log interval in seconds (default 5)\n";
        return 2;
    }

    int v = std::atoi(argv[1]);
    int k = std::atoi(argv[2]);
    int t = std::atoi(argv[3]);
    int m = std::atoi(argv[4]);
    int b = std::atoi(argv[5]);

    uint64_t seed = 1;
    double max_time = 60.0;
    uint64_t max_steps = 0;
    SearchMode mode = MODE_HYBRID;
    std::string mode_str = "hybrid";
    int tenure = 10;
    int decay = 150;
    int batch_m = 4;
    double temp_start = 4.0;
    double temp_end = 0.20;
    double cool_rate = 0.999985;
    double cool_sec = 0.0;
    uint64_t reheat_patience = 80000;
    int switch_u = 80;
    int greedy = 128;
    bool do_macro = true;
    bool rand_init = false;
    int lns_drop = 0;
    double report_sec = 5.0;
    std::string init_path;
    std::string out_path;

    for (int i = 6; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--mode" && i + 1 < argc) {
            mode_str = argv[++i];
            if (mode_str == "sa") mode = MODE_SA;
            else if (mode_str == "wlsm") mode = MODE_WLSM;
            else if (mode_str == "hybrid") mode = MODE_HYBRID;
            else if (mode_str == "metro") mode = MODE_METRO;
            else { std::cerr << "Invalid --mode: " << mode_str << "\n"; return 2; }
        }
        else if (a == "--rand-init") rand_init = true;
        else if (a == "--seed" && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--time" && i + 1 < argc) max_time = std::atof(argv[++i]);
        else if (a == "--max-steps" && i + 1 < argc) max_steps = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--tenure" && i + 1 < argc) tenure = std::atoi(argv[++i]);
        else if (a == "--decay" && i + 1 < argc) decay = std::atoi(argv[++i]);
        else if (a == "--batch" && i + 1 < argc) batch_m = std::atoi(argv[++i]);
        else if (a == "--temp-start" && i + 1 < argc) temp_start = std::atof(argv[++i]);
        else if (a == "--temp-end" && i + 1 < argc) temp_end = std::atof(argv[++i]);
        else if (a == "--cool" && i + 1 < argc) cool_rate = std::atof(argv[++i]);
        else if (a == "--cool-sec" && i + 1 < argc) cool_sec = std::atof(argv[++i]);
        else if (a == "--reheat" && i + 1 < argc) reheat_patience = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--switch-u" && i + 1 < argc) switch_u = std::atoi(argv[++i]);
        else if (a == "--greedy" && i + 1 < argc) greedy = std::atoi(argv[++i]);
        else if (a == "--no-macro") do_macro = false;
        else if (a == "--init" && i + 1 < argc) init_path = argv[++i];
        else if (a == "--lns-drop" && i + 1 < argc) lns_drop = std::atoi(argv[++i]);
        else if (a == "--out" && i + 1 < argc) out_path = argv[++i];
        else if (a == "--report-sec" && i + 1 < argc) report_sec = std::atof(argv[++i]);
        else {
            std::cerr << "Unknown option: " << a << "\n";
            return 2;
        }
    }

    auto t_start = std::chrono::steady_clock::now();
    Solver solver(v, k, t, m, b, seed);
    solver.mode = mode;
    solver.tabu_tenure = tenure;
    solver.decay_every = decay;
    solver.batch_m = batch_m;
    solver.temp_start = temp_start;
    solver.temp_end = temp_end;
    solver.temp_cur = temp_start;
    solver.cool_rate = cool_rate;
    solver.cool_sec = cool_sec;
    solver.reheat_patience = reheat_patience;
    solver.wlsm_switch_uncov = switch_u;
    solver.greedy_samples = greedy;
    solver.do_macro_descent = do_macro;
    solver.wlsm_active = (mode == MODE_WLSM);

    if (!init_path.empty()) {
        if (!solver.init_from_file(init_path, lns_drop)) return 2;
    } else if (rand_init) {
        solver.init_random_cold_start();
    } else {
        solver.init_greedy_cold_start();
    }

    size_t greedy_uncov = solver.uncov_list.size();
#ifdef DEBUG_VERIFY_EVERY_STEP
    solver.verify_state_full(0);
#endif
    if (solver.do_macro_descent && greedy_uncov > 0) {
        solver.run_macro_descent(25);
    }

    auto t_init = std::chrono::steady_clock::now();
    double init_sec = std::chrono::duration<double>(t_init - t_start).count();
    size_t min_uncov = solver.uncov_list.size();

    std::printf("[INIT] C(%d,%d,%d,%d) b=%d mode=%s seed=%llu N_m=%u N_t=%u greedy_u=%zu macro_u=%zu init_time=%.3fs\n",
                v, k, t, m, b, mode_str.c_str(), (unsigned long long)seed,
                solver.N_m, solver.N_t, greedy_uncov, min_uncov, init_sec);
    std::fflush(stdout);

    if (min_uncov == 0) {
        if (!out_path.empty()) solver.save_solution_1based(out_path);
        std::printf("[SOLVED] C(%d,%d,%d,%d) b=%d mode=%s seed=%llu steps=0 commits=%llu time=%.3fs\n",
                    v, k, t, m, b, mode_str.c_str(), (unsigned long long)seed,
                    (unsigned long long)solver.total_commits, init_sec);
        return 0;
    }

    uint64_t step = 0;
    uint64_t last_improve_step = 0;
    int sideways_streak = 0;
    auto t_search0 = std::chrono::steady_clock::now();
    auto t_last_report = t_search0;

    while (true) {
        if (max_steps > 0 && step >= max_steps) break;
        if ((step & 1023ULL) == 0ULL && step > 0) {
            auto now = std::chrono::steady_clock::now();
            double elapsed = std::chrono::duration<double>(now - t_start).count();
            if (solver.cool_sec > 0.0 && solver.mode == MODE_METRO) {
                double s_el = std::chrono::duration<double>(now - t_search0).count();
                double frac = std::fmod(s_el, solver.cool_sec) / solver.cool_sec;
                solver.temp_cur = solver.temp_start * std::pow(solver.temp_end / solver.temp_start, frac);
            }
            if (max_time > 0.0 && elapsed >= max_time) break;
            if (report_sec > 0.0 && std::chrono::duration<double>(now - t_last_report).count() >= report_sec) {
                double s_sec = std::chrono::duration<double>(now - t_search0).count();
                double rate = (s_sec > 1e-6) ? ((double)step / s_sec) : 0.0;
                std::printf("[PROG] mode=%s seed=%llu step=%llu commits=%llu uncov=%zu min_uncov=%zu T=%.3f wlist=%zu bumps=%llu decays=%llu rate=%.0f/s t=%.1fs\n",
                            solver.wlsm_active ? "wlsm" : "sa",
                            (unsigned long long)seed, (unsigned long long)step,
                            (unsigned long long)solver.total_commits,
                            solver.uncov_list.size(), min_uncov, solver.temp_cur,
                            solver.weighted_list.size(),
                            (unsigned long long)solver.total_bumps,
                            (unsigned long long)solver.total_decays,
                            rate, elapsed);
                std::fflush(stdout);
                t_last_report = now;
            }
        }

        ++step;
        if (solver.mode == MODE_HYBRID && !solver.wlsm_active) {
            if ((int)solver.uncov_list.size() <= solver.wlsm_switch_uncov ||
                (step - last_improve_step >= solver.reheat_patience * 2)) {
                solver.wlsm_active = true;
            }
        }

        if (solver.mode == MODE_METRO) {
            if (!solver.wlsm_active && solver.wlsm_switch_uncov > 0 &&
                (int)solver.uncov_list.size() <= solver.wlsm_switch_uncov) {
                solver.wlsm_active = true;
            }
            if (solver.wlsm_active) {
                solver.step_wlsm(step, sideways_streak);
                // Return to metro if WLSM drifts far back up
                if ((int)solver.uncov_list.size() > solver.wlsm_switch_uncov * 3 + 30) {
                    solver.wlsm_active = false;
                }
            } else {
                solver.step_metro();
                if (solver.cool_sec <= 0.0 && step - last_improve_step >= solver.reheat_patience) {
                    solver.temp_cur = solver.temp_start * 0.7;
                    last_improve_step = step;
                    ++solver.total_reheats;
                }
            }
        } else if (solver.wlsm_active) {
            solver.step_wlsm(step, sideways_streak);
        } else {
            solver.step_sa(step);
            if (step - last_improve_step >= solver.reheat_patience) {
                solver.temp_cur = solver.temp_start * 0.7;
                last_improve_step = step;
                ++solver.total_reheats;
            }
        }

#ifdef DEBUG_VERIFY_EVERY_STEP
        solver.verify_state_full(step);
#endif

        size_t cur_u = solver.uncov_list.size();
        if (cur_u < min_uncov) {
            min_uncov = cur_u;
            last_improve_step = step;
            if (cur_u == 0) {
                auto now = std::chrono::steady_clock::now();
                double elapsed = std::chrono::duration<double>(now - t_start).count();
                double s_sec = std::chrono::duration<double>(now - t_search0).count();
                double rate = (s_sec > 1e-6) ? ((double)step / s_sec) : 0.0;
                if (!out_path.empty()) {
                    if (!solver.save_solution_1based(out_path)) {
                        std::cerr << "ERROR: Failed to save solution to " << out_path << "\n";
                        return 3;
                    }
                }
                std::printf("[SOLVED] C(%d,%d,%d,%d) b=%d mode=%s seed=%llu steps=%llu commits=%llu bumps=%llu decays=%llu rate=%.0f/s time=%.3fs\n",
                            v, k, t, m, b, mode_str.c_str(), (unsigned long long)seed,
                            (unsigned long long)step, (unsigned long long)solver.total_commits,
                            (unsigned long long)solver.total_bumps,
                            (unsigned long long)solver.total_decays,
                            rate, elapsed);
                std::fflush(stdout);
                return 0;
            }
        }
    }

    auto t_end = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(t_end - t_start).count();
    double s_sec = std::chrono::duration<double>(t_end - t_search0).count();
    double rate = (s_sec > 1e-6) ? ((double)step / s_sec) : 0.0;
    std::printf("[STOP] C(%d,%d,%d,%d) b=%d mode=%s seed=%llu steps=%llu commits=%llu min_uncov=%zu cur_uncov=%zu wlist=%zu bumps=%llu decays=%llu reheats=%llu rate=%.0f/s time=%.3fs\n",
                v, k, t, m, b, mode_str.c_str(), (unsigned long long)seed,
                (unsigned long long)step, (unsigned long long)solver.total_commits,
                min_uncov, solver.uncov_list.size(),
                solver.weighted_list.size(),
                (unsigned long long)solver.total_bumps,
                (unsigned long long)solver.total_decays,
                (unsigned long long)solver.total_reheats,
                rate, elapsed);
    std::fflush(stdout);
    return 1;
}
