// High-speed exact incremental local search for plain covering designs C(v,k,t), v <= 64, t <= 8, k <= 24.
// Core features:
//  1) Exact incremental state: cov_t[N_t], owner_xor[N_t], weight_t[N_t], block_break[B][V], block_unique_cnt[B].
//  2) Single-pass shared evaluation for fixed (B, y):
//       1 pass over C(k, t-1) subsets S c B -> exact make_w for all x in B simultaneously,
//       paired with O(1) block_break[B][x] maintained via owner_xor.
//  3) Zero-drift dynamic clause weighting + smooth weight decay via dense weighted_list (w > 1),
//     synchronously updating block_break[owner][e] and total_uncov_w.
//  4) Fast flat open-addressing MaskHashSet for duplicate-block interception before move selection/commit.
//  5) Anti-homogenization warm-start (--init seed.txt):
//       --drop-mode topk|prob  : diverse probabilistic or top-K min-unique block dropping;
//       --lns-drop D           : drop (n_load - B + D) blocks and refill D blocks via 128-sample greedy.
//  6) Modes: wlsm (default SOTA for plain C(v,k,t)), sa, metro (time-cooled SA -> WLSM endgame).
//  7) Full per-step brute-force invariant check under -DDEBUG_VERIFY_EVERY_STEP.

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
    static inline uint64_t rotl(const uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
    inline uint64_t next_u64() {
        const uint64_t res = rotl(s[1] * 5, 7) * 9;
        const uint64_t t = s[1] << 17;
        s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3];
        s[2] ^= t; s[3] = rotl(s[3], 45);
        return res;
    }
    inline uint32_t next_u32(uint32_t bound) {
        return (uint32_t)(((__uint128_t)next_u64() * bound) >> 64);
    }
    inline double next_f64() {
        return (double)(next_u64() >> 11) * (1.0 / 9007199254740992.0);
    }
};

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
            if (((cur - ideal) & mask_sz) >= ((cur - hole) & mask_sz)) {
                table[hole] = table[cur];
                hole = cur;
            }
            cur = (cur + 1) & mask_sz;
        }
        table[hole] = 0ULL;
    }
};

enum SearchMode {
    MODE_WLSM = 0,
    MODE_SA = 1,
    MODE_METRO = 2
};

enum DropMode {
    DROP_TOPK = 0,
    DROP_PROB = 1
};

struct VktSolver {
    static constexpr int MAX_V = 64;
    static constexpr int MAX_K = 24;
    static constexpr int MAX_T = 8;

    int V, K, T, B;
    uint32_t N_t = 0;
    uint32_t C[MAX_V + 1][MAX_T + 3];

    // Precomputed combination index tables
    std::vector<int> comb_k_tm1;   int n_k_tm1 = 0;
    std::vector<int> comb_k_t;     int n_k_t = 0;
    std::vector<int> comb_km1_tm1; int n_km1_tm1 = 0;

    // t-subset state
    std::vector<uint64_t> t_mask;
    std::vector<uint16_t> cov_t;
    std::vector<uint16_t> owner_xor;
    std::vector<uint32_t> weight_t;

    // Dense uncovered list (cov_t == 0)
    std::vector<uint32_t> uncov_list;
    std::vector<int32_t> uncov_pos;
    uint64_t total_uncov_w = 0;

    // Dense weighted list (weight_t > 1)
    std::vector<uint32_t> weighted_list;
    std::vector<int32_t> weighted_pos;

    // Block state
    std::vector<uint64_t> block_mask;
    std::vector<int> blocks;             // B * MAX_K (sorted per block)
    std::vector<uint64_t> block_break;   // B * MAX_V
    std::vector<uint32_t> block_unique_cnt;
    MaskHashSet block_set;

    // Tabu state: tabu_until[bi * V + elem]
    std::vector<uint64_t> tabu_until;

    // Config & stats
    Rng rng;
    SearchMode mode = MODE_WLSM;
    int tabu_tenure = 10;
    int decay_every = 150;
    int sideways_limit = 5;
    int batch_t = 2;
    bool bump_every = false; // RWLS breakout: bump uncovered subsets after EVERY move when nu <= 128
    int greedy_samples = 128;
    double temp_start = 4.0;
    double temp_end = 0.15;
    double temp_cur = 4.0;
    double cool_rate = 0.999985;
    double cool_sec = 0.0;
    uint64_t reheat_patience = 80000;
    int wlsm_switch_uncov = 60;
    bool wlsm_active = true;

    uint64_t total_bumps = 0;
    uint64_t total_decays = 0;
    uint64_t total_commits = 0;
    uint64_t total_reheats = 0;

