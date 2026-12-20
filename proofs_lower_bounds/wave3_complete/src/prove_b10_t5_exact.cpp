// Exact 64-Bit Integer-Certified b=10, t=5, max|E|<=3, r2<=5 Prover
// Target: C(33, 25, 5) >= 11 (v/k = 33/25 = 1.320000; pure Schonheim r1..r5!)
// Union limits: r1<=3, r2<=5 (all triples pairwise intersect!), r3<=7, r4<=8, r5<=9.
// Exhaustive S_10 decomposition:
//   - No triples: LP <= 10/8 = 1.25 < 1.32
//   - Star of triples: LP <= 9/7 = 1.2857 < 1.32
//   - Case 3 (all 2-intersecting, non-star => supp<=4): LP <= 26/20 = 1.30 < 1.32
//   - Case 2B ({0,1,2}, {0,3,4}, {1,2,3}) & Case 2A ({0,1,2}, {0,3,4}, {1,3,5})

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

static inline int pop10(uint16_t x) { return __builtin_popcount((unsigned)x); }
static int64_t THR_P = 1319, THR_Q = 1000;
static double  THR_F = 1.319;
static constexpr int N_TRIPLE = 120; // C(10,3)
static constexpr int N_PAIR   = 45;  // C(10,2)
static constexpr int N_EDGE   = 165;
static constexpr uint16_t FULL10 = 0x3FFu;
static constexpr int64_t W_SCALE = 1000000LL;

uint16_t ALL_E[N_EDGE];

struct Bit165 {
    uint64_t w[3];
    Bit165() { w[0]=w[1]=w[2]=0; }
    inline void set(int i) { w[i>>6] |= (1ULL << (i&63)); }
    inline void clr(int i) { w[i>>6] &= ~(1ULL << (i&63)); }
    inline bool test(int i) const { return (w[i>>6] >> (i&63)) & 1ULL; }
    inline bool empty() const { return (w[0]|w[1]|w[2]) == 0; }
    inline int first() const {
        for (int k=0;k<3;++k) if (w[k]) return (k<<6)+__builtin_ctzll(w[k]);
        return -1;
    }
    inline int popcnt() const {
        return __builtin_popcountll(w[0])+__builtin_popcountll(w[1])+__builtin_popcountll(w[2]);
    }
};

struct UState { std::vector<uint16_t> u[5]; }; // u[1]..u[4]

static inline bool can_add(uint16_t e, const UState& st) {
    for (uint16_t x : st.u[1]) if (pop10((uint16_t)(e|x)) > 5) return false;
    for (uint16_t x : st.u[2]) if (pop10((uint16_t)(e|x)) > 7) return false;
    for (uint16_t x : st.u[3]) if (pop10((uint16_t)(e|x)) > 8) return false;
    for (uint16_t x : st.u[4]) if ((uint16_t)(e|x) == FULL10) return false;
    return true;
}

static UState extend_ustate(const UState& st, uint16_t e) {
    UState ns;
    uint64_t seen_prev[16]; std::memset(seen_prev, 0, sizeof(seen_prev));
    ns.u[1] = st.u[1];
    bool found = false;
    for (uint16_t x : ns.u[1]) { seen_prev[x>>6] |= (1ULL<<(x&63)); if (x==e) found=true; }
    if (!found) { ns.u[1].push_back(e); seen_prev[e>>6] |= (1ULL<<(e&63)); }
    for (int r = 2; r <= 4; ++r) {
        uint64_t seen_cur[16]; std::memcpy(seen_cur, seen_prev, sizeof(seen_prev));
        for (uint16_t x : st.u[r]) {
            uint64_t b = 1ULL<<(x&63);
            if (!(seen_cur[x>>6]&b)) { seen_cur[x>>6]|=b; ns.u[r].push_back(x); }
        }
        for (uint16_t x : st.u[r-1]) {
            uint16_t m = (uint16_t)(x|e);
            uint64_t b = 1ULL<<(m&63);
            if (!(seen_cur[m>>6]&b)) { seen_cur[m>>6]|=b; ns.u[r].push_back(m); }
        }
        for (uint16_t x : ns.u[r]) seen_prev[x>>6] |= (1ULL<<(x&63));
    }
    return ns;
}

static inline int64_t comp_W_int(uint16_t e, const int64_t W[10]) {
    int64_t c = 0; uint16_t comp = (uint16_t)(FULL10 ^ e);
    while (comp) { c += W[__builtin_ctz(comp)]; comp &= (uint16_t)(comp-1); }
    return c;
}

