// Ultra-fast L1-cache WLSM solver for directed 3-part Turan component (nA -> nB) with blocks (a_sz in A, b_sz in B).
// Covers all T2 directed triples (pair in A, point in B) and optionally all T1 triples (triple in A).
// Combining 3 cyclic components (V0->V1), (V1->V2), (V2->V0) yields a mathematically guaranteed C(v, a+b, 3, 4) cover!
// Usage: turan_vktm <nA> <nB> <a_sz> <b_sz> <n_blocks> [--cover-t1 1|0] [--seed S] [--time SEC] [--tenure T] [--decay D] [--out FILE]

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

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
    static inline uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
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
};

struct TuranSolver {
    static constexpr int MAX_N = 32;
    static constexpr int MAX_A = 10;
    static constexpr int MAX_B = 6;

    int nA, nB, a_sz, b_sz, NB;
    bool cover_t1;
    int n_pairs_A = 0;
    int N_t2 = 0;
    int N_t1 = 0;
    int N_tot = 0;

    int pair_id[MAX_N][MAX_N];
    int tri_id[MAX_N][MAX_N][MAX_N];
    std::vector<int> pair_u, pair_v;
    std::vector<int> tri_a, tri_b, tri_c;

    // Target item state: [0 .. N_t2-1] are T2 (pair_idx * nB + q), [N_t2 .. N_tot-1] are T1
    std::vector<uint16_t> cov;
    std::vector<uint32_t> weight;
    std::vector<int> uncov_list;
    std::vector<int> uncov_pos;
    std::vector<int> weighted_list;
    std::vector<int> weighted_pos;

    // Block state: each block has A-part (a_sz elements in 0..nA-1) and B-part (b_sz elements in 0..nB-1)
    std::vector<uint32_t> maskA;
    std::vector<uint32_t> maskB;
    std::vector<int> blkA; // NB * MAX_A
    std::vector<int> blkB; // NB * MAX_B
    std::unordered_set<uint64_t> blk_set;

    // Tabu arrays: tabuA[bi * nA + elem], tabuB[bi * nB + elem]
    std::vector<uint64_t> tabuA;
    std::vector<uint64_t> tabuB;

    Rng rng;
    int tenure = 8;
    int decay_every = 150;
    int sideways_limit = 5;
    uint64_t bumps = 0;
    uint64_t decays = 0;

    TuranSolver(int na, int nb, int asz, int bsz, int nblk, bool ct1, uint64_t seed)
        : nA(na), nB(nb), a_sz(asz), b_sz(bsz), NB(nblk), cover_t1(ct1), rng(seed) {
        assert(nA <= MAX_N && nB <= MAX_N && a_sz <= MAX_A && b_sz <= MAX_B);
        std::memset(pair_id, -1, sizeof(pair_id));
        std::memset(tri_id, -1, sizeof(tri_id));

        for (int i = 0; i < nA; ++i) {
            for (int j = i + 1; j < nA; ++j) {
                pair_id[i][j] = pair_id[j][i] = n_pairs_A++;
                pair_u.push_back(i);
                pair_v.push_back(j);
            }
        }
        N_t2 = n_pairs_A * nB;
        if (cover_t1) {
            for (int i = 0; i < nA; ++i) {
                for (int j = i + 1; j < nA; ++j) {
                    for (int l = j + 1; l < nA; ++l) {
                        int id = N_t1++;
                        tri_id[i][j][l] = tri_id[i][l][j] = tri_id[j][i][l] =
                        tri_id[j][l][i] = tri_id[l][i][j] = tri_id[l][j][i] = id;
                        tri_a.push_back(i); tri_b.push_back(j); tri_c.push_back(l);
                    }
                }
            }
        }
        N_tot = N_t2 + N_t1;

        cov.assign(N_tot, 0);
        weight.assign(N_tot, 1);
        uncov_list.resize(N_tot);
        uncov_pos.resize(N_tot);
        for (int i = 0; i < N_tot; ++i) { uncov_list[i] = i; uncov_pos[i] = i; }
        weighted_pos.assign(N_tot, -1);

        maskA.assign(NB, 0);
        maskB.assign(NB, 0);
        blkA.assign(NB * MAX_A, 0);
        blkB.assign(NB * MAX_B, 0);
        tabuA.assign((size_t)NB * nA, 0);
        tabuB.assign((size_t)NB * nB, 0);
    }

