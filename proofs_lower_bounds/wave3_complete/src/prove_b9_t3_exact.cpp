// Exact 64-Bit Integer-Certified b=9, t=3, max|E|<=4, r2<=7, r3<=8 Prover
// Targets: C(22,13,3), C(32,19,3), C(37,22,3) >= 10 (+16 NET-NEW CELLS, FIRST t=3 RECORDS!)
// Minimum target ratio: 37/22 = 1.681818 (test P/Q = 1680/1000 and sharpen to exact ceiling!).
// Exhaustive S_9 decomposition of 4-sets (r2<=7 => pairwise intersecting!):
//   - No 4-sets: LP <= 9/6 = 1.50
//   - Star of 4-sets: LP <= 8/5 = 1.60
//   - Case 3 (all 3-intersecting, non-star => supp<=5): LP <= 31/19 = 1.6316
//   - Case 2A ({0,1,2,3}, {0,1,4,5}, {2,3,4,5}; all 4-sets 2-intersecting)
//   - Case 2Bi ({0,1,2,3}, {0,1,4,5}, {0,2,4,6}; all 4-sets 2-intersecting)
//   - Case 2Bii ({0,1,2,3}, {0,1,4,5}, {0,2,3,4}; all 4-sets 2-intersecting)
//   - Case 1 (1-intersecting E1={0,1,2,3}, E2={0,4,5,6}, non-star => E3 misses 0, |E3 cap {7,8}|<=1 by r3<=8):
//       1B: E3={1,2,4,7}, 1D: E3={1,2,4,5}, 1E: E3={1,2,3,4}.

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
#include <string>
#include <thread>
#include <vector>

static inline int pop9(uint16_t x) { return __builtin_popcount((unsigned)x); }
static int64_t THR_P = 1680, THR_Q = 1000;
static double  THR_F = 1.680;

static constexpr int N4     = 126; // C(9,4)
static constexpr int N3     = 84;  // C(9,3)
static constexpr int N2     = 36;  // C(9,2)
static constexpr int N_EDGE = 246;
static constexpr uint16_t FULL9 = 0x1FFu;
static constexpr int64_t W_SCALE = 1000000LL;

uint16_t ALL_E[N_EDGE];

struct Bit246 {
    uint64_t w[4];
    Bit246() { w[0]=w[1]=w[2]=w[3]=0; }
    inline void set(int i) { w[i>>6] |= (1ULL << (i&63)); }
    inline void clr(int i) { w[i>>6] &= ~(1ULL << (i&63)); }
    inline bool test(int i) const { return (w[i>>6] >> (i&63)) & 1ULL; }
    inline bool empty() const { return (w[0]|w[1]|w[2]|w[3]) == 0; }
    inline int first() const {
        for (int k=0;k<4;++k) if (w[k]) return (k<<6)+__builtin_ctzll(w[k]);
        return -1;
    }
    inline int popcnt() const {
        return __builtin_popcountll(w[0])+__builtin_popcountll(w[1])+
               __builtin_popcountll(w[2])+__builtin_popcountll(w[3]);
    }
};

struct UState {
    std::vector<uint16_t> u1, u2;
};

static inline bool can_add(uint16_t e, const UState& st, int min_inter4) {
    bool is4 = (pop9(e) == 4);
    for (uint16_t x : st.u1) {
        if (pop9((uint16_t)(e | x)) > 7) return false;
        if (is4 && pop9(x) == 4 && pop9((uint16_t)(e & x)) < min_inter4) return false;
    }
    for (uint16_t x : st.u2) if ((uint16_t)(e | x) == FULL9) return false;
    return true;
}

