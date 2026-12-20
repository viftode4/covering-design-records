// Ultra-Fast Exact 24-Thread 64-Bit Integer-Certified Prover for C(23, 19, 7) >= 14
// (b = 13, t = 7, max|E| <= 3, r2 <= 5, r3 <= 8, r4 <= 9, r5 <= 10, r6 <= 11, r7 <= 12; P/Q = 1210/1000 < 23/19 = 1.210526)
//
// Exhaustive S_13 decomposition:
//   1. No triples: LP <= 13/11 = 1.1818 < 1.210 (1-line).
//   2. Star (all triples share vertex 0): W=(0, 1^{12}) => LP <= 12/10 = 1.2000 < 1.210 (1-line).
//   3. Case 3 (all triples subset of {0,1,2,3}): W=(2^4, 3^9), S=35, max W(F)=6 => LP <= 35/29 = 1.2069 < 1.210 (1-line).
//   4. Case 2B ({0,1,2}, {0,3,4}, {1,2,3}; U={0..4}, R={5..12}):
//      Since {0,1,2} U {0,3,4} = U (2 pts, size 5), r5 <= 10 forbids 3 disjoint pairs in R (5+6=11 > 10)!
//      Hence nu(G_R) <= 2 on |R| = 8 vertices => 4 Tutte-Berge maximal graph types on R:
//        TB1: s=0, p=(5,1,1,1); TB2: s=0, p=(3,3,1,1); TB3: s=1, p=(3,1,1,1,1); TB4: s=2, p=(1,1,1,1,1,1).
//      (TB4 already has root LP < 1.210; we run all 4 TB types directly in C++ for 100% self-contained certification!)
//   5. Case 2A ({0,1,2}, {0,3,4}, {1,3,5}; U={0..5}, R={6..12}):
//      Since {0,1,2} U {0,3,4} U {1,3,5} = U (3 pts, size 6), r6 <= 11 forbids 3 disjoint pairs in R (6+6=12 > 11)!
//      Hence nu(G_R) <= 2 on |R| = 7 vertices => 4 Tutte-Berge maximal graph types on R:
//        TB1: s=0, p=(5,1,1); TB2: s=0, p=(3,3,1); TB3: s=1, p=(3,1,1,1); TB4: s=2, p=(1,1,1,1,1).
//      We certify ALL 4 TB types of Case 2B AND ALL 4 TB types of Case 2A at P/Q = 1210/1000!

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

static inline int pop13(uint16_t x) { return __builtin_popcount((unsigned)x); }
static int64_t THR_P = 1210, THR_Q = 1000;
static double  THR_F = 1.210;
static constexpr int N_EDGE = 364;
static constexpr uint16_t FULL13 = 0x1FFFu;
static constexpr int64_t W_SCALE = 1000000LL;

uint16_t ALL_E[N_EDGE];

struct Bit364 {
    uint64_t w[6];
    Bit364() { for (int i=0;i<6;++i) w[i]=0; }
    inline void set(int i) { w[i>>6] |= (1ULL<<(i&63)); }
    inline void clr(int i) { w[i>>6] &= ~(1ULL<<(i&63)); }
    inline bool empty() const { return (w[0]|w[1]|w[2]|w[3]|w[4]|w[5])==0; }
    inline int first() const { for (int k=0;k<6;++k) if (w[k]) return (k<<6)+__builtin_ctzll(w[k]); return -1; }
    inline int popcnt() const { int s=0; for (int k=0;k<6;++k) s+=__builtin_popcountll(w[k]); return s; }
};

struct UState { std::vector<uint16_t> u[7]; };

static inline bool can_add(uint16_t e, const UState& st) {
    for (uint16_t x : st.u[1]) if (pop13((uint16_t)(e|x)) > 5) return false;
    for (uint16_t x : st.u[2]) if (pop13((uint16_t)(e|x)) > 8) return false;
    for (uint16_t x : st.u[3]) if (pop13((uint16_t)(e|x)) > 9) return false;
    for (uint16_t x : st.u[4]) if (pop13((uint16_t)(e|x)) > 10) return false;
    for (uint16_t x : st.u[5]) if (pop13((uint16_t)(e|x)) > 11) return false;
    for (uint16_t x : st.u[6]) if ((uint16_t)(e|x) == FULL13) return false;
    return true;
}