    static inline uint64_t pack_key(uint32_t mA, uint32_t mB) {
        return ((uint64_t)mA << 32) | (uint64_t)mB;
    }

    inline void inc_cov(int id) {
        if (cov[id]++ == 0) {
            int p = uncov_pos[id];
            int last = uncov_list.back();
            uncov_list[p] = last;
            uncov_pos[last] = p;
            uncov_list.pop_back();
            uncov_pos[id] = -1;
        }
    }

    inline void dec_cov(int id) {
        if (--cov[id] == 0) {
            uncov_pos[id] = (int)uncov_list.size();
            uncov_list.push_back(id);
        }
    }

    void add_block_cov(int bi) {
        const int* A = &blkA[bi * MAX_A];
        const int* B = &blkB[bi * MAX_B];
        for (int i = 0; i < a_sz; ++i) {
            for (int j = i + 1; j < a_sz; ++j) {
                int pid = pair_id[A[i]][A[j]] * nB;
                for (int r = 0; r < b_sz; ++r) inc_cov(pid + B[r]);
            }
        }
        if (cover_t1) {
            for (int i = 0; i < a_sz; ++i)
                for (int j = i + 1; j < a_sz; ++j)
                    for (int l = j + 1; l < a_sz; ++l)
                        inc_cov(N_t2 + tri_id[A[i]][A[j]][A[l]]);
        }
    }

    void init_greedy(int samples = 64) {
        int candA[MAX_A], candB[MAX_B];
        int bestA[MAX_A], bestB[MAX_B];
        int permA[MAX_N], permB[MAX_N];
        for (int i = 0; i < nA; ++i) permA[i] = i;
        for (int i = 0; i < nB; ++i) permB[i] = i;

        for (int bi = 0; bi < NB; ++bi) {
            int best_sc = -1;
            uint32_t bmA = 0, bmB = 0;
            for (int s = 0; s < samples; ++s) {
                uint32_t mA = 0, mB = 0;
                for (int i = 0; i < a_sz; ++i) {
                    int j = i + (int)rng.next_u32((uint32_t)(nA - i));
                    std::swap(permA[i], permA[j]);
                    candA[i] = permA[i];
                    mA |= (1u << permA[i]);
                }
                for (int i = 0; i < b_sz; ++i) {
                    int j = i + (int)rng.next_u32((uint32_t)(nB - i));
                    std::swap(permB[i], permB[j]);
                    candB[i] = permB[i];
                    mB |= (1u << permB[i]);
                }
                if (blk_set.count(pack_key(mA, mB))) continue;
                int sc = 0;
                for (int i = 0; i < a_sz; ++i) {
                    for (int j = i + 1; j < a_sz; ++j) {
                        int pid = pair_id[candA[i]][candA[j]] * nB;
                        for (int r = 0; r < b_sz; ++r) {
                            if (cov[pid + candB[r]] == 0) ++sc;
                        }
                    }
                }
                if (cover_t1) {
                    for (int i = 0; i < a_sz; ++i)
                        for (int j = i + 1; j < a_sz; ++j)
                            for (int l = j + 1; l < a_sz; ++l)
                                if (cov[N_t2 + tri_id[candA[i]][candA[j]][candA[l]]] == 0) ++sc;
                }
                if (sc > best_sc) {
                    best_sc = sc;
                    bmA = mA; bmB = mB;
                    std::memcpy(bestA, candA, sizeof(int) * a_sz);
                    std::memcpy(bestB, candB, sizeof(int) * b_sz);
                }
            }
            maskA[bi] = bmA; maskB[bi] = bmB;
            blk_set.insert(pack_key(bmA, bmB));
            std::memcpy(&blkA[bi * MAX_A], bestA, sizeof(int) * a_sz);
            std::memcpy(&blkB[bi * MAX_B], bestB, sizeof(int) * b_sz);
            add_block_cov(bi);
        }
    }