static UState extend_ustate(const UState& st, uint16_t e) {
    UState ns;
    ns.u1 = st.u1;
    bool dup = false;
    for (uint16_t x : ns.u1) if (x == e) { dup = true; break; }
    if (!dup) ns.u1.push_back(e);
    uint64_t seen[8] = {0};
    for (uint16_t x : st.u2) {
        seen[x >> 6] |= (1ULL << (x & 63));
        ns.u2.push_back(x);
    }
    for (uint16_t x : st.u1) {
        uint16_t m = (uint16_t)(x | e);
        uint64_t b = 1ULL << (m & 63);
        if (!(seen[m >> 6] & b)) { seen[m >> 6] |= b; ns.u2.push_back(m); }
    }
    return ns;
}

static inline int64_t comp_W_int(uint16_t e, const int64_t W[9]) {
    int64_t c = 0; uint16_t comp = (uint16_t)(FULL9 ^ e);
    while (comp) { c += W[__builtin_ctz(comp)]; comp &= (uint16_t)(comp-1); }
    return c;
}

static bool extract_clause_int(const int64_t W[9], const std::vector<uint16_t>& ch, const Bit246& cand, std::vector<int>& out) {
    int64_t S = 0;
    for (int i=0;i<9;++i) { if (W[i]<0) return false; S += W[i]; }
    if (S<=0) return false;
    int64_t rhs = THR_Q * S;
    for (int i=0;i<9;++i) if (THR_P*(S-W[i]) <= rhs) return false;
    for (uint16_t e : ch) if (THR_P*comp_W_int(e, W) <= rhs) return false;
    out.clear();
    for (int k=0;k<4;++k) {
        uint64_t b = cand.w[k];
        while (b) {
            int idx = (k<<6)|__builtin_ctzll(b);
            if (THR_P*comp_W_int(ALL_E[idx], W) <= rhs) out.push_back(idx);
            b &= b-1;
        }
    }
    return true;
}

static bool extract_from_double(const double w[9], const std::vector<uint16_t>& ch, const Bit246& cand, std::vector<int>& out) {
    double mx = 0.0;
    for (int i=0;i<9;++i) { if (!(w[i]>=0.0)) return false; if (w[i]>mx) mx=w[i]; }
    if (mx <= 1e-15) return false;
    int64_t W[9]; double sc = (double)W_SCALE / mx;
    for (int i=0;i<9;++i) { int64_t wi=(int64_t)(w[i]*sc+0.5); W[i]=wi<0?0:wi; }
    return extract_clause_int(W, ch, cand, out);
}

static void mwu_shrink(const std::vector<uint16_t>& ch, const Bit246& cand, double w[9], int iters,
                       bool& has_c, std::vector<int>& best_c, std::vector<int>& tmp_c) {
    const double tgt = 1.0 - 1.0 / THR_F;
    uint16_t ce[N_EDGE]; int nc = 0;
    for (int k=0;k<4;++k) { uint64_t b=cand.w[k]; while (b) { ce[nc++]=ALL_E[(k<<6)|__builtin_ctzll(b)]; b&=b-1; } }
    for (int it=0;it<iters;++it) {
        double sw=0; for (int i=0;i<9;++i) sw+=w[i];
        double inv=1.0/sw; for (int i=0;i<9;++i) w[i]*=inv;
        double mch=0; uint16_t wch=0;
        for (int i=0;i<9;++i) if (w[i]>mch) { mch=w[i]; wch=(uint16_t)(1u<<i); }
        for (uint16_t e : ch) {
            double wt=0; uint16_t m=e; while (m) { wt+=w[__builtin_ctz(m)]; m&=(uint16_t)(m-1); }
            if (wt>mch) { mch=wt; wch=e; }
        }
        double step = 0.35 / (1.0 + 0.05 * it);
        if (mch >= tgt - 5e-5) {
            double f = std::exp(-step); uint16_t m=wch;
            while (m) { w[__builtin_ctz(m)]*=f; m&=(uint16_t)(m-1); }
        } else {
            if (extract_from_double(w, ch, cand, tmp_c)) {
                if (!has_c || tmp_c.size() < best_c.size()) { best_c=tmp_c; has_c=true; if (best_c.empty()) return; }
            }
            double mca=0; uint16_t wca=0; double vg[9]={0}; int nv=0;
            for (int j=0;j<nc;++j) {
                uint16_t e=ce[j]; double wt=0; uint16_t m=e;
                while (m) { wt+=w[__builtin_ctz(m)]; m&=(uint16_t)(m-1); }
                if (wt>mca) { mca=wt; wca=e; }
                if (wt >= tgt - 2e-4) { ++nv; uint16_t m2=e; while (m2) { vg[__builtin_ctz(m2)]+=1.0; m2&=(uint16_t)(m2-1); } }
            }
            if (nv==0) {
                if (extract_from_double(w, ch, cand, tmp_c)) {
                    if (!has_c || tmp_c.size() < best_c.size()) { best_c=tmp_c; has_c=true; }
                }
                return;
            }
            if (it&1) { double f=std::exp(-step*0.7); uint16_t m=wca; while (m) { w[__builtin_ctz(m)]*=f; m&=(uint16_t)(m-1); } }
            else {
                double mg=1e-9; for (int i=0;i<9;++i) if (vg[i]>mg) mg=vg[i];
                for (int i=0;i<9;++i) if (vg[i]>0) w[i]*=std::exp(-step*0.8*(vg[i]/mg));
            }
        }
    }
    if (extract_from_double(w, ch, cand, tmp_c)) {
        if (!has_c || tmp_c.size() < best_c.size()) { best_c=tmp_c; has_c=true; }
    }
}