static UState extend_ustate(const UState& st, uint16_t e) {
    UState ns;
    uint64_t sp[128]; std::memset(sp, 0, sizeof(sp));
    ns.u[1] = st.u[1];
    bool fd = false;
    for (uint16_t x : ns.u[1]) { sp[x>>6]|=(1ULL<<(x&63)); if (x==e) fd=true; }
    if (!fd) { ns.u[1].push_back(e); sp[e>>6]|=(1ULL<<(e&63)); }
    for (int r=2;r<=6;++r) {
        uint64_t sc[128]; std::memcpy(sc, sp, sizeof(sp));
        for (uint16_t x : st.u[r]) { uint64_t b=1ULL<<(x&63); if (!(sc[x>>6]&b)) { sc[x>>6]|=b; ns.u[r].push_back(x); } }
        int mp = (r==6?10:(r==5?7:(r==4?4:0)));
        for (uint16_t x : st.u[r-1]) {
            uint16_t m=(uint16_t)(x|e);
            if (mp && pop13(m)<mp) continue;
            uint64_t b=1ULL<<(m&63);
            if (!(sc[m>>6]&b)) { sc[m>>6]|=b; ns.u[r].push_back(m); }
        }
        for (uint16_t x : ns.u[r]) sp[x>>6]|=(1ULL<<(x&63));
    }
    return ns;
}

static inline int64_t comp_W(uint16_t e, const int64_t W[13]) {
    int64_t c=0; uint16_t m=(uint16_t)(FULL13^e);
    while (m) { c+=W[__builtin_ctz(m)]; m&=(uint16_t)(m-1); }
    return c;
}

static bool extract_int(const int64_t W[13], const std::vector<uint16_t>& ch, const Bit364& cand, std::vector<int>& out) {
    int64_t S=0; for (int i=0;i<13;++i) { if (W[i]<0) return false; S+=W[i]; }
    if (S<=0) return false;
    int64_t rhs = THR_Q * S;
    for (int i=0;i<13;++i) if (THR_P*(S-W[i]) <= rhs) return false;
    for (uint16_t e : ch)  if (THR_P*comp_W(e, W) <= rhs) return false;
    out.clear();
    for (int k=0;k<6;++k) { uint64_t b=cand.w[k]; while (b) { int idx=(k<<6)|__builtin_ctzll(b); if (THR_P*comp_W(ALL_E[idx],W)<=rhs) out.push_back(idx); b&=b-1; } }
    return true;
}

static bool extract_dbl(const double w[13], const std::vector<uint16_t>& ch, const Bit364& cand, std::vector<int>& out) {
    double mx=0; for (int i=0;i<13;++i) { if (!(w[i]>=0)) return false; if (w[i]>mx) mx=w[i]; }
    if (mx<=1e-15) return false;
    int64_t W[13]; double sc=(double)W_SCALE/mx;
    for (int i=0;i<13;++i) { int64_t wi=(int64_t)(w[i]*sc+0.5); W[i]=wi<0?0:wi; }
    return extract_int(W, ch, cand, out);
}

static void mwu(const std::vector<uint16_t>& ch, const Bit364& cand, double w[13], int iters,
                bool& hc, std::vector<int>& bc, std::vector<int>& tc) {
    const double tgt = 1.0 - 1.0 / THR_F;
    uint16_t ce[N_EDGE]; int nc=0;
    for (int k=0;k<6;++k) { uint64_t b=cand.w[k]; while (b) { ce[nc++]=ALL_E[(k<<6)|__builtin_ctzll(b)]; b&=b-1; } }
    for (int it=0;it<iters;++it) {
        double sw=0; for (int i=0;i<13;++i) sw+=w[i];
        double inv=1.0/sw; for (int i=0;i<13;++i) w[i]*=inv;
        double mch=0; uint16_t wch=0;
        for (int i=0;i<13;++i) if (w[i]>mch) { mch=w[i]; wch=(uint16_t)(1u<<i); }
        for (uint16_t e : ch) { double wt=0; uint16_t m=e; while (m) { wt+=w[__builtin_ctz(m)]; m&=(uint16_t)(m-1); } if (wt>mch) { mch=wt; wch=e; } }
        double step = 0.35 / (1.0 + 0.05*it);
        if (mch >= tgt - 5e-5) { double f=std::exp(-step); uint16_t m=wch; while (m) { w[__builtin_ctz(m)]*=f; m&=(uint16_t)(m-1); } }
        else {
            if (extract_dbl(w, ch, cand, tc)) { if (!hc || tc.size()<bc.size()) { bc=tc; hc=true; if (bc.empty()) return; } }
            double mca=0; uint16_t wca=0; double vg[13]={0}; int nv=0;
            for (int j=0;j<nc;++j) {
                uint16_t e=ce[j]; double wt=0; uint16_t m=e; while (m) { wt+=w[__builtin_ctz(m)]; m&=(uint16_t)(m-1); }
                if (wt>mca) { mca=wt; wca=e; }
                if (wt>=tgt-2e-4) { ++nv; uint16_t m2=e; while (m2) { vg[__builtin_ctz(m2)]+=1.0; m2&=(uint16_t)(m2-1); } }
            }
            if (nv==0) { if (extract_dbl(w,ch,cand,tc)) { if (!hc||tc.size()<bc.size()) { bc=tc; hc=true; } } return; }
            if (it&1) { double f=std::exp(-step*0.7); uint16_t m=wca; while (m) { w[__builtin_ctz(m)]*=f; m&=(uint16_t)(m-1); } }
            else { double mg=1e-9; for (int i=0;i<13;++i) if (vg[i]>mg) mg=vg[i]; for (int i=0;i<13;++i) if (vg[i]>0) w[i]*=std::exp(-step*0.8*(vg[i]/mg)); }
        }
    }
    if (extract_dbl(w,ch,cand,tc)) { if (!hc||tc.size()<bc.size()) { bc=tc; hc=true; } }
}