    // Exact delta for A-swap in block bi: replace blkA[xp] -> y
    inline int64_t eval_swap_A(int bi, int xp, int y, int64_t& out_bw, int64_t& out_mw) const {
        const int* A = &blkA[bi * MAX_A];
        const int* B = &blkB[bi * MAX_B];
        int x = A[xp];
        int64_t bw = 0, mw = 0;
        // T2 changes: pairs (other_a, x) vs (other_a, y) across all q in B
        for (int i = 0; i < a_sz; ++i) {
            if (i == xp) continue;
            int a = A[i];
            int px = pair_id[a][x] * nB;
            int py = pair_id[a][y] * nB;
            for (int r = 0; r < b_sz; ++r) {
                int q = B[r];
                if (cov[px + q] == 1) bw += weight[px + q];
                if (cov[py + q] == 0) mw += weight[py + q];
            }
        }
        // T1 changes: triples (a1, a2, x) vs (a1, a2, y)
        if (cover_t1) {
            for (int i = 0; i < a_sz; ++i) {
                if (i == xp) continue;
                for (int j = i + 1; j < a_sz; ++j) {
                    if (j == xp) continue;
                    int tx = N_t2 + tri_id[A[i]][A[j]][x];
                    int ty = N_t2 + tri_id[A[i]][A[j]][y];
                    if (cov[tx] == 1) bw += weight[tx];
                    if (cov[ty] == 0) mw += weight[ty];
                }
            }
        }
        out_bw = bw; out_mw = mw;
        return bw - mw;
    }

    // Exact delta for B-swap in block bi: replace blkB[up] -> q
    inline int64_t eval_swap_B(int bi, int up, int q, int64_t& out_bw, int64_t& out_mw) const {
        const int* A = &blkA[bi * MAX_A];
        const int* B = &blkB[bi * MAX_B];
        int u = B[up];
        int64_t bw = 0, mw = 0;
        for (int i = 0; i < a_sz; ++i) {
            for (int j = i + 1; j < a_sz; ++j) {
                int pid = pair_id[A[i]][A[j]] * nB;
                if (cov[pid + u] == 1) bw += weight[pid + u];
                if (cov[pid + q] == 0) mw += weight[pid + q];
            }
        }
        out_bw = bw; out_mw = mw;
        return bw - mw;
    }

    void commit_swap_A(int bi, int xp, int y) {
        int* A = &blkA[bi * MAX_A];
        const int* B = &blkB[bi * MAX_B];
        int x = A[xp];
        blk_set.erase(pack_key(maskA[bi], maskB[bi]));
        maskA[bi] = (maskA[bi] ^ (1u << x)) | (1u << y);
        blk_set.insert(pack_key(maskA[bi], maskB[bi]));
        for (int i = 0; i < a_sz; ++i) {
            if (i == xp) continue;
            int a = A[i];
            int px = pair_id[a][x] * nB;
            int py = pair_id[a][y] * nB;
            for (int r = 0; r < b_sz; ++r) {
                int q = B[r];
                dec_cov(px + q);
                inc_cov(py + q);
            }
        }
        if (cover_t1) {
            for (int i = 0; i < a_sz; ++i) {
                if (i == xp) continue;
                for (int j = i + 1; j < a_sz; ++j) {
                    if (j == xp) continue;
                    dec_cov(N_t2 + tri_id[A[i]][A[j]][x]);
                    inc_cov(N_t2 + tri_id[A[i]][A[j]][y]);
                }
            }
        }
        A[xp] = y;
    }

