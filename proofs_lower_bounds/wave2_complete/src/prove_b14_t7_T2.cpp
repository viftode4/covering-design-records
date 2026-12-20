// Exact 24-Thread Exhaustive Prover for Case 1 T2 (K3 + K3 + 2K1) of C(22, 18, 7), b=14!
// Complementary slackness on W = (0^6, 1^6, 2^2) (10*18 = 180 = 10 + 10 + 20*8) forces:
//   - E1 = {0,1,2} (mult 1), E2 = {3,4,5} (mult 1)
//   - C (4 pts on {12}, sub in {0..5} size <= 2)
//   - D (4 pts on {13}, sub in {0..5} size <= 2)
//   - A (6 pts: 2 on {6,7}, 2 on {6,8}, 2 on {7,8}, sub in {0..5} size <= 1)
//   - B (6 pts: 2 on {9,10}, 2 on {9,11}, 2 on {10,11}, sub in {0..5} size <= 1)
//   - deg[0..5] == 3 across A,B,C,D, and |U_3|<=8, |U_4|<=10, |U_5|<=11, |U_6|<=12, |U_7|<=13.
//
// Exact Symmetry Reduction:
//   - Aut(E1, E2) = S_3 wr S_2 (order 72) acts on {0..5}.
//   - Given any valid (C, D, A, B), swap C<->D if canon(D) < canon(C), then apply g in Aut(E1, E2)
//     mapping C to canon(C). Thus WLOG C is canonical (only ~250 orbits!) and canon(D) >= C.
//   - Independently, S_3 on {6,7,8}, S_3 on {9,10,11}, and A<->B sort the pair-tuples of A and B.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

static inline int pop14(uint16_t x) { return __builtin_popcount((unsigned)x); }
static constexpr uint16_t FULL14 = 0x3FFFu;

struct UState {
    std::vector<uint16_t> u[7];
};

static inline bool can_add(uint16_t e, const UState& st) {
    for (uint16_t x : st.u[2]) if (pop14((uint16_t)(e | x)) > 8) return false;
    for (uint16_t x : st.u[3]) if (pop14((uint16_t)(e | x)) > 10) return false;
    for (uint16_t x : st.u[4]) if (pop14((uint16_t)(e | x)) > 11) return false;
    for (uint16_t x : st.u[5]) if (pop14((uint16_t)(e | x)) > 12) return false;
    for (uint16_t x : st.u[6]) if ((uint16_t)(e | x) == FULL14) return false;
    return true;
}

static UState add_edge(const UState& prev, uint16_t e) {
    for (uint16_t x : prev.u[1]) if (x == e) return prev;
    UState cur;
    uint64_t seen_prev[256];
    std::memset(seen_prev, 0, sizeof(seen_prev));

    cur.u[1] = prev.u[1];
    cur.u[1].push_back(e);
    for (uint16_t x : cur.u[1]) seen_prev[x >> 6] |= (1ULL << (x & 63));

    for (int r = 2; r <= 6; ++r) {
        uint64_t seen_cur[256];
        std::memcpy(seen_cur, seen_prev, sizeof(seen_prev));
        cur.u[r].reserve(prev.u[r].size() + prev.u[r - 1].size());
        for (uint16_t x : prev.u[r]) {
            uint64_t bit = 1ULL << (x & 63);
            if (!(seen_cur[x >> 6] & bit)) {
                seen_cur[x >> 6] |= bit;
                cur.u[r].push_back(x);
            }
        }
        int min_p = (r == 6 ? 11 : (r == 5 ? 8 : (r == 4 ? 5 : 0)));
        for (uint16_t x : prev.u[r - 1]) {
            uint16_t m = (uint16_t)(x | e);
            if (min_p && pop14(m) < min_p) continue;
            uint64_t bit = 1ULL << (m & 63);
            if (!(seen_cur[m >> 6] & bit)) {
                seen_cur[m >> 6] |= bit;
                cur.u[r].push_back(m);
            }
        }
        for (uint16_t x : cur.u[r]) seen_prev[x >> 6] |= (1ULL << (x & 63));
    }
    return cur;
}

uint16_t SUB1[7];
uint16_t SUB2[22];
int SUB2_INV[64];
int PERMS72[72][6];
int SUB2_PERM[72][22];

static std::array<int, 4> canon_C(const std::array<int, 4>& c) {
    std::array<int, 4> best = c;
    std::sort(best.begin(), best.end());
    for (int p = 0; p < 72; ++p) {
        std::array<int, 4> cur = {SUB2_PERM[p][c[0]], SUB2_PERM[p][c[1]], SUB2_PERM[p][c[2]], SUB2_PERM[p][c[3]]};
        std::sort(cur.begin(), cur.end());
        if (cur < best) best = cur;
    }
    return best;
}

uint16_t SLOT_BASE[20];
int SLOT_MAX_CAP[20];

std::atomic<uint64_t> G_NODES(0), G_SOLS(0);
std::mutex G_MTX;