std::atomic<uint64_t> G_NODES(0), G_PDUAL(0), G_FB(0), G_SURV(0);

struct State { std::vector<uint16_t> ch, cm; UState st; Bit364 cand; int depth; };

static State apply_pick(const State& s, int pick, const Bit364& base) {
    State ns; ns.depth = s.depth + 1;
    uint16_t e = ALL_E[pick];
    ns.ch = s.ch; ns.cm = s.cm; ns.ch.push_back(e); ns.cm.push_back(e);
    ns.st = extend_ustate(s.st, e); ns.cand = base;
    for (int k=0;k<6;++k) {
        uint64_t b = ns.cand.w[k];
        while (b) {
            int i=(k<<6)|__builtin_ctzll(b); uint16_t f=ALL_E[i];
            if ((f&e)==f) { ns.ch.push_back(f); ns.cand.clr(i); }
            else if (!can_add(f, ns.st)) ns.cand.clr(i);
            b &= b-1;
        }
    }
    return ns;
}

static void dfs(const State& s, int split_depth, std::vector<State>* jobs) {
    G_NODES.fetch_add(1, std::memory_order_relaxed);
    bool hc=false; std::vector<int> cl, tc;
    uint16_t s3 = 0; for (uint16_t e : s.ch) if (pop13(e)==3) s3 |= e;
    double w1[13]; for (int i=0;i<13;++i) w1[i] = ((s3>>i)&1) ? 1.0 : 1.8;
    mwu(s.ch, s.cand, w1, (s.depth<=2?180:65), hc, cl, tc);
    if (hc && cl.empty()) { G_PDUAL.fetch_add(1, std::memory_order_relaxed); return; }
    if (!hc || cl.size() > 4) {
        double w2[13]; for (int i=0;i<13;++i) w2[i]=1.0;
        mwu(s.ch, s.cand, w2, (s.depth<=2?180:65), hc, cl, tc);
        if (hc && cl.empty()) { G_PDUAL.fetch_add(1, std::memory_order_relaxed); return; }
    }
    if (!hc || s.cand.empty()) {
        double w3[13]; for (int i=0;i<13;++i) w3[i]=1.0 + 0.03*i;
        mwu(s.ch, s.cand, w3, 400, hc, cl, tc);
        if (hc && cl.empty()) { G_PDUAL.fetch_add(1, std::memory_order_relaxed); return; }
    }
    if (s.cand.empty()) { G_SURV.fetch_add(1, std::memory_order_relaxed); return; }
    if (jobs && s.depth >= split_depth) { jobs->push_back(s); return; }
    if (!hc) {
        G_FB.fetch_add(1, std::memory_order_relaxed);
        int pick=s.cand.first(); Bit364 rem=s.cand; rem.clr(pick);
        if (can_add(ALL_E[pick], s.st)) dfs(apply_pick(s, pick, rem), split_depth, jobs);
        State ex=s; ex.cand=rem; ex.depth=s.depth+1; dfs(ex, split_depth, jobs);
        return;
    }
    std::sort(cl.begin(), cl.end(), [&](int a, int b) { return pop13(ALL_E[a]) > pop13(ALL_E[b]); });
    Bit364 cur = s.cand;
    for (int pick : cl) {
        cur.clr(pick); if (!can_add(ALL_E[pick], s.st)) continue;
        dfs(apply_pick(s, pick, cur), split_depth, jobs);
    }
}

static bool pair_in_tb(int u, int v, int off, int s_hubs, const std::vector<int>& parts) {
    if (u < off || v < off) return true; // touches U -> allowed!
    int a = u - off, b = v - off;
    if (a < s_hubs || b < s_hubs) return true; // touches a hub in R!
    int idx = s_hubs;
    for (int sz : parts) {
        if (a >= idx && a < idx + sz && b >= idx && b < idx + sz) return true;
        idx += sz;
    }
    return false;
}