    VktSolver(int v, int k, int t, int b, uint64_t seed)
        : V(v), K(k), T(t), B(b), rng(seed) {
        if (V < 4 || V > MAX_V || K < 3 || K > MAX_K || T < 2 || T >= K || T > MAX_T) {
            std::cerr << "Unsupported parameters for cover_vkt: v=" << V
                      << " k=" << K << " t=" << T << " (requires v<=64, k<=24, t<=8)\n";
            std::exit(2);
        }
        std::memset(C, 0, sizeof(C));
        for (int n = 0; n <= V; ++n) {
            C[n][0] = 1;
            for (int r = 1; r <= T + 2 && r <= n; ++r) {
                C[n][r] = C[n - 1][r - 1] + C[n - 1][r];
            }
        }
        N_t = C[V][T];

        build_comb_table(K, T - 1, comb_k_tm1, n_k_tm1);
        build_comb_table(K, T,     comb_k_t,   n_k_t);
        build_comb_table(K - 1, T - 1, comb_km1_tm1, n_km1_tm1);

        t_mask.resize(N_t);
        build_t_masks();

        cov_t.assign(N_t, 0);
        owner_xor.assign(N_t, 0);
        weight_t.assign(N_t, 1);

        uncov_list.resize(N_t);
        uncov_pos.resize(N_t);
        for (uint32_t i = 0; i < N_t; ++i) {
            uncov_list[i] = i;
            uncov_pos[i] = (int32_t)i;
        }
        total_uncov_w = N_t;

        weighted_list.clear();
        weighted_list.reserve(std::min<uint32_t>(N_t, 65536u));
        weighted_pos.assign(N_t, -1);

        block_mask.assign(B, 0ULL);
        blocks.assign((size_t)B * MAX_K, 0);
        block_break.assign((size_t)B * MAX_V, 0ULL);
        block_unique_cnt.assign(B, 0u);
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

    void build_t_masks() {
        int a[MAX_T];
        for (int i = 0; i < T; ++i) a[i] = i;
        while (true) {
            uint32_t rk = 0;
            uint64_t mk = 0;
            for (int i = 0; i < T; ++i) {
                rk += C[a[i]][i + 1];
                mk |= (1ULL << a[i]);
            }
            t_mask[rk] = mk;
            int p = T - 1;
            while (p >= 0 && a[p] == V - T + p) --p;
            if (p < 0) break;
            ++a[p];
            for (int j = p + 1; j < T; ++j) a[j] = a[j - 1] + 1;
        }
    }

    inline uint32_t rank_sorted(const int* s, int len) const {
        uint32_t r = 0;
        for (int i = 0; i < len && i < MAX_T; ++i) r += C[s[i]][i + 1];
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

    inline void uncov_add(uint32_t tid) {
        assert(uncov_pos[tid] < 0);
        uncov_pos[tid] = (int32_t)uncov_list.size();
        uncov_list.push_back(tid);
        total_uncov_w += weight_t[tid];
    }

    inline void uncov_remove(uint32_t tid) {
        int32_t p = uncov_pos[tid];
        assert(p >= 0);
        uint32_t last = uncov_list.back();
        uncov_list[(size_t)p] = last;
        uncov_pos[last] = p;
        uncov_list.pop_back();
        uncov_pos[tid] = -1;
        total_uncov_w -= weight_t[tid];
    }

    inline void weighted_add(uint32_t tid) {
        if (weighted_pos[tid] < 0) {
            weighted_pos[tid] = (int32_t)weighted_list.size();
            weighted_list.push_back(tid);
        }
    }

    inline void weighted_remove(uint32_t tid) {
        int32_t p = weighted_pos[tid];
        if (p >= 0) {
            uint32_t last = weighted_list.back();
            weighted_list[(size_t)p] = last;
            weighted_pos[last] = p;
            weighted_list.pop_back();
            weighted_pos[tid] = -1;
        }
    }

    // Zero-drift weight update: keeps weighted_list, total_uncov_w, and block_break[owner][e] synchronized
    inline void add_weight_delta(uint32_t tid, int64_t delta) {
        if (delta == 0) return;
        int64_t nw = (int64_t)weight_t[tid] + delta;
        assert(nw >= 1);
        weight_t[tid] = (uint32_t)nw;
        if (nw > 1) weighted_add(tid);
        else weighted_remove(tid);

        uint16_t c = cov_t[tid];
        if (c == 0) {
            total_uncov_w = (uint64_t)((int64_t)total_uncov_w + delta);
        } else if (c == 1) {
            int u = owner_xor[tid];
            uint64_t* bb_u = &block_break[(size_t)u * MAX_V];
            uint64_t mk = t_mask[tid];
            while (mk) {
                int e = ctz64(mk);
                bb_u[e] = (uint64_t)((int64_t)bb_u[e] + delta);
                mk &= mk - 1;
            }
        }
    }

    inline void add_t_subset(int bi, uint32_t tid, const int* elems) {
        uint16_t c = cov_t[tid];
        uint32_t w = weight_t[tid];
        if (c == 0) {
            uncov_remove(tid);
            block_unique_cnt[bi] += 1u;
            uint64_t* bb = &block_break[(size_t)bi * MAX_V];
            for (int j = 0; j < T; ++j) bb[elems[j]] += w;
        } else if (c == 1) {
            int u = owner_xor[tid];
            block_unique_cnt[u] -= 1u;
            uint64_t* bb_u = &block_break[(size_t)u * MAX_V];
            for (int j = 0; j < T; ++j) bb_u[elems[j]] -= w;
        }
        cov_t[tid] = (uint16_t)(c + 1);
        owner_xor[tid] ^= (uint16_t)bi;
    }

    inline void remove_t_subset(int bi, uint32_t tid, const int* elems) {
        uint16_t c = cov_t[tid];
        uint32_t w = weight_t[tid];
        cov_t[tid] = (uint16_t)(c - 1);
        owner_xor[tid] ^= (uint16_t)bi;
        if (c == 1) {
            block_unique_cnt[bi] -= 1u;
            uint64_t* bb = &block_break[(size_t)bi * MAX_V];
            for (int j = 0; j < T; ++j) bb[elems[j]] -= w;
            uncov_add(tid);
        } else if (c == 2) {
            int u = owner_xor[tid];
            block_unique_cnt[u] += 1u;
            uint64_t* bb_u = &block_break[(size_t)u * MAX_V];
            for (int j = 0; j < T; ++j) bb_u[elems[j]] += w;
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

        int vals[MAX_T] = {0};
        for (int ci = 0; ci < n_k_t; ++ci) {
            const int* idx = &comb_k_t[ci * T];
            for (int j = 0; j < T; ++j) vals[j] = blk[idx[j]];
            uint32_t tid = rank_sorted(vals, T);
            add_t_subset(bi, tid, vals);
        }
    }

    inline uint64_t score_candidate_block(const int* blk) const {
        uint64_t sc = 0;
        int vals[MAX_T] = {0};
        for (int ci = 0; ci < n_k_t; ++ci) {
            const int* idx = &comb_k_t[ci * T];
            for (int j = 0; j < T; ++j) vals[j] = blk[idx[j]];
            uint32_t tid = rank_sorted(vals, T);
            if (cov_t[tid] == 0) sc += weight_t[tid];
        }
        return sc;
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

    // Seed candidate block around a random uncovered t-subset when uncov is small, else random
    void sample_guided_block(int* out_blk, uint64_t& out_mask) {
        if (!uncov_list.empty() && rng.next_u32(2) == 0) {
            uint32_t tid = uncov_list[rng.next_u32((uint32_t)uncov_list.size())];
            uint64_t seed_mk = t_mask[tid];
            int rem[MAX_V], nrem = 0;
            int cnt = 0;
            for (int e = 0; e < V; ++e) {
                if ((seed_mk >> e) & 1ULL) out_blk[cnt++] = e;
                else rem[nrem++] = e;
            }
            for (int tries = 0; tries < 8; ++tries) {
                uint64_t mk = seed_mk;
                int cur = cnt;
                for (int i = 0; i < K - T; ++i) {
                    int j = i + (int)rng.next_u32((uint32_t)(nrem - i));
                    std::swap(rem[i], rem[j]);
                    out_blk[cur++] = rem[i];
                    mk |= (1ULL << rem[i]);
                }
                if (!block_set.contains(mk)) {
                    std::sort(out_blk, out_blk + K);
                    out_mask = mk;
                    return;
                }
            }
        }
        sample_random_block(out_blk, out_mask);
    }

    void refill_block_greedy(int bi) {
        int cand[MAX_K], best_blk[MAX_K];
        if (uncov_list.empty()) {
            uint64_t mk = 0;
            sample_random_block(best_blk, mk);
            add_block_at(bi, best_blk);
            return;
        }
        uint64_t best_sc = 0;
        bool has_best = false;
        for (int s = 0; s < greedy_samples; ++s) {
            uint64_t mk = 0;
            sample_guided_block(cand, mk);
            uint64_t sc = score_candidate_block(cand);
            if (!has_best || sc > best_sc) {
                best_sc = sc;
                has_best = true;
                std::memcpy(best_blk, cand, sizeof(int) * K);
            }
        }
        add_block_at(bi, best_blk);
    }

    void init_greedy_cold_start() {
        for (int bi = 0; bi < B; ++bi) refill_block_greedy(bi);
    }

    // Anti-homogenization warm start from 1-based .txt cover:
    //   1) Computes exact block_unique_cnt over loaded blocks.
    //   2) Iteratively drops (n_load - B + lns_extra_drop) blocks using diverse top-K or inverse-unique prob sampling.
    //   3) Refills lns_extra_drop blocks via 128-sample guided greedy.
    bool init_from_file(const std::string& path, int lns_extra_drop, DropMode drop_mode, int drop_pool, double drop_alpha) {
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
        int n_load = (int)loaded.size();
        if (n_load < B) {
            std::cerr << "Init file has only " << n_load << " blocks, need >= " << B << "\n";
            return false;
        }

        // Exact unique-coverage tracking across loaded blocks (O(n_load * C(K,T)))
        std::vector<uint16_t> lcov(N_t, 0);
        std::vector<uint16_t> lxor(N_t, 0);
        std::vector<uint32_t> uniq(n_load, 0);
        std::vector<uint8_t> alive(n_load, 1);

        int vals[MAX_T] = {0};
        for (int i = 0; i < n_load; ++i) {
            const int* blk = loaded[i].data();
            for (int ci = 0; ci < n_k_t; ++ci) {
                const int* idx = &comb_k_t[ci * T];
                for (int j = 0; j < T; ++j) vals[j] = blk[idx[j]];
                uint32_t tid = rank_sorted(vals, T);
                uint16_t c = lcov[tid];
                if (c == 0) {
                    uniq[i] += 1u;
                } else if (c == 1) {
                    uniq[lxor[tid]] -= 1u;
                }
                lcov[tid] = (uint16_t)(c + 1);
                lxor[tid] ^= (uint16_t)i;
            }
        }

        int alive_cnt = n_load;
        int keep_target = std::max(0, B - lns_extra_drop);

        while (alive_cnt > keep_target) {
            int drop_i = -1;
            if (drop_mode == DROP_TOPK) {
                std::vector<std::pair<uint32_t, int>> cands;
                cands.reserve(alive_cnt);
                for (int i = 0; i < n_load; ++i) {
                    if (alive[i]) cands.push_back({uniq[i], i});
                }
                std::sort(cands.begin(), cands.end());
                int pool = std::min<int>((int)cands.size(), std::max(1, drop_pool));
                drop_i = cands[rng.next_u32((uint32_t)pool)].second;
            } else {
                // Inverse-unique probabilistic drop: p_i proportional to 1 / (uniq[i] + 1)^alpha
                double sum_p = 0.0;
                std::vector<std::pair<double, int>> probs;
                probs.reserve(alive_cnt);
                for (int i = 0; i < n_load; ++i) {
                    if (!alive[i]) continue;
                    double p = 1.0 / std::pow((double)uniq[i] + 1.0, drop_alpha);
                    sum_p += p;
                    probs.push_back({sum_p, i});
                }
                double r = rng.next_f64() * sum_p;
                auto it = std::lower_bound(
                    probs.begin(), probs.end(), r,
                    [](const std::pair<double, int>& a, double val) { return a.first < val; }
                );
                if (it == probs.end()) drop_i = probs.back().second;
                else drop_i = it->second;
            }

            alive[drop_i] = 0;
            --alive_cnt;
            const int* blk = loaded[drop_i].data();
            for (int ci = 0; ci < n_k_t; ++ci) {
                const int* idx = &comb_k_t[ci * T];
                for (int j = 0; j < T; ++j) vals[j] = blk[idx[j]];
                uint32_t tid = rank_sorted(vals, T);
                uint16_t c = lcov[tid];
                lcov[tid] = (uint16_t)(c - 1);
                lxor[tid] ^= (uint16_t)drop_i;
                if (c == 1) {
                    uniq[drop_i] -= 1u;
                } else if (c == 2) {
                    uniq[lxor[tid]] += 1u;
                }
            }
        }

        int bi = 0;
        for (int i = 0; i < n_load; ++i) {
            if (alive[i]) add_block_at(bi++, loaded[i].data());
        }
        while (bi < B) {
            refill_block_greedy(bi++);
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

        int bx[MAX_K];
        int bx_len = 0;
        for (int i = 0; i < K; ++i) {
            if (i != x_pos) bx[bx_len++] = blk[i];
        }

        const int tm1 = T - 1;
        int s_vals[MAX_T] = {0};
        int ts_x[MAX_T] = {0};
        int ts_y[MAX_T] = {0};

        // Update all C(K-1, T-1) lost and gained t-subsets (disjoint since x != y)
        for (int ci = 0; ci < n_km1_tm1; ++ci) {
            const int* idx = &comb_km1_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = bx[idx[j]];

            // Lost t-subset: S u {x}
            int p = 0, ti = 0;
            while (p < tm1 && s_vals[p] < x) ts_x[ti++] = s_vals[p++];
            ts_x[ti++] = x;
            while (p < tm1) ts_x[ti++] = s_vals[p++];
            uint32_t tid_x = rank_sorted(ts_x, T);
            remove_t_subset(bi, tid_x, ts_x);

            // Gained t-subset: S u {y}
            p = 0; ti = 0;
            while (p < tm1 && s_vals[p] < y) ts_y[ti++] = s_vals[p++];
            ts_y[ti++] = y;
            while (p < tm1) ts_y[ti++] = s_vals[p++];
            uint32_t tid_y = rank_sorted(ts_y, T);
            add_t_subset(bi, tid_y, ts_y);
        }

        block_set.erase(old_bm);
        block_mask[bi] = new_bm;
        block_set.insert(new_bm);

        int pos = 0, out_i = 0;
        while (pos < K - 1 && bx[pos] < y) blk[out_i++] = bx[pos++];
        blk[out_i++] = y;
        while (pos < K - 1) blk[out_i++] = bx[pos++];

        assert(block_break[(size_t)bi * MAX_V + x] == 0ULL);
    }

    void bump_weights_on(const uint32_t* tids, int n_tids) {
        ++total_bumps;
        size_t nu = uncov_list.size();
        if (nu == 0) return;
        if (nu <= 1024) {
            for (size_t i = 0; i < nu; ++i) add_weight_delta(uncov_list[i], +1);
        } else {
            for (int i = 0; i < n_tids; ++i) {
                if (cov_t[tids[i]] == 0) add_weight_delta(tids[i], +1);
            }
            for (int s = 0; s < 32; ++s) {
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
            uint32_t tid = weighted_list[(size_t)i];
            uint32_t old_w = weight_t[tid];
            uint32_t new_w = (old_w + 1u) >> 1;
            add_weight_delta(tid, (int64_t)new_w - (int64_t)old_w);
        }
    }

#ifdef DEBUG_VERIFY_EVERY_STEP
    void verify_move_delta_brute(int bi, int x_pos, int y, int64_t eval_make, int64_t eval_break) const {
        uint64_t old_bm = block_mask[bi];
        int x = blocks[(size_t)bi * MAX_K + x_pos];
        uint64_t new_bm = (old_bm ^ (1ULL << x)) | (1ULL << y);
        int64_t bf_make = 0, bf_break = 0;
        for (uint32_t tid = 0; tid < N_t; ++tid) {
            uint64_t tm = t_mask[tid];
            bool old_c = ((old_bm & tm) == tm);
            bool new_c = ((new_bm & tm) == tm);
            if (!old_c && new_c && cov_t[tid] == 0) bf_make += weight_t[tid];
            if (old_c && !new_c && cov_t[tid] == 1) bf_break += weight_t[tid];
        }
        if (eval_make != bf_make || eval_break != bf_break) {
            std::cerr << "VKT MOVE EVAL MISMATCH! make=" << eval_make << " vs bf=" << bf_make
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

        std::vector<uint64_t> bb_ref((size_t)B * MAX_V, 0ULL);
        std::vector<uint32_t> uniq_ref(B, 0u);
        size_t uncov_cnt_ref = 0;
        size_t weighted_cnt_ref = 0;
        uint64_t total_uw_ref = 0;

        for (uint32_t tid = 0; tid < N_t; ++tid) {
            uint64_t tm = t_mask[tid];
            uint16_t c = 0, xo = 0;
            for (int bi = 0; bi < B; ++bi) {
                if ((block_mask[bi] & tm) == tm) {
                    ++c;
                    xo ^= (uint16_t)bi;
                }
            }
            if (c != cov_t[tid] || xo != owner_xor[tid]) {
                std::cerr << "VKT COV/XOR MISMATCH at step=" << step << " tid=" << tid << "\n";
                std::abort();
            }
            uint32_t w = weight_t[tid];
            assert(w >= 1);
            if (w > 1) {
                ++weighted_cnt_ref;
                assert(weighted_pos[tid] >= 0 && weighted_list[(size_t)weighted_pos[tid]] == tid);
            } else {
                assert(weighted_pos[tid] == -1);
            }
            if (c == 0) {
                ++uncov_cnt_ref;
                total_uw_ref += w;
                assert(uncov_pos[tid] >= 0 && uncov_list[(size_t)uncov_pos[tid]] == tid);
            } else {
                assert(uncov_pos[tid] == -1);
                if (c == 1) {
                    uniq_ref[xo] += 1u;
                    uint64_t tmp = tm;
                    while (tmp) {
                        int e = ctz64(tmp);
                        bb_ref[(size_t)xo * MAX_V + e] += w;
                        tmp &= tmp - 1;
                    }
                }
            }
        }
        assert(uncov_cnt_ref == uncov_list.size());
        assert(weighted_cnt_ref == weighted_list.size());
        assert(total_uw_ref == total_uncov_w);
        if (uniq_ref != block_unique_cnt) {
            std::cerr << "VKT UNIQUE_CNT MISMATCH at step=" << step << "\n";
            std::abort();
        }
        if (bb_ref != block_break) {
            std::cerr << "VKT BLOCK_BREAK MISMATCH at step=" << step << "\n";
            std::abort();
        }
    }
#endif

    // Single-pass shared make_w evaluation for fixed (bi, y): C(K, T-1) lookups -> all x in B at once!
    inline void eval_pair_make_shared(int bi, int y, uint64_t& make_all, uint64_t* make_with) const {
        const int* blk = &blocks[(size_t)bi * MAX_K];
        const int tm1 = T - 1;
        int s_vals[MAX_T] = {0};

        make_all = 0;
        for (int p = 0; p < K; ++p) make_with[p] = 0;
        for (int ci = 0; ci < n_k_tm1; ++ci) {
            const int* idx = &comb_k_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = blk[idx[j]];
            uint32_t tid = rank_insert1(s_vals, tm1, y);
            if (cov_t[tid] == 0) {
                uint32_t w = weight_t[tid];
                make_all += w;
                for (int j = 0; j < tm1; ++j) make_with[idx[j]] += w;
            }
        }
    }

    // Single-proposal exact evaluator for metro SA: only C(K-1, T-1) lookups!
    inline void eval_single_move(int bi, int x_pos, int y, int64_t& out_make, int64_t& out_break) const {
        const int* blk = &blocks[(size_t)bi * MAX_K];
        const int x = blk[x_pos];
        int bx[MAX_K];
        int bx_len = 0;
        for (int i = 0; i < K; ++i) if (i != x_pos) bx[bx_len++] = blk[i];
        const int tm1 = T - 1;
        int s_vals[MAX_T] = {0};
        uint64_t mw = 0;
        for (int ci = 0; ci < n_km1_tm1; ++ci) {
            const int* idx = &comb_km1_tm1[ci * tm1];
            for (int j = 0; j < tm1; ++j) s_vals[j] = bx[idx[j]];
            uint32_t tid = rank_insert1(s_vals, tm1, y);
            if (cov_t[tid] == 0) mw += weight_t[tid];
        }
        out_make = (int64_t)mw;
        out_break = (int64_t)block_break[(size_t)bi * MAX_V + x];
    }

    // Focused WLSM Tabu step (primary SOTA solver for plain C(v,k,t))
    bool step_wlsm(uint64_t step, int& sideways_streak) {
        size_t nu = uncov_list.size();
        if (nu == 0) return false;

        int n_batch = (nu > 16) ? batch_t : 1;
        if (n_batch > 8) n_batch = 8;
        uint32_t batch_tids[8];
        for (int i = 0; i < n_batch; ++i) {
            uint32_t tid = uncov_list[rng.next_u32((uint32_t)nu)];
            // 95% pick heaviest of 4 random uncovered t-subsets (5% noise), matching SOTA RWLS/WLS2!
            if (i == 0 && nu > 1 && rng.next_u32(20) != 0) {
                uint32_t bw = weight_t[tid];
                for (int s = 0; s < 3; ++s) {
                    uint32_t c = uncov_list[rng.next_u32((uint32_t)nu)];
                    if (weight_t[c] > bw) { bw = weight_t[c]; tid = c; }
                }
            }
            batch_tids[i] = tid;
        }

        int best_bi = -1, best_xp = -1, best_y = -1;
        int64_t best_dw = (1LL << 60);
#ifdef DEBUG_VERIFY_EVERY_STEP
        int64_t best_mw = 0, best_bw = 0;
#endif
        uint32_t best_ties = 0;

        int tb_bi = -1, tb_xp = -1, tb_y = -1;
        int64_t tb_dw = (1LL << 60);
#ifdef DEBUG_VERIFY_EVERY_STEP
        int64_t tb_mw = 0, tb_bw = 0;
#endif
        uint32_t tb_ties = 0;

        uint64_t make_with[MAX_K];

        for (int ti = 0; ti < n_batch; ++ti) {
            uint64_t tm = t_mask[batch_tids[ti]];
            for (int bi = 0; bi < B; ++bi) {
                uint64_t bm = block_mask[bi];
                if (popcnt64(bm & tm) != T - 1) continue;

                // Unique missing element y = tm & ~bm
                int y = ctz64(tm & ~bm);
                const int* blk = &blocks[(size_t)bi * MAX_K];
                const uint64_t* bb_bi = &block_break[(size_t)bi * MAX_V];
                bool y_tabu = (tabu_until[(size_t)bi * V + y] > step);

                uint64_t make_all = 0;
                eval_pair_make_shared(bi, y, make_all, make_with);

                uint64_t rem_allowed = bm & ~tm;
                for (int xp = 0; xp < K; ++xp) {
                    int x = blk[xp];
                    if (!((rem_allowed >> x) & 1ULL)) continue;
                    int64_t mw = (int64_t)(make_all - make_with[xp]);
                    int64_t bw = (int64_t)bb_bi[x];
                    int64_t dw = bw - mw;
                    bool is_tabu = y_tabu && !(bw == 0 && mw > 0);
                    if (!is_tabu) {
                        if (dw < best_dw) {
                            uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(nb)) continue;
                            best_dw = dw; best_bi = bi; best_xp = xp; best_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                            best_mw = mw; best_bw = bw;
#endif
                            best_ties = 1;
                        } else if (dw == best_dw) {
                            uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(nb)) continue;
                            if (rng.next_u32(++best_ties) == 0) {
                                best_bi = bi; best_xp = xp; best_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                                best_mw = mw; best_bw = bw;
#endif
                            }
                        }
                    } else {
                        if (dw < tb_dw) {
                            uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(nb)) continue;
                            tb_dw = dw; tb_bi = bi; tb_xp = xp; tb_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                            tb_mw = mw; tb_bw = bw;
#endif
                            tb_ties = 1;
                        } else if (dw == tb_dw) {
                            uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                            if (block_set.contains(nb)) continue;
                            if (rng.next_u32(++tb_ties) == 0) {
                                tb_bi = bi; tb_xp = xp; tb_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                                tb_mw = mw; tb_bw = bw;
#endif
                            }
                        }
                    }
                }
            }
            if (best_dw < 0) break;
        }

        if (best_bi < 0 && tb_bi >= 0) {
            best_bi = tb_bi; best_xp = tb_xp; best_y = tb_y; best_dw = tb_dw;
#ifdef DEBUG_VERIFY_EVERY_STEP
            best_mw = tb_mw; best_bw = tb_bw;
#endif
        }

        if (best_bi < 0) {
            // Fallback: pick random block sharing max elements with batch_tids[0] and swap in 1 missing element
            uint64_t tm = t_mask[batch_tids[0]];
            for (int tries = 0; tries < 32; ++tries) {
                int bi = (int)rng.next_u32((uint32_t)B);
                uint64_t bm = block_mask[bi];
                uint64_t miss = tm & ~bm;
                if (!miss) continue;
                int y = ctz64(miss);
                uint64_t rem = bm & ~tm;
                if (!rem) continue;
                const int* blk = &blocks[(size_t)bi * MAX_K];
                int xp = (int)rng.next_u32((uint32_t)K);
                int x = blk[xp];
                if (!((rem >> x) & 1ULL)) continue;
                uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                if (!block_set.contains(nb)) {
                    commit_swap(bi, xp, y);
                    tabu_until[(size_t)bi * V + x] = step + (uint64_t)tabu_tenure;
                    bump_weights_on(batch_tids, n_batch);
                    sideways_streak = 0;
                    return true;
                }
            }
            bump_weights_on(batch_tids, n_batch);
            return false;
        }

#ifdef DEBUG_VERIFY_EVERY_STEP
        verify_move_delta_brute(best_bi, best_xp, best_y, best_mw, best_bw);
#endif
        int removed_x = blocks[(size_t)best_bi * MAX_K + best_xp];
        commit_swap(best_bi, best_xp, best_y);
        tabu_until[(size_t)best_bi * V + removed_x] = step + (uint64_t)tabu_tenure + rng.next_u32(3);

        if (bump_every && uncov_list.size() <= 1024) {
            bump_weights_on(batch_tids, n_batch);
            sideways_streak = 0;
        } else if (best_dw > 0) {
            bump_weights_on(batch_tids, n_batch);
            sideways_streak = 0;
        } else if (best_dw == 0) {
            if (++sideways_streak >= sideways_limit) {
                bump_weights_on(batch_tids, n_batch);
                sideways_streak = 0;
            }
        } else {
            sideways_streak = 0;
        }
        return true;
    }

    // Unweighted SA step on focused t-subset neighborhood
    bool step_sa(uint64_t step) {
        size_t nu = uncov_list.size();
        if (nu == 0) return false;

        uint32_t tid = uncov_list[rng.next_u32((uint32_t)nu)];
        uint64_t tm = t_mask[tid];
        uint64_t make_with[MAX_K];

        int best_bi = -1, best_xp = -1, best_y = -1;
        int64_t best_dw = (1LL << 60);
#ifdef DEBUG_VERIFY_EVERY_STEP
        int64_t best_mw = 0, best_bw = 0;
#endif
        uint32_t ties = 0;

        for (int bi = 0; bi < B; ++bi) {
            uint64_t bm = block_mask[bi];
            if (popcnt64(bm & tm) != T - 1) continue;
            int y = ctz64(tm & ~bm);
            const int* blk = &blocks[(size_t)bi * MAX_K];
            const uint64_t* bb_bi = &block_break[(size_t)bi * MAX_V];
            uint64_t make_all = 0;
            eval_pair_make_shared(bi, y, make_all, make_with);
            uint64_t rem = bm & ~tm;
            for (int xp = 0; xp < K; ++xp) {
                int x = blk[xp];
                if (!((rem >> x) & 1ULL)) continue;
                int64_t mw = (int64_t)(make_all - make_with[xp]);
                int64_t bw = (int64_t)bb_bi[x];
                int64_t dw = bw - mw;
                if (dw < best_dw) {
                    uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                    if (block_set.contains(nb)) continue;
                    best_dw = dw; best_bi = bi; best_xp = xp; best_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                    best_mw = mw; best_bw = bw;
#endif
                    ties = 1;
                } else if (dw == best_dw) {
                    uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
                    if (block_set.contains(nb)) continue;
                    if (rng.next_u32(++ties) == 0) {
                        best_bi = bi; best_xp = xp; best_y = y;
#ifdef DEBUG_VERIFY_EVERY_STEP
                        best_mw = mw; best_bw = bw;
#endif
                    }
                }
            }
        }

        if (cool_sec <= 0.0) {
            temp_cur *= cool_rate;
            if (temp_cur < temp_end) temp_cur = temp_end;
        }
        if (best_bi < 0) return false;
        if (best_dw > 0 && rng.next_f64() >= std::exp(-(double)best_dw / temp_cur)) return false;

#ifdef DEBUG_VERIFY_EVERY_STEP
        verify_move_delta_brute(best_bi, best_xp, best_y, best_mw, best_bw);
#endif
        int removed_x = blocks[(size_t)best_bi * MAX_K + best_xp];
        commit_swap(best_bi, best_xp, best_y);
        tabu_until[(size_t)best_bi * V + removed_x] = step + (uint64_t)tabu_tenure;
        return true;
    }

    // Single-proposal Metropolis SA step
    bool step_metro() {
        size_t nu = uncov_list.size();
        if (nu == 0) return false;

        int bi = -1, xp = -1, y = -1;
        bool use_focused = (nu <= 400) ? (rng.next_u32(4) != 0) : (rng.next_u32(3) == 0);
        if (use_focused) {
            uint32_t tid = uncov_list[rng.next_u32((uint32_t)nu)];
            uint64_t tm = t_mask[tid];
            int start = (int)rng.next_u32((uint32_t)B);
            for (int off = 0; off < B; ++off) {
                int cb = start + off;
                if (cb >= B) cb -= B;
                uint64_t bm = block_mask[cb];
                if (popcnt64(bm & tm) == T - 1) {
                    bi = cb;
                    y = ctz64(tm & ~bm);
                    const int* blk = &blocks[(size_t)bi * MAX_K];
                    uint64_t rem = bm & ~tm;
                    int xps[MAX_K], nx = 0;
                    for (int p = 0; p < K; ++p) if ((rem >> blk[p]) & 1ULL) xps[nx++] = p;
                    xp = xps[rng.next_u32((uint32_t)nx)];
                    break;
                }
            }
        }
        if (bi < 0) {
            bi = (int)rng.next_u32((uint32_t)B);
            uint64_t bm = block_mask[bi];
            xp = (int)rng.next_u32((uint32_t)K);
            do { y = (int)rng.next_u32((uint32_t)V); } while ((bm >> y) & 1ULL);
        }

        uint64_t bm = block_mask[bi];
        int x = blocks[(size_t)bi * MAX_K + xp];
        uint64_t nb = (bm ^ (1ULL << x)) | (1ULL << y);
        if (block_set.contains(nb)) {
            if (cool_sec <= 0.0) { temp_cur *= cool_rate; if (temp_cur < temp_end) temp_cur = temp_end; }
            return false;
        }

        int64_t mw = 0, bw = 0;
        eval_single_move(bi, xp, y, mw, bw);
        int64_t dw = bw - mw;
        if (cool_sec <= 0.0) { temp_cur *= cool_rate; if (temp_cur < temp_end) temp_cur = temp_end; }
        if (dw > 0 && rng.next_f64() >= std::exp(-(double)dw / temp_cur)) return false;

#ifdef DEBUG_VERIFY_EVERY_STEP
        verify_move_delta_brute(bi, xp, y, mw, bw);
#endif
        commit_swap(bi, xp, y);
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
            for (int j = 0; j < K; ++j) if (ba[j] != bb[j]) return ba[j] < bb[j];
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
    if (argc < 5) {
        std::cerr << "Usage: cover_vkt <v> <k> <t> <b> [options]\n"
                  << "Options:\n"
                  << "  --mode wlsm|sa|metro   Search mode (default wlsm)\n"
                  << "  --seed N               PRNG seed (default 1)\n"
                  << "  --time SEC             Max wall seconds (default 60)\n"
                  << "  --max-steps N          Max search steps (default 0 = unlimited)\n"
                  << "  --tenure N             Tabu tenure (default 10)\n"
                  << "  --decay N              Decay weights every N bumps (default 150)\n"
                  << "  --sideways N           Sideways streak before bump (default 5)\n"
                  << "  --batch N              Uncovered-t batch size in WLSM (default 2)\n"
                  << "  --bump-every           RWLS mode: bump uncovered t-subsets after every move (nu<=128)\n"
                  << "  --greedy N             Greedy candidate samples per block (default 128)\n"
                  << "  --temp-start F         SA/Metro initial temp (default 4.0)\n"
                  << "  --temp-end F           SA/Metro final temp (default 0.15)\n"
                  << "  --cool F               Per-step cooling factor (default 0.999985)\n"
                  << "  --cool-sec SEC         Time-based exponential cooling cycle (0=per-step)\n"
                  << "  --switch-u N           Metro->WLSM endgame switch threshold (default 60)\n"
                  << "  --init FILE            Warm-start 1-based .txt cover\n"
                  << "  --lns-drop N           Extra blocks dropped & refilled on warm start (default 0)\n"
                  << "  --drop-mode topk|prob  Warm-start drop selection (default topk)\n"
                  << "  --drop-pool N          Top-K pool size for topk drop (default 8)\n"
                  << "  --drop-alpha F         Exponent for prob drop 1/(uniq+1)^alpha (default 2.0)\n"
                  << "  --out FILE             Output 1-based .txt solution on success\n"
                  << "  --report-sec SEC       Progress log interval in seconds (default 5)\n";
        return 2;
    }

    int v = std::atoi(argv[1]);
    int k = std::atoi(argv[2]);
    int t = std::atoi(argv[3]);
    int b = std::atoi(argv[4]);

    SearchMode mode = MODE_WLSM;
    std::string mode_str = "wlsm";
    uint64_t seed = 1;
    double max_time = 60.0;
    uint64_t max_steps = 0;
    int tenure = 10;
    int decay = 150;
    int sideways = 5;
    int batch_t = 2;
    bool bump_every = false;
    int greedy = 128;
    double temp_start = 4.0, temp_end = 0.15, cool_rate = 0.999985, cool_sec = 0.0;
    int switch_u = 60;
    int lns_drop = 0;
    DropMode drop_mode = DROP_TOPK;
    int drop_pool = 8;
    double drop_alpha = 2.0;
    double report_sec = 5.0;
    std::string init_path, out_path;

    for (int i = 5; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--mode" && i + 1 < argc) {
            mode_str = argv[++i];
            if (mode_str == "wlsm") mode = MODE_WLSM;
            else if (mode_str == "sa") mode = MODE_SA;
            else if (mode_str == "metro") mode = MODE_METRO;
            else { std::cerr << "Invalid --mode: " << mode_str << "\n"; return 2; }
        }
        else if (a == "--seed" && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--time" && i + 1 < argc) max_time = std::atof(argv[++i]);
        else if (a == "--max-steps" && i + 1 < argc) max_steps = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--tenure" && i + 1 < argc) tenure = std::atoi(argv[++i]);
        else if (a == "--decay" && i + 1 < argc) decay = std::atoi(argv[++i]);
        else if (a == "--sideways" && i + 1 < argc) sideways = std::atoi(argv[++i]);
        else if (a == "--batch" && i + 1 < argc) batch_t = std::atoi(argv[++i]);
        else if (a == "--bump-every") bump_every = true;
        else if (a == "--greedy" && i + 1 < argc) greedy = std::atoi(argv[++i]);
        else if (a == "--temp-start" && i + 1 < argc) temp_start = std::atof(argv[++i]);
        else if (a == "--temp-end" && i + 1 < argc) temp_end = std::atof(argv[++i]);
        else if (a == "--cool" && i + 1 < argc) cool_rate = std::atof(argv[++i]);
        else if (a == "--cool-sec" && i + 1 < argc) cool_sec = std::atof(argv[++i]);
        else if (a == "--switch-u" && i + 1 < argc) switch_u = std::atoi(argv[++i]);
        else if (a == "--init" && i + 1 < argc) init_path = argv[++i];
        else if (a == "--lns-drop" && i + 1 < argc) lns_drop = std::atoi(argv[++i]);
        else if (a == "--drop-mode" && i + 1 < argc) {
            std::string dm = argv[++i];
            if (dm == "topk") drop_mode = DROP_TOPK;
            else if (dm == "prob") drop_mode = DROP_PROB;
            else { std::cerr << "Invalid --drop-mode: " << dm << "\n"; return 2; }
        }
        else if (a == "--drop-pool" && i + 1 < argc) drop_pool = std::atoi(argv[++i]);
        else if (a == "--drop-alpha" && i + 1 < argc) drop_alpha = std::atof(argv[++i]);
        else if (a == "--out" && i + 1 < argc) out_path = argv[++i];
        else if (a == "--report-sec" && i + 1 < argc) report_sec = std::atof(argv[++i]);
        else { std::cerr << "Unknown option: " << a << "\n"; return 2; }
    }

    auto t_start = std::chrono::steady_clock::now();
    VktSolver solver(v, k, t, b, seed);
    solver.mode = mode;
    solver.tabu_tenure = tenure;
    solver.decay_every = decay;
    solver.sideways_limit = sideways;
    solver.batch_t = batch_t;
    solver.bump_every = bump_every;
    solver.greedy_samples = greedy;
    solver.temp_start = temp_start;
    solver.temp_end = temp_end;
    solver.temp_cur = temp_start;
    solver.cool_rate = cool_rate;
    solver.cool_sec = cool_sec;
    solver.wlsm_switch_uncov = switch_u;
    solver.wlsm_active = (mode == MODE_WLSM);

    if (!init_path.empty()) {
        if (!solver.init_from_file(init_path, lns_drop, drop_mode, drop_pool, drop_alpha)) return 2;
    } else {
        solver.init_greedy_cold_start();
    }

#ifdef DEBUG_VERIFY_EVERY_STEP
    solver.verify_state_full(0);
#endif

    auto t_init = std::chrono::steady_clock::now();
    double init_sec = std::chrono::duration<double>(t_init - t_start).count();
    size_t min_uncov = solver.uncov_list.size();

    std::printf("[INIT] C(%d,%d,%d) b=%d mode=%s seed=%llu N_t=%u init_u=%zu init_time=%.3fs\n",
                v, k, t, b, mode_str.c_str(), (unsigned long long)seed, solver.N_t, min_uncov, init_sec);
    std::fflush(stdout);

    if (min_uncov == 0) {
        if (!out_path.empty()) solver.save_solution_1based(out_path);
        std::printf("[SOLVED] C(%d,%d,%d) b=%d mode=%s seed=%llu steps=0 commits=0 time=%.3fs\n",
                    v, k, t, b, mode_str.c_str(), (unsigned long long)seed, init_sec);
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
            if (solver.cool_sec > 0.0 && solver.mode != MODE_WLSM) {
                double s_el = std::chrono::duration<double>(now - t_search0).count();
                double frac = std::fmod(s_el, solver.cool_sec) / solver.cool_sec;
                solver.temp_cur = solver.temp_start * std::pow(solver.temp_end / solver.temp_start, frac);
            }
            if (max_time > 0.0 && elapsed >= max_time) break;
            if (report_sec > 0.0 && std::chrono::duration<double>(now - t_last_report).count() >= report_sec) {
                double s_sec = std::chrono::duration<double>(now - t_search0).count();
                double rate = (s_sec > 1e-6) ? ((double)step / s_sec) : 0.0;
                std::printf("[PROG] mode=%s seed=%llu step=%llu commits=%llu uncov=%zu min_uncov=%zu wlist=%zu bumps=%llu decays=%llu rate=%.0f/s t=%.1fs\n",
                            solver.wlsm_active ? "wlsm" : mode_str.c_str(),
                            (unsigned long long)seed, (unsigned long long)step,
                            (unsigned long long)solver.total_commits,
                            solver.uncov_list.size(), min_uncov,
                            solver.weighted_list.size(),
                            (unsigned long long)solver.total_bumps,
                            (unsigned long long)solver.total_decays,
                            rate, elapsed);
                std::fflush(stdout);
                t_last_report = now;
            }
        }

        ++step;
        if (solver.mode == MODE_METRO) {
            if (!solver.wlsm_active && solver.wlsm_switch_uncov > 0 &&
                (int)solver.uncov_list.size() <= solver.wlsm_switch_uncov) {
                solver.wlsm_active = true;
            }
            if (solver.wlsm_active) {
                solver.step_wlsm(step, sideways_streak);
                if ((int)solver.uncov_list.size() > solver.wlsm_switch_uncov * 3 + 30) {
                    solver.wlsm_active = false;
                }
            } else {
                solver.step_metro();
            }
        } else if (solver.mode == MODE_SA) {
            solver.step_sa(step);
            if (solver.cool_sec <= 0.0 && step - last_improve_step >= solver.reheat_patience) {
                solver.temp_cur = solver.temp_start * 0.7;
                last_improve_step = step;
                ++solver.total_reheats;
            }
        } else {
            solver.step_wlsm(step, sideways_streak);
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
                std::printf("[SOLVED] C(%d,%d,%d) b=%d mode=%s seed=%llu steps=%llu commits=%llu bumps=%llu decays=%llu rate=%.0f/s time=%.3fs\n",
                            v, k, t, b, mode_str.c_str(), (unsigned long long)seed,
                            (unsigned long long)step, (unsigned long long)solver.total_commits,
                            (unsigned long long)solver.total_bumps, (unsigned long long)solver.total_decays,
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
    std::printf("[STOP] C(%d,%d,%d) b=%d mode=%s seed=%llu steps=%llu commits=%llu min_uncov=%zu cur_uncov=%zu wlist=%zu bumps=%llu decays=%llu rate=%.0f/s time=%.3fs\n",
                v, k, t, b, mode_str.c_str(), (unsigned long long)seed,
                (unsigned long long)step, (unsigned long long)solver.total_commits,
                min_uncov, solver.uncov_list.size(),
                solver.weighted_list.size(),
                (unsigned long long)solver.total_bumps, (unsigned long long)solver.total_decays,
                rate, elapsed);
    std::fflush(stdout);
    return 1;
}