    void commit_swap_B(int bi, int up, int q) {
        const int* A = &blkA[bi * MAX_A];
        int* B = &blkB[bi * MAX_B];
        int u = B[up];
        blk_set.erase(pack_key(maskA[bi], maskB[bi]));
        maskB[bi] = (maskB[bi] ^ (1u << u)) | (1u << q);
        blk_set.insert(pack_key(maskA[bi], maskB[bi]));
        for (int i = 0; i < a_sz; ++i) {
            for (int j = i + 1; j < a_sz; ++j) {
                int pid = pair_id[A[i]][A[j]] * nB;
                dec_cov(pid + u);
                inc_cov(pid + q);
            }
        }
        B[up] = q;
    }

    void bump_weights() {
        ++bumps;
        for (int id : uncov_list) {
            if (++weight[id] == 2) {
                weighted_pos[id] = (int)weighted_list.size();
                weighted_list.push_back(id);
            }
        }
        if (decay_every > 0 && (bumps % (uint64_t)decay_every == 0)) {
            ++decays;
            for (int i = (int)weighted_list.size() - 1; i >= 0; --i) {
                int id = weighted_list[i];
                uint32_t nw = (weight[id] + 1u) >> 1;
                weight[id] = nw;
                if (nw == 1) {
                    int last = weighted_list.back();
                    weighted_list[i] = last;
                    weighted_pos[last] = i;
                    weighted_list.pop_back();
                    weighted_pos[id] = -1;
                }
            }
        }
    }