static inline bool fast_prune(const std::vector<uint16_t>& ch, const Bit246& cand) {
    uint16_t supp4 = 0, inter4 = FULL9;
    for (uint16_t e : ch) if (pop9(e)==4) { supp4|=e; inter4&=e; }
    for (int k=0;k<2;++k) {
        uint64_t b = cand.w[k];
        if (k==1) b &= ((1ULL<<62)-1ULL); // 64 + 62 = 126
        while (b) { uint16_t e = ALL_E[(k<<6)|__builtin_ctzll(b)]; supp4|=e; inter4&=e; b&=b-1; }
    }
    // Star-Killing: 8/5 < P/Q
    if (inter4 != 0 && 8LL * THR_Q < 5LL * THR_P) return true;
    // 4-set support s: W=3 on supp4, W=4 outside => S = 36 - s, comp >= 24 - s => LP <= (36-s)/(24-s)
    int64_t s = pop9(supp4);
    if ((36LL - s) * THR_Q < (24LL - s) * THR_P) return true;
    return false;
}

std::atomic<uint64_t> G_NODES(0), G_PFAST(0), G_PDUAL(0), G_FB(0), G_SURV(0);
std::mutex G_MTX;
std::ofstream G_SURV_OUT;

struct State {
    std::vector<uint16_t> ch, cm;
    UState st;
    Bit246 cand;
    int min_inter4, depth;
};

static State apply_pick(const State& s, int pick, const Bit246& base) {
    State ns; ns.min_inter4 = s.min_inter4; ns.depth = s.depth + 1;
    uint16_t e = ALL_E[pick];
    ns.ch = s.ch; ns.cm = s.cm; ns.ch.push_back(e); ns.cm.push_back(e);
    ns.st = extend_ustate(s.st, e); ns.cand = base;
    for (int k=0;k<4;++k) {
        uint64_t b = ns.cand.w[k];
        while (b) {
            int idx = (k<<6)|__builtin_ctzll(b);
            uint16_t f = ALL_E[idx];
            if ((f & e) == f) { ns.ch.push_back(f); ns.cand.clr(idx); }
            else if (!can_add(f, ns.st, ns.min_inter4)) ns.cand.clr(idx);
            b &= b-1;
        }
    }
    return ns;
}