static bool extract_clause_int(const int64_t W[10], const std::vector<uint16_t>& ch, const Bit165& cand, std::vector<int>& out) {
    int64_t S = 0;
    for (int i=0;i<10;++i) { if (W[i]<0) return false; S += W[i]; }
    if (S<=0) return false;
    int64_t rhs = THR_Q * S;
    for (int i=0;i<10;++i) if (THR_P*(S-W[i]) <= rhs) return false;
    for (uint16_t e : ch)  if (THR_P*comp_W_int(e, W) <= rhs) return false;
    out.clear();
    for (int k=0;k<3;++k) {
        uint64_t b = cand.w[k];
        while (b) {
            int idx = (k<<6)|__builtin_ctzll(b);
            if (THR_P*comp_W_int(ALL_E[idx], W) <= rhs) out.push_back(idx);
            b &= b-1;
        }
    }
    return true;
}

static bool extract_from_double(const double w[10], const std::vector<uint16_t>& ch, const Bit165& cand, std::vector<int>& out) {
    double mx = 0.0;
    for (int i=0;i<10;++i) { if (!(w[i]>=0.0)) return false; if (w[i]>mx) mx=w[i]; }
    if (mx <= 1e-15) return false;
    int64_t W[10]; double sc = (double)W_SCALE / mx;
    for (int i=0;i<10;++i) { int64_t wi=(int64_t)(w[i]*sc+0.5); W[i]=wi<0?0:wi; }
    return extract_clause_int(W, ch, cand, out);
}

static void mwu_shrink(const std::vector<uint16_t>& ch, const Bit165& cand, double w[10], int iters,
                       bool& has_c, std::vector<int>& best_c, std::vector<int>& tmp_c) {
    const double tgt = 1.0 - 1.0 / THR_F;
    uint16_t ce[N_EDGE]; int nc = 0;
    for (int k=0;k<3;++k) { uint64_t b=cand.w[k]; while (b) { ce[nc++]=ALL_E[(k<<6)|__builtin_ctzll(b)]; b&=b-1; } }
    for (int it=0;it<iters;++it) {
        double sw=0; for (int i=0;i<10;++i) sw+=w[i];
        double inv=1.0/sw; for (int i=0;i<10;++i) w[i]*=inv;
        double mch=0; uint16_t wch=0;
        for (int i=0;i<10;++i) if (w[i]>mch) { mch=w[i]; wch=(uint16_t)(1u<<i); }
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
            double mca=0; uint16_t wca=0; double vg[10]={0}; int nv=0;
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
                double mg=1e-9; for (int i=0;i<10;++i) if (vg[i]>mg) mg=vg[i];
                for (int i=0;i<10;++i) if (vg[i]>0) w[i]*=std::exp(-step*0.8*(vg[i]/mg));
            }
        }
    }
    if (extract_from_double(w, ch, cand, tmp_c)) {
        if (!has_c || tmp_c.size() < best_c.size()) { best_c=tmp_c; has_c=true; }
    }
}

uint64_t NODES=0, PDUAL=0, FB=0, SURV=0;
std::ofstream SURV_OUT;