    void search_step(uint64_t step, int& sideways) {
        size_t nu = uncov_list.size();
        if (nu == 0) return;

        int uid = uncov_list[rng.next_u32((uint32_t)nu)];
        // Best move: type 0=A-swap, 1=B-swap
        int best_type = -1, best_bi = -1, best_pos = -1, best_add = -1;
        int64_t best_dw = (1LL << 60);
        uint32_t best_ties = 0;

        int tb_type = -1, tb_bi = -1, tb_pos = -1, tb_add = -1;
        int64_t tb_dw = (1LL << 60);
        uint32_t tb_ties = 0;

        auto consider = [&](int tp, int bi, int pos, int add, int64_t dw, int64_t bw, int64_t mw, bool is_tabu) {
            bool asp = (bw == 0 && mw > 0);
            if (!is_tabu || asp) {
                if (dw < best_dw) {
                    best_dw = dw; best_type = tp; best_bi = bi; best_pos = pos; best_add = add; best_ties = 1;
                } else if (dw == best_dw && rng.next_u32(++best_ties) == 0) {
                    best_type = tp; best_bi = bi; best_pos = pos; best_add = add;
                }
            } else {
                if (dw < tb_dw) {
                    tb_dw = dw; tb_type = tp; tb_bi = bi; tb_pos = pos; tb_add = add; tb_ties = 1;
                } else if (dw == tb_dw && rng.next_u32(++tb_ties) == 0) {
                    tb_type = tp; tb_bi = bi; tb_pos = pos; tb_add = add;
                }
            }
        };

        if (uid < N_t2) {
            int p_idx = uid / nB;
            int q = uid % nB;
            int p0 = pair_u[p_idx];
            int p1 = pair_v[p_idx];
            uint32_t pmask = (1u << p0) | (1u << p1);
            uint32_t qbit = (1u << q);

            for (int bi = 0; bi < NB; ++bi) {
                uint32_t mA = maskA[bi];
                uint32_t mB = maskB[bi];
                uint32_t hitA = mA & pmask;
                if (hitA == pmask) {
                    // B-swap: add q, remove any u in B
                    bool tq = (tabuB[(size_t)bi * nB + q] > step);
                    const int* B = &blkB[bi * MAX_B];
                    for (int up = 0; up < b_sz; ++up) {
                        uint32_t nmB = (mB ^ (1u << B[up])) | qbit;
                        if (blk_set.count(pack_key(mA, nmB))) continue;
                        int64_t bw = 0, mw = 0;
                        int64_t dw = eval_swap_B(bi, up, q, bw, mw);
                        consider(1, bi, up, q, dw, bw, mw, tq);
                    }
                } else if (hitA != 0 && (mB & qbit)) {
                    // A-swap: add missing element y of {p0, p1}
                    int y = (hitA == (1u << p0)) ? p1 : p0;
                    int keep = (y == p1) ? p0 : p1;
                    bool ty = (tabuA[(size_t)bi * nA + y] > step);
                    const int* A = &blkA[bi * MAX_A];
                    for (int xp = 0; xp < a_sz; ++xp) {
                        if (A[xp] == keep) continue;
                        uint32_t nmA = (mA ^ (1u << A[xp])) | (1u << y);
                        if (blk_set.count(pack_key(nmA, mB))) continue;
                        int64_t bw = 0, mw = 0;
                        int64_t dw = eval_swap_A(bi, xp, y, bw, mw);
                        consider(0, bi, xp, y, dw, bw, mw, ty);
                    }
                }
            }
        } else {
            int tid = uid - N_t2;
            int a0 = tri_a[tid], a1 = tri_b[tid], a2 = tri_c[tid];
            uint32_t tmask = (1u << a0) | (1u << a1) | (1u << a2);
            for (int bi = 0; bi < NB; ++bi) {
                uint32_t mA = maskA[bi];
                uint32_t hit = mA & tmask;
                if (__builtin_popcount(hit) != 2) continue;
                uint32_t miss = tmask ^ hit;
                int y = __builtin_ctz(miss);
                bool ty = (tabuA[(size_t)bi * nA + y] > step);
                const int* A = &blkA[bi * MAX_A];
                for (int xp = 0; xp < a_sz; ++xp) {
                    if ((hit >> A[xp]) & 1u) continue;
                    uint32_t nmA = (mA ^ (1u << A[xp])) | (1u << y);
                    if (blk_set.count(pack_key(nmA, maskB[bi]))) continue;
                    int64_t bw = 0, mw = 0;
                    int64_t dw = eval_swap_A(bi, xp, y, bw, mw);
                    consider(0, bi, xp, y, dw, bw, mw, ty);
                }
            }
        }

        if (best_type < 0 && tb_type >= 0) {
            best_type = tb_type; best_bi = tb_bi; best_pos = tb_pos; best_add = tb_add; best_dw = tb_dw;
        }
        if (best_type < 0) {
            bump_weights();
            return;
        }

        if (best_type == 0) {
            int old_x = blkA[best_bi * MAX_A + best_pos];
            commit_swap_A(best_bi, best_pos, best_add);
            tabuA[(size_t)best_bi * nA + old_x] = step + (uint64_t)tenure + rng.next_u32(3);
        } else {
            int old_u = blkB[best_bi * MAX_B + best_pos];
            commit_swap_B(best_bi, best_pos, best_add);
            tabuB[(size_t)best_bi * nB + old_u] = step + (uint64_t)tenure + rng.next_u32(3);
        }

        if (best_dw > 0) {
            bump_weights();
            sideways = 0;
        } else if (best_dw == 0) {
            if (++sideways >= sideways_limit) {
                bump_weights();
                sideways = 0;
            }
        } else {
            sideways = 0;
        }
    }

    bool save_component(const std::string& path) const {
        std::ofstream out(path);
        if (!out) return false;
        for (int bi = 0; bi < NB; ++bi) {
            int A[MAX_A], B[MAX_B];
            std::memcpy(A, &blkA[bi * MAX_A], sizeof(int) * a_sz);
            std::memcpy(B, &blkB[bi * MAX_B], sizeof(int) * b_sz);
            std::sort(A, A + a_sz);
            std::sort(B, B + b_sz);
            for (int i = 0; i < a_sz; ++i) {
                if (i > 0) out << ' ';
                out << A[i];
            }
            out << " |";
            for (int i = 0; i < b_sz; ++i) out << ' ' << B[i];
            out << '\n';
        }
        return out.good();
    }
};