struct WorkerCtx {
    int chosen_idx[20];
    uint16_t chosen_edge[20];
    std::array<int, 4> C_canon;
    int allowed_ab_mask; // 6-bit mask of vertices allowed in A/B after C and D
    uint64_t nodes = 0;

    void dfs(int slot, int deg[6], int rem_deg, const UState& st) {
        ++nodes;
        if (slot == 20) {
            if (rem_deg == 0) {
                G_SOLS.fetch_add(1);
                std::lock_guard<std::mutex> lk(G_MTX);
                std::printf("FOUND SOLUTION!!\n");
                for (int i = 0; i < 20; ++i) std::printf("  slot %2d: 0x%04x\n", i, chosen_edge[i]);
                std::fflush(stdout);
            }
            return;
        }
        if (rem_deg > SLOT_MAX_CAP[slot]) return;
        int rem_slots = 20 - slot;
        for (int v = 0; v < 6; ++v) if (3 - deg[v] > rem_slots) return;

        // At slot == 8 (finished C and D!), check exact canonical order canon(D) >= C_canon
        // AND precompute exact allowed_ab_mask!
        if (slot == 8) {
            std::array<int, 4> d_tup = {chosen_idx[4], chosen_idx[5], chosen_idx[6], chosen_idx[7]};
            if (canon_C(d_tup) < C_canon) return;
            // Any vertex v in {0..5} that violates r=3..7 when paired with {6,7} CANNOT appear in A or B!
            int amask = 0;
            uint16_t p67 = (uint16_t)((1u << 6) | (1u << 7));
            for (int v = 0; v < 6; ++v) {
                if (can_add((uint16_t)(p67 | (1u << v)), st)) amask |= (1 << v);
            }
            for (int v = 0; v < 6; ++v) {
                if (deg[v] < 3 && !((amask >> v) & 1)) return; // IMPOSSIBLE to finish vertex v!
            }
            // Also check if {6,7} alone (empty sub) is allowed! (Always true since <= 11/12/13)
            allowed_ab_mask = amask;
        }

        bool is_cd = (slot < 8);
        int n_opts = is_cd ? 22 : 7;
        const uint16_t* opts = is_cd ? SUB2 : SUB1;

        int lo = 0;
        if (slot == 5 || slot == 6 || slot == 7) lo = chosen_idx[slot - 1];
        else if (slot == 9 || slot == 11 || slot == 13 || slot == 15 || slot == 17 || slot == 19)
            lo = chosen_idx[slot - 1];
        else if (slot == 10 || slot == 12 || slot == 16 || slot == 18)
            lo = chosen_idx[slot - 2];
        else if (slot == 14)
            lo = chosen_idx[8];

        for (int oi = lo; oi < n_opts; ++oi) {
            if (slot == 11 && chosen_idx[10] == chosen_idx[8] && oi < chosen_idx[9]) continue;
            if (slot == 13 && chosen_idx[12] == chosen_idx[10] && oi < chosen_idx[11]) continue;
            if (slot == 17 && chosen_idx[16] == chosen_idx[14] && oi < chosen_idx[15]) continue;
            if (slot == 19 && chosen_idx[18] == chosen_idx[16] && oi < chosen_idx[17]) continue;

            uint16_t sub = opts[oi];
            if (!is_cd && sub != 0 && !(sub & allowed_ab_mask)) continue;
            int pc = pop14(sub);
            if (pc > rem_deg) continue;
            if (rem_deg - pc > (slot + 1 < 20 ? SLOT_MAX_CAP[slot + 1] : 0)) continue;

            bool ok = true;
            uint16_t m = sub;
            while (m) {
                int v = __builtin_ctz(m);
                if (deg[v] >= 3) { ok = false; break; }
                m &= (uint16_t)(m - 1);
            }
            if (!ok) continue;

            uint16_t edge = (uint16_t)(SLOT_BASE[slot] | sub);
            if (!can_add(edge, st)) continue;

            chosen_idx[slot] = oi;
            chosen_edge[slot] = edge;
            m = sub;
            while (m) { ++deg[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }

            UState nxt = add_edge(st, edge);
            dfs(slot + 1, deg, rem_deg - pc, nxt);

            m = sub;
            while (m) { --deg[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
        }
    }
};

int main() {
    auto t0 = std::chrono::steady_clock::now();
    SUB1[0] = 0;
    for (int i = 0; i < 6; ++i) SUB1[i + 1] = (uint16_t)(1u << i);
    std::memset(SUB2_INV, -1, sizeof(SUB2_INV));
    int k = 0;
    SUB2[k] = 0; SUB2_INV[0] = k++;
    for (int i = 0; i < 6; ++i) { SUB2[k] = (uint16_t)(1u << i); SUB2_INV[SUB2[k]] = k; ++k; }
    for (int i = 0; i < 6; ++i)
        for (int j = i + 1; j < 6; ++j) {
            SUB2[k] = (uint16_t)((1u << i) | (1u << j));
            SUB2_INV[SUB2[k]] = k; ++k;
        }

    // Build all 72 automorphisms of ({0,1,2}, {3,4,5})
    int p3[6][3] = {{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
    int pid = 0;
    for (int sw = 0; sw < 2; ++sw)
        for (int a = 0; a < 6; ++a)
            for (int b = 0; b < 6; ++b) {
                for (int i = 0; i < 3; ++i) {
                    PERMS72[pid][i]     = (sw ? 3 : 0) + p3[a][i];
                    PERMS72[pid][i + 3] = (sw ? 0 : 3) + p3[b][i];
                }
                ++pid;
            }
    for (int p = 0; p < 72; ++p) {
        for (int s = 0; s < 22; ++s) {
            uint16_t m = SUB2[s], nm = 0;
            while (m) { int v = __builtin_ctz(m); nm |= (1u << PERMS72[p][v]); m &= (uint16_t)(m - 1); }
            SUB2_PERM[p][s] = SUB2_INV[nm];
        }
    }

    for (int i = 0; i < 4; ++i) SLOT_BASE[i] = (uint16_t)(1u << 12);
    for (int i = 4; i < 8; ++i) SLOT_BASE[i] = (uint16_t)(1u << 13);
    SLOT_BASE[8] = SLOT_BASE[9]   = (uint16_t)((1u << 6) | (1u << 7));
    SLOT_BASE[10] = SLOT_BASE[11] = (uint16_t)((1u << 6) | (1u << 8));
    SLOT_BASE[12] = SLOT_BASE[13] = (uint16_t)((1u << 7) | (1u << 8));
    SLOT_BASE[14] = SLOT_BASE[15] = (uint16_t)((1u << 9) | (1u << 10));
    SLOT_BASE[16] = SLOT_BASE[17] = (uint16_t)((1u << 9) | (1u << 11));
    SLOT_BASE[18] = SLOT_BASE[19] = (uint16_t)((1u << 10) | (1u << 11));

    int cap = 0;
    for (int i = 19; i >= 0; --i) {
        cap += (i < 8 ? 2 : 1);
        SLOT_MAX_CAP[i] = cap;
    }

    // Generate all canonical C tuples (non-decreasing, deg[v] <= 3)
    std::set<std::array<int, 4>> orbits_set;
    for (int a = 0; a < 22; ++a)
        for (int b = a; b < 22; ++b)
            for (int c = b; c < 22; ++c)
                for (int d = c; d < 22; ++d) {
                    int deg[6] = {0};
                    int arr[4] = {a, b, c, d};
                    bool ok = true;
                    for (int x : arr) {
                        uint16_t m = SUB2[x];
                        while (m) { if (++deg[__builtin_ctz(m)] > 3) ok = false; m &= (uint16_t)(m - 1); }
                    }
                    if (!ok) continue;
                    orbits_set.insert(canon_C({a, b, c, d}));
                }

    std::vector<std::array<int, 4>> orbits(orbits_set.begin(), orbits_set.end());
    std::printf("Generated %zu exact canonical C-orbits (under Aut order 72).\n", orbits.size());
    std::fflush(stdout);

    UState base_st;
    base_st = add_edge(base_st, (uint16_t)((1u << 0) | (1u << 1) | (1u << 2)));
    base_st = add_edge(base_st, (uint16_t)((1u << 3) | (1u << 4) | (1u << 5)));

    std::atomic<size_t> next_idx(0);
    int n_threads = 24;
    std::vector<std::thread> threads;
    for (int t = 0; t < n_threads; ++t) {
        threads.emplace_back([&]() {
            WorkerCtx ctx;
            while (true) {
                size_t oi = next_idx.fetch_add(1);
                if (oi >= orbits.size()) break;
                const auto& orb = orbits[oi];
                ctx.C_canon = orb;
                int deg[6] = {0};
                int sum = 0;
                UState st = base_st;
                bool ok = true;
                for (int s = 0; s < 4; ++s) {
                    uint16_t sub = SUB2[orb[s]];
                    uint16_t edge = (uint16_t)(SLOT_BASE[s] | sub);
                    if (!can_add(edge, st)) { ok = false; break; }
                    ctx.chosen_idx[s] = orb[s];
                    ctx.chosen_edge[s] = edge;
                    sum += pop14(sub);
                    uint16_t m = sub;
                    while (m) { ++deg[__builtin_ctz(m)]; m &= (uint16_t)(m - 1); }
                    st = add_edge(st, edge);
                }
                if (ok) ctx.dfs(4, deg, 18 - sum, st);
            }
            G_NODES.fetch_add(ctx.nodes);
        });
    }
    for (auto& th : threads) th.join();

    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("=== Case 1 T2 Exhaustive Exact Audit DONE in %.3fs | orbits=%zu | nodes=%llu | solutions=%llu ===\n",
                sec, orbits.size(), (unsigned long long)G_NODES.load(), (unsigned long long)G_SOLS.load());
    return 0;
}