static void dfs(const std::vector<uint16_t>& ch, const std::vector<uint16_t>& cm, const UState& st, Bit165 cand, int depth) {
    ++NODES;
    bool has_c=false; std::vector<int> cl, tmp;
    double w1[10]; for (int i=0;i<10;++i) w1[i]=1.0;
    mwu_shrink(ch, cand, w1, (depth<=2?200:80), has_c, cl, tmp);
    if (has_c && cl.empty()) { ++PDUAL; return; }
    if (!has_c || cand.empty()) {
        double w2[10]; for (int i=0;i<10;++i) w2[i]=1.0 + 0.05*i;
        mwu_shrink(ch, cand, w2, 400, has_c, cl, tmp);
        if (has_c && cl.empty()) { ++PDUAL; return; }
    }
    if (cand.empty()) {
        ++SURV;
        if (SURV_OUT.is_open()) {
            for (size_t i=0;i<ch.size();++i) { if (i) SURV_OUT<<' '; SURV_OUT<<ch[i]; }
            SURV_OUT<<'\n';
        }
        return;
    }
    if (!has_c) {
        ++FB;
        int pick = cand.first(); cand.clr(pick);
        uint16_t e = ALL_E[pick];
        if (can_add(e, st)) {
            auto ch2=ch; auto cm2=cm; ch2.push_back(e); cm2.push_back(e);
            UState st2 = extend_ustate(st, e); Bit165 c2 = cand;
            for (int k=0;k<3;++k) { uint64_t b=c2.w[k]; while (b) { int idx=(k<<6)|__builtin_ctzll(b); uint16_t f=ALL_E[idx]; if ((f&e)==f) { ch2.push_back(f); c2.clr(idx); } else if (!can_add(f, st2)) c2.clr(idx); b&=b-1; } }
            dfs(ch2, cm2, st2, c2, depth+1);
        }
        dfs(ch, cm, st, cand, depth+1);
        return;
    }
    Bit165 cur = cand;
    for (int pick : cl) {
        cur.clr(pick); uint16_t e = ALL_E[pick];
        if (!can_add(e, st)) continue;
        auto ch2=ch; auto cm2=cm; ch2.push_back(e); cm2.push_back(e);
        UState st2 = extend_ustate(st, e); Bit165 c2 = cur;
        for (int k=0;k<3;++k) { uint64_t b=c2.w[k]; while (b) { int idx=(k<<6)|__builtin_ctzll(b); uint16_t f=ALL_E[idx]; if ((f&e)==f) { ch2.push_back(f); c2.clr(idx); } else if (!can_add(f, st2)) c2.clr(idx); b&=b-1; } }
        dfs(ch2, cm2, st2, c2, depth+1);
    }
}

int main(int argc, char** argv) {
    if (argc>=3) { THR_P=std::atoll(argv[1]); THR_Q=std::atoll(argv[2]); THR_F=(double)THR_P/(double)THR_Q; }
    if (argc>=4) SURV_OUT.open(argv[3]);
    int idx=0;
    for (int a=0;a<10;++a) for (int b=a+1;b<10;++b) for (int c=b+1;c<10;++c) ALL_E[idx++]=(uint16_t)((1u<<a)|(1u<<b)|(1u<<c));
    for (int a=0;a<10;++a) for (int b=a+1;b<10;++b) ALL_E[idx++]=(uint16_t)((1u<<a)|(1u<<b));
    auto m3=[](int a,int b,int c){ return (uint16_t)((1u<<a)|(1u<<b)|(1u<<c)); };
    struct Case { const char* name; std::vector<uint16_t> init; };
    std::vector<Case> cases = {
        {"Case2B", {m3(0,1,2), m3(0,3,4), m3(1,2,3)}},
        {"Case2A", {m3(0,1,2), m3(0,3,4), m3(1,3,5)}},
    };
    std::printf("=== Exact 64-Bit Integer-Certified b=10, t=5, max|E|<=3, r2<=5 Prover ===\n");
    std::printf("Threshold: P/Q = %lld / %lld = %.6f\n", (long long)THR_P, (long long)THR_Q, THR_F);
    auto t0 = std::chrono::steady_clock::now();
    for (auto& cs : cases) {
        uint64_t n0=NODES, pd0=PDUAL, fb0=FB, sv0=SURV;
        auto tc = std::chrono::steady_clock::now();
        UState st; std::vector<uint16_t> ch, cm;
        for (uint16_t e : cs.init) { ch.push_back(e); cm.push_back(e); st = extend_ustate(st, e); }
        Bit165 cand;
        for (int i=0;i<N_EDGE;++i) {
            uint16_t f = ALL_E[i];
            bool dup=false, sub=false;
            for (uint16_t e : cm) { if (f==e) dup=true; else if ((f&e)==f) sub=true; }
            if (dup) continue;
            if (sub) { ch.push_back(f); continue; }
            if (can_add(f, st)) cand.set(i);
        }
        int ic = cand.popcnt();
        dfs(ch, cm, st, cand, 0);
        double sec = std::chrono::duration<double>(std::chrono::steady_clock::now()-tc).count();
        std::printf("  [TASK %-10s] cand=%3d | nodes=%7llu pdual=%7llu fb=%5llu surv=%4llu | %.3fs\n",
                    cs.name, ic, (unsigned long long)(NODES-n0), (unsigned long long)(PDUAL-pd0),
                    (unsigned long long)(FB-fb0), (unsigned long long)(SURV-sv0), sec);
    }
    double tot = std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    std::printf("=== DONE in %.3fs | TOTAL nodes=%llu pdual=%llu fb=%llu survivors=%llu ===\n",
                tot, (unsigned long long)NODES, (unsigned long long)PDUAL, (unsigned long long)FB, (unsigned long long)SURV);
    return 0;
}