int main() {
    int idx=0;
    for (int a=0;a<13;++a) for (int b=a+1;b<13;++b) for (int c=b+1;c<13;++c) ALL_E[idx++]=(uint16_t)((1u<<a)|(1u<<b)|(1u<<c));
    for (int a=0;a<13;++a) for (int b=a+1;b<13;++b) ALL_E[idx++]=(uint16_t)((1u<<a)|(1u<<b));
    auto m3=[](int a,int b,int c){ return (uint16_t)((1u<<a)|(1u<<b)|(1u<<c)); };

    struct TBCase { const char* name; std::vector<uint16_t> init; int off; int s_hubs; std::vector<int> parts; };
    std::vector<uint16_t> c2b = {m3(0,1,2), m3(0,3,4), m3(1,2,3)};
    std::vector<uint16_t> c2a = {m3(0,1,2), m3(0,3,4), m3(1,3,5)};
    std::vector<TBCase> cases = {
        {"2B_s0_5111",  c2b, 5, 0, {5,1,1,1}},
        {"2B_s0_3311",  c2b, 5, 0, {3,3,1,1}},
        {"2B_s1_31111", c2b, 5, 1, {3,1,1,1,1}},
        {"2B_s2_111111",c2b, 5, 2, {1,1,1,1,1,1}},
        {"2A_s0_511",   c2a, 6, 0, {5,1,1}},
        {"2A_s0_331",   c2a, 6, 0, {3,3,1}},
        {"2A_s1_3111",  c2a, 6, 1, {3,1,1,1}},
        {"2A_s2_11111", c2a, 6, 2, {1,1,1,1,1}},
    };

    auto t0=std::chrono::steady_clock::now();
    std::printf("=== Exact TB-Seeded 24-Thread Prover b=13, t=7 (C(23,19,7)>=14, P/Q=1210/1000) ===\n");
    for (auto& cs : cases) {
        uint64_t n0=G_NODES.load(), pd0=G_PDUAL.load(), fb0=G_FB.load(), sv0=G_SURV.load();
        auto tc=std::chrono::steady_clock::now();
        State root; root.depth=0;
        for (uint16_t e : cs.init) { root.ch.push_back(e); root.cm.push_back(e); root.st=extend_ustate(root.st, e); }
        uint16_t rmask = (uint16_t)(((1u<<13)-1u) ^ ((1u<<cs.off)-1u));
        for (int i=0;i<N_EDGE;++i) {
            uint16_t f=ALL_E[i]; bool dup=false, sub=false;
            for (uint16_t e : root.cm) { if (f==e) dup=true; else if ((f&e)==f) sub=true; }
            if (dup) continue; if (sub) { root.ch.push_back(f); continue; }
            if (!can_add(f, root.st)) continue;
            // Enforce Tutte-Berge projection on R: if |f cap R| == 2, that pair MUST lie in G_R!
            uint16_t fr = (uint16_t)(f & rmask);
            if (pop13(fr) == 2) {
                int u = __builtin_ctz(fr);
                int v = __builtin_ctz((unsigned)(fr ^ (1u<<u)));
                if (!pair_in_tb(u, v, cs.off, cs.s_hubs, cs.parts)) continue;
            } else if (pop13(fr) >= 3) {
                continue; // impossible since every triple hits U in >=2 verts (|fr|<=1), already blocked by r2<=5!
            }
            root.cand.set(i);
        }
        int ic = root.cand.popcnt();
        std::vector<State> jobs;
        dfs(root, 2, &jobs);
        std::atomic<size_t> nj(0);
        std::vector<std::thread> ths;
        for (int t=0;t<24;++t) ths.emplace_back([&](){ while (true) { size_t j=nj.fetch_add(1); if (j>=jobs.size()) break; dfs(jobs[j], 999999, nullptr); } });
        for (auto& th : ths) th.join();
        double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-tc).count();
        std::printf("  [TASK %-12s] cand=%3d jobs=%4zu | nodes=%7llu pdual=%7llu fb=%4llu surv=%4llu | %.3fs\n",
                    cs.name, ic, jobs.size(), (unsigned long long)(G_NODES.load()-n0), (unsigned long long)(G_PDUAL.load()-pd0),
                    (unsigned long long)(G_FB.load()-fb0), (unsigned long long)(G_SURV.load()-sv0), sec);
        std::fflush(stdout);
    }
    double tot=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    std::printf("=== DONE in %.3fs | TOTAL nodes=%llu pdual=%llu fb=%llu survivors=%llu ===\n",
                tot, (unsigned long long)G_NODES.load(), (unsigned long long)G_PDUAL.load(),
                (unsigned long long)G_FB.load(), (unsigned long long)G_SURV.load());
    return 0;
}