int main(int argc, char** argv) {
    if (argc < 6) {
        std::cerr << "Usage: turan_vktm <nA> <nB> <a_sz> <b_sz> <n_blocks> [--cover-t1 1|0] [--seed S] [--time SEC] [--tenure T] [--decay D] [--out FILE]\n";
        return 2;
    }
    int nA = std::atoi(argv[1]);
    int nB = std::atoi(argv[2]);
    int a_sz = std::atoi(argv[3]);
    int b_sz = std::atoi(argv[4]);
    int NB = std::atoi(argv[5]);
    bool cover_t1 = true;
    uint64_t seed = 1;
    double max_time = 30.0;
    int tenure = 8;
    int decay = 150;
    std::string out_path;

    for (int i = 6; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--cover-t1" && i + 1 < argc) cover_t1 = (std::atoi(argv[++i]) != 0);
        else if (a == "--seed" && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--time" && i + 1 < argc) max_time = std::atof(argv[++i]);
        else if (a == "--tenure" && i + 1 < argc) tenure = std::atoi(argv[++i]);
        else if (a == "--decay" && i + 1 < argc) decay = std::atoi(argv[++i]);
        else if (a == "--out" && i + 1 < argc) out_path = argv[++i];
    }

    auto t0 = std::chrono::steady_clock::now();
    TuranSolver solver(nA, nB, a_sz, b_sz, NB, cover_t1, seed);
    solver.tenure = tenure;
    solver.decay_every = decay;
    solver.init_greedy(64);

    size_t min_u = solver.uncov_list.size();
    uint64_t step = 0;
    int sideways = 0;
    auto t_last = t0;

    std::printf("[INIT] Turan(%d->%d, %d+%d) b=%d seed=%llu N_tot=%d (T2=%d,T1=%d) init_u=%zu\n",
                nA, nB, a_sz, b_sz, NB, (unsigned long long)seed, solver.N_tot, solver.N_t2, solver.N_t1, min_u);
    std::fflush(stdout);

    while (min_u > 0) {
        if ((step & 4095ULL) == 0ULL && step > 0) {
            auto now = std::chrono::steady_clock::now();
            double el = std::chrono::duration<double>(now - t0).count();
            if (el >= max_time) break;
            if (std::chrono::duration<double>(now - t_last).count() >= 5.0) {
                std::printf("[PROG] seed=%llu step=%llu u=%zu min_u=%zu bumps=%llu rate=%.0f/s t=%.1fs\n",
                            (unsigned long long)seed, (unsigned long long)step,
                            solver.uncov_list.size(), min_u, (unsigned long long)solver.bumps,
                            (double)step / el, el);
                std::fflush(stdout);
                t_last = now;
            }
        }
        ++step;
        solver.search_step(step, sideways);
        size_t cu = solver.uncov_list.size();
        if (cu < min_u) {
            min_u = cu;
            if (min_u == 0) break;
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    double el = std::chrono::duration<double>(t1 - t0).count();
    if (min_u == 0) {
        if (!out_path.empty()) solver.save_component(out_path);
        std::printf("[SOLVED] Turan(%d->%d, %d+%d) b=%d seed=%llu steps=%llu bumps=%llu rate=%.0f/s time=%.3fs\n",
                    nA, nB, a_sz, b_sz, NB, (unsigned long long)seed, (unsigned long long)step,
                    (unsigned long long)solver.bumps, (double)step / std::max(el, 1e-6), el);
        return 0;
    }
    std::printf("[STOP] Turan(%d->%d, %d+%d) b=%d seed=%llu steps=%llu min_u=%zu bumps=%llu rate=%.0f/s time=%.3fs\n",
                nA, nB, a_sz, b_sz, NB, (unsigned long long)seed, (unsigned long long)step,
                min_u, (unsigned long long)solver.bumps, (double)step / std::max(el, 1e-6), el);
    return 1;
}