static void dfs(const State& s, int split_depth, std::vector<State>* jobs) {
    G_NODES.fetch_add(1, std::memory_order_relaxed);
    if (fast_prune(s.ch, s.cand)) { G_PFAST.fetch_add(1, std::memory_order_relaxed); return; }

    bool has_c=false; std::vector<int> cl, tmp;
    uint16_t s4 = 0; for (uint16_t e : s.ch) if (pop9(e)==4) s4 |= e;
    double w1[9]; for (int i=0;i<9;++i) w1[i] = ((s4>>i)&1) ? 1.0 : 1.4;
    mwu_shrink(s.ch, s.cand, w1, (s.depth<=2?160:65), has_c, cl, tmp);
    if (has_c && cl.empty()) { G_PDUAL.fetch_add(1, std::memory_order_relaxed); return; }
    if (!has_c || cl.size() > 4) {
        double w2[9]; for (int i=0;i<9;++i) w2[i] = 1.0;
        mwu_shrink(s.ch, s.cand, w2, (s.depth<=2?160:65), has_c, cl, tmp);
        if (has_c && cl.empty()) { G_PDUAL.fetch_add(1, std::memory_order_relaxed); return; }
    }
    if (!has_c || s.cand.empty()) {
        double w3[9]; for (int i=0;i<9;++i) w3[i] = 1.0 + 0.03*i;
        mwu_shrink(s.ch, s.cand, w3, 400, has_c, cl, tmp);
        if (has_c && cl.empty()) { G_PDUAL.fetch_add(1, std::memory_order_relaxed); return; }
    }
    if (s.cand.empty()) {
        G_SURV.fetch_add(1, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lk(G_MTX);
        if (G_SURV_OUT.is_open()) {
            for (size_t i=0;i<s.ch.size();++i) { if (i) G_SURV_OUT<<' '; G_SURV_OUT<<s.ch[i]; }
            G_SURV_OUT<<'\n'; G_SURV_OUT.flush();
        }
        return;
    }
    if (jobs && s.depth >= split_depth) { jobs->push_back(s); return; }
    if (!has_c) {
        G_FB.fetch_add(1, std::memory_order_relaxed);
        int pick = s.cand.first(); Bit246 rem = s.cand; rem.clr(pick);
        if (can_add(ALL_E[pick], s.st, s.min_inter4)) dfs(apply_pick(s, pick, rem), split_depth, jobs);
        State ex = s; ex.cand = rem; ex.depth = s.depth + 1;
        dfs(ex, split_depth, jobs);
        return;
    }
    std::sort(cl.begin(), cl.end(), [&](int a, int b) { return pop9(ALL_E[a]) > pop9(ALL_E[b]); });
    Bit246 cur = s.cand;
    for (int pick : cl) {
        cur.clr(pick);
        if (!can_add(ALL_E[pick], s.st, s.min_inter4)) continue;
        dfs(apply_pick(s, pick, cur), split_depth, jobs);
    }
}

int main(int argc, char** argv) {
    if (argc>=3) { THR_P=std::atoll(argv[1]); THR_Q=std::atoll(argv[2]); THR_F=(double)THR_P/(double)THR_Q; }
    if (argc>=4) G_SURV_OUT.open(argv[3]);
    int idx=0;
    for (int a=0;a<9;++a) for (int b=a+1;b<9;++b) for (int c=b+1;c<9;++c) for (int d=c+1;d<9;++d)
        ALL_E[idx++]=(uint16_t)((1u<<a)|(1u<<b)|(1u<<c)|(1u<<d));
    for (int a=0;a<9;++a) for (int b=a+1;b<9;++b) for (int c=b+1;c<9;++c)
        ALL_E[idx++]=(uint16_t)((1u<<a)|(1u<<b)|(1u<<c));
    for (int a=0;a<9;++a) for (int b=a+1;b<9;++b)
        ALL_E[idx++]=(uint16_t)((1u<<a)|(1u<<b));

    auto m4=[](int a,int b,int c,int d){ return (uint16_t)((1u<<a)|(1u<<b)|(1u<<c)|(1u<<d)); };
    struct Case { const char* name; std::vector<uint16_t> init; int min_i4; };
    std::vector<Case> cases = {
        {"Case3",    {m4(0,1,2,3), m4(0,1,2,4), m4(0,1,3,4)}, 3},
        {"Case2A",   {m4(0,1,2,3), m4(0,1,4,5), m4(2,3,4,5)}, 2},
        {"Case2Bi",  {m4(0,1,2,3), m4(0,1,4,5), m4(0,2,4,6)}, 2},
        {"Case2Bii", {m4(0,1,2,3), m4(0,1,4,5), m4(0,2,3,4)}, 2},
        {"Case1B",   {m4(0,1,2,3), m4(0,4,5,6), m4(1,2,4,7)}, 1},
        {"Case1D",   {m4(0,1,2,3), m4(0,4,5,6), m4(1,2,4,5)}, 1},
        {"Case1E",   {m4(0,1,2,3), m4(0,4,5,6), m4(1,2,3,4)}, 1},
    };
    std::printf("=== Exact 64-Bit Integer-Certified b=9, t=3, max|E|<=4 Prover (24-Thread) ===\n");
    std::printf("Threshold: P/Q = %lld / %lld = %.6f\n", (long long)THR_P, (long long)THR_Q, THR_F);
    auto t0 = std::chrono::steady_clock::now();
    for (auto& cs : cases) {
        auto tc = std::chrono::steady_clock::now();
        uint64_t n0=G_NODES.load(), pf0=G_PFAST.load(), pd0=G_PDUAL.load(), fb0=G_FB.load(), sv0=G_SURV.load();
        State root; root.min_inter4 = cs.min_i4; root.depth = 0;
        for (uint16_t e : cs.init) { root.ch.push_back(e); root.cm.push_back(e); root.st = extend_ustate(root.st, e); }
        for (int i=0;i<N_EDGE;++i) {
            uint16_t f = ALL_E[i];
            bool dup=false, sub=false;
            for (uint16_t e : root.cm) { if (f==e) dup=true; else if ((f&e)==f) sub=true; }
            if (dup) continue;
            if (sub) { root.ch.push_back(f); continue; }
            if (can_add(f, root.st, root.min_inter4)) root.cand.set(i);
        }
        int ic = root.cand.popcnt();
        std::vector<State> jobs;
        dfs(root, 2, &jobs);
        std::atomic<size_t> nj(0);
        std::vector<std::thread> ths;
        for (int t=0;t<24;++t) ths.emplace_back([&](){ while (true) { size_t j=nj.fetch_add(1); if (j>=jobs.size()) break; dfs(jobs[j], 999999, nullptr); } });
        for (auto& th : ths) th.join();
        double sec = std::chrono::duration<double>(std::chrono::steady_clock::now()-tc).count();
        std::printf("  [TASK %-10s] cand=%3d jobs=%4zu | nodes=%8llu pfast=%6llu pdual=%8llu fb=%5llu surv=%4llu | %.3fs\n",
                    cs.name, ic, jobs.size(),
                    (unsigned long long)(G_NODES.load()-n0), (unsigned long long)(G_PFAST.load()-pf0),
                    (unsigned long long)(G_PDUAL.load()-pd0), (unsigned long long)(G_FB.load()-fb0),
                    (unsigned long long)(G_SURV.load()-sv0), sec);
    }
    double tot = std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    std::printf("=== DONE in %.3fs | TOTAL nodes=%llu pfast=%llu pdual=%llu fb=%llu survivors=%llu ===\n",
                tot, (unsigned long long)G_NODES.load(), (unsigned long long)G_PFAST.load(),
                (unsigned long long)G_PDUAL.load(), (unsigned long long)G_FB.load(), (unsigned long long)G_SURV.load());
    return 0;
}
