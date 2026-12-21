# Certified Lower Bounds and Fourteen New Exact Covering Numbers Across $`t \in \{4, 5, 6, 7, 8\}`$

**Author:** Minjie Yuan  
**Date:** December 20, 2026  
**Repository / Archive Companion:** `https://github.com/yuanminjie1-max/covering-design-records`  
**Baseline Audited Against:** La Jolla Covering Repository (LJCR, March 1, 2026 freeze) **and** Alfonso Gippini Requeijo, *Links of minimum degree and exact covering numbers*, `arXiv:2610.31696` (October 2026; 25 settled covering numbers refuting $`L \le 10`$ blocks, yielding exact covering numbers $`\le 11`$, together with their complete Schönheim/monotonicity closure).

---

## Abstract

We establish **14 brand-new exact covering numbers** spanning every strength $`t \in \{4, 5, 6, 7, 8\}`$, together with **48 additional net-new lower bounds** (**62 net-new world records total** strictly beyond LJCR 2026 and `arXiv:2610.31696`), plus new infinite exact covering families. Every proof combines elementary combinatorics (Tutte–Berge maximal matching theory, parity obstructions, and complementary slackness) with **pure 64-bit integer-certified Weak LP Duality clause branching** (`P * comp_W > Q * S`, zero floating-point trust), exact rational dual verification, and exact integer linear programming (HiGHS) over all surviving extremal hypergraphs. Every theorem is accompanied by explicit, independently verified 1-based positive-control coverings confirming sharpness.

| Theorem | Regime | Sharp Fractional Ceiling (Positive Control) | New Exact Covering Numbers | Net-New Cells (Direct + Cascade) |
| :--- | :--- | :--- | :--- | :--- |
| **Theorem 1** | $`b=11, t=4, d_{\min} \ge 7`$ | $`37/25 = 1.48`$ (`C(37,25,4)=11`) | **6**: `C(22,15,4)=12` *(1996 open)*, `C(24,16,4)=12`, `C(27,18,4)=12`, `C(28,19,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12` | **37** (9 direct + 28 cascade) |
| **Theorem 2** | $`b=11, t=5, d_{\min} \ge 8`$ | $`25/19 \approx 1.3158`$ (`C(25,19,5)=11`) | **4**: `C(24,18,5)=12`, `C(28,21,5)=12`, `C(29,22,5)=12`, `C(32,24,5)=12` | **17** (5 direct + 12 cascade) |
| **Theorem 3** | $`b=13, t=6`$ | $`5/4 = 1.25`$ (`C(15,12,6)=13`, $`\max \lvert E \rvert \le 3`$) | **2**: `C(24,19,6)=14`, `C(28,22,6)=14` | **6** (2 direct + 4 cascade) |
| **Theorem 4** | $`b=14, t=7 \to t=8`$ | $`17/14 \approx 1.2143`$ (`C(34,28,7)=14`) | **2**: `C(22,18,7)=15`, `C(23,19,8)=19` | **2** (1 direct + 1 cascade) |
| **Total** | **$`t \in \{4,5,6,7,8\}`$** | **All 6 positive controls verified 100%** | **14 Brand-New Exact Optima** | **62 Net-New World Records** |

---

## 1. Unified Dual Complement-Hypergraph Framework & 64-Bit Integer Certification

Let $`\mathcal{B} = \{B_0, \dots, B_{b-1}\}`$ be a $`(v, k, t)`$-covering design on $`[v]`$ with $`b`$ blocks of size $`k`$. For each point $`p \in [v]`$, define its **missing-block set**

$$
E(p) = \lbrace i \in [b] : p \notin B_i \rbrace \subseteq [b].
$$

Let $`\mathcal{H} = ([b], \mathcal{F})`$ be the distinct support hypergraph of $`\{E(p) : p \in [v]\}`$ with point multiplicities $`x_E \in \mathbb{Z}_{\ge 0}`$ ($`\sum_{E \in \mathcal{F}} x_E = v`$).

### Proposition 1 (Covering-to-Union Duality)

> For every $`r \in \{1, \dots, t\}`$ and every choice of $`r`$ edges $`E_1, \dots, E_r \in \mathcal{F}`$ (not necessarily distinct):
>
> $$
> \left|\bigcup_{j=1}^r E_j\right| \le b - C(v - r, k - r, t - r).
> $$
>
> In particular, for $`r = t`$, $`\left|\bigcup_{j=1}^t E_j\right| \le b - 1`$ (no $`t`$ edges cover $`[b]`$), and for $`r = 1`$, $`|E| \le b - C(v-1, k-1, t-1) = b - d_{\min}`$.

**Proof.** Deleting any $`r`$ distinct points $`p_1, \dots, p_r`$ and keeping only the blocks containing all $`r`$ of them leaves a $`(v-r, k-r, t-r)`$-covering design using $`b - \left|\bigcup_{j=1}^r E(p_j)\right|`$ blocks. $`\square`$

### Proposition 2 (Pure 64-Bit Integer Weak LP Duality Certificate)

> Given non-negative integers $`W_0, \dots, W_{b-1} \in \mathbb{Z}_{\ge 0}`$ with sum $`S = \sum_{i=0}^{b-1} W_i > 0`$, define $`\mathrm{comp}_W(E) = \sum_{i \notin E} W_i = S - \sum_{i \in E} W_i`$. Then for any $`(v, k, t)`$-covering design supported on $`\mathcal{F}`$:
>
> $$
> k \cdot S = \sum_{i=0}^{b-1} W_i |B_i| = \sum_{p=1}^{v} \mathrm{comp}_W(E(p)) \ge v \cdot \min_{E \in \mathcal{F}} \mathrm{comp}_W(E).
> $$
>
> Therefore, for any rational threshold $`P/Q`$ ($`P, Q \in \mathbb{Z}_{>0}`$):
> 1. **Exact Prune:** If $`P \cdot \mathrm{comp}_W(E) > Q \cdot S`$ holds for all singletons $`\{i\}`$ and all $`E \in \mathcal{F}_{\text{chosen}} \cup \mathcal{F}_{\text{cand}}`$, then every hypergraph $`\mathcal{H}'`$ with $`\mathcal{F}_{\text{chosen}} \subseteq \mathcal{H}' \subseteq \mathcal{F}_{\text{chosen}} \cup \mathcal{F}_{\text{cand}}`$ strictly satisfies $`\mathrm{LP}(\mathcal{H}') < P/Q`$.
> 2. **Exact Clause Branching:** If $`P \cdot \mathrm{comp}_W(E) > Q \cdot S`$ holds for all singletons and all $`E \in \mathcal{F}_{\text{chosen}}`$, then any extension achieving $`\mathrm{LP}(\mathcal{H}') \ge P/Q`$ must contain at least one edge from the violating clause $`\mathcal{C} = \{E \in \mathcal{F}_{\text{cand}} : P \cdot \mathrm{comp}_W(E) \le Q \cdot S\}`$.
> 3. **Forced-Edge Strengthening (Complementary Slackness):** Whenever edges $`E_1, \dots, E_m`$ are present with multiplicity $`\ge 1`$ (e.g., the canonical root edges),
>
> $$
> k \cdot S \ge \sum_{j=1}^m \mathrm{comp}_W(E_j) + (v - m) \min_{E \in \mathcal{F}} \mathrm{comp}_W(E).
> $$

Every branch-and-bound decision in our C++ provers uses floating-point Multiplicative Weights Updates (MWU) **strictly as an untrusted oracle** to propose weights, quantizes them to integers $`W_i \in [0, 10^6]`$, and certifies every prune and clause using exact 64-bit integer cross-multiplication $`P \cdot \mathrm{comp}_W(E) > Q \cdot S`$ (zero floating-point trust).

### Proposition 3 (Singleton Redundancy)

> Whenever the sequence of union bounds $`B(r) = b - C(v-r, k-r, t-r)`$ is strictly increasing ($`B(r+1) - B(r) \ge 1`$ for all $`1 \le r < t`$), singletons $`\{i\}`$ and the empty set $`\emptyset`$ can never create an $`r`$-union violation. This holds in all four theorems below.

### Proposition 4 (Tutte–Berge Classification of Maximal $`\nu(G) \le \nu_0`$ Graphs)

> By the Tutte–Berge formula, a graph $`G`$ on $`n > 2\nu_0`$ vertices satisfies matching number $`\nu(G) \le \nu_0`$ if and only if there exists $`S \subseteq V(G)`$ of size $`s = |S| \in \{0, \dots, \nu_0\}`$ such that $`\mathrm{odd}(G - S) - s \ge n - 2\nu_0`$. Every inclusion-maximal such graph has the exact form
>
> $$
> K_s \vee (K_{c_1} \sqcup K_{c_2} \sqcup \dots \sqcup K_{c_m}), \qquad m = n - 2\nu_0 + s, \quad \sum_{j=1}^m c_j = n - s, \quad c_j \text{ odd } \ge 1,
> $$
>
> because any even component can be merged into an odd component without reducing $`\mathrm{odd}(G-S)`$, and if $`\mathrm{odd}(G-S) \ge m + 2`$ then merging three odd components into one preserves $`\mathrm{odd}(G-S) \ge m`$.

---

## 2. Theorem 1: Sharp Ceiling $`37/25`$ for $`b = 11, t = 4`$ (37 Net-New Records)

### Lemma 1.1 ($`b = 6, t = 3`$ Parity Exclusion)

> For every integer $`a \ge 1`$, $`C(6a + 3, 4a + 2, 3) \ge 7`$. In particular, $`C(21, 14, 3) \ge 7`$, $`C(27, 18, 3) \ge 7`$, and $`C(33, 22, 3) \ge 7`$.

**Proof.** Suppose $`C(6a+3, 4a+2, 3) \le 6`$. Pure Schönheim gives $`L(6a+2, 4a+1, 2) = \lceil \frac{6a+2}{4a+1} \lceil \frac{6a+1}{4a} \rceil \rceil = \lceil \frac{12a+4}{4a+1} \rceil = 4`$, so $`|E(p)| \le 6 - 4 = 2`$ for every point $`p`$, and $`r=3`$ forbids a perfect matching on $`[6]`$ ($`\nu(G) \le 2`$). By Proposition 4 ($`n=6, \nu_0=2`$), the maximal graphs are $`K_3 \sqcup K_3`$ ($`\mathrm{LP} = 3/2`$), $`K_1 \vee (K_3 \sqcup 2K_1)`$ ($`\mathrm{LP} = 7/5`$), $`K_2 \vee 4K_1`$ ($`\mathrm{LP} = 4/3`$), and $`K_5 \sqcup K_1`$ ($`\mathrm{LP} = 7/5`$). Since $`(6a+3)/(4a+2) = 3/2 > 7/5`$, only $`G \subseteq K_3 \sqcup K_3`$ can occur. Each block misses $`d = (6a+3) - (4a+2) = 2a + 1`$ points (odd). Thus the sum of vertex missing-degrees in each $`K_3`$ component is $`3(2a+1)`$ (odd), forcing at least one singleton (or empty set) in each $`K_3`$. Hence $`\sum_{p=1}^{6a+3} |E(p)| \le 2(6a+3) - 2 = 12a + 4 < 12a + 6 = 6(2a+1)`$, contradiction. $`\square`$

### Theorem 1 (Certified Exhaustion of $`b = 11, t = 4, d_{\min} \ge 7`$)

> Let $`\mathcal{H} = ([11], \mathcal{F})`$ be any hypergraph with $`|E| \le 4`$, $`|U_2| \le 7`$, $`|U_3| \le 9`$, and $`|U_4| \le 10`$.

1. **Sharp Fractional Ceiling:** $`\mathrm{LP}(\mathcal{H}) \le 37/25 = 1.48`$, with equality uniquely achieved (up to $`S_{11}`$) by the 66-edge $`PG(2,2)`$-complement hypergraph $`\mathcal{H}^* = PG(2,2)\text{-comp} \sqcup K_4`$. Every other family satisfies $`\mathrm{LP}(\mathcal{H}) < 1466/1000 = 1.466`$.
2. **Exact Computational Certification (`src/prove_b11_t4_5orb.cpp`):** Using the verified order-96 automorphism group of `Case1A` ($`E_1=\{0,1,2,3\}, E_2=\{0,4,5,6\}, E_3=\{1,4,7,8\}`$), the 102 candidate 4-sets touching $`\{9,10\}`$ partition into exactly 5 orbits of sizes $`(2, 12, 16, 24, 48)`$ with progressive orbit exclusion.
   - At $`P/Q = 1481/1000`$: **4,579,468 nodes**, **0 survivors** (`20.266s`, `logs/run_b11_t4_1481.log`).
   - At $`P/Q = 1466/1000`$: **15,418,313 nodes**, **14 raw (13 distinct) survivors** (`74.532s`, `logs/run_b11_t4_1466.log`): exactly 10 isomorphic copies of the 66-edge $`PG(2,2)`$-complement family ($`\mathrm{LP} = 37/25`$) and 3 MWU false positives (each independently certified strictly $`\mathrm{LP} \le 19/13 \approx 1.461538 < 1466/1000`$ by exact rational duals).
3. **Exact Integer Exclusion (HiGHS MILP + Zero-Float Pure Integer & Fano-Line Parity Proof) & Consequences:** Solving exact integer MILP (HiGHS) over all 13 distinct survivors at $`k \in \{15, 16, 18, 19, 20, 22, 23, 24\}`$ yields $`\max v < v_{\text{target}}`$ in every case (using pure Schönheim for $`r=1..3`$, plus Lemma 1.1 for `C(22,15,4)`, `C(28,19,4)`, `C(34,23,4)`). Moreover, every direct target is also excluded on $`\mathcal{H}^* = F_7 \sqcup K_4`$ **without MILP**: let $`A`$ count points on the 7 Fano-complement 4-sets in $`F_7`$, $`B`$ count points on the 4 $`K_4`$-triples, and $`Z`$ denote the multiset of all remaining points (on edges of size $`\le 3`$ outside the 4 $`K_4`$-triples), with complement incidences $`c_F(p) = |F_7 \setminus E(p)|`$ and $`c_K(p) = |K_4 \setminus E(p)|`$. Summing block-membership over $`F_7`$ and $`K_4`$ gives the two-side integer system $`3A + 7B + \sum_{p \in Z} c_F(p) \le 7k`$, $`4A + B + \sum_{p \in Z} c_K(p) \le 4k`$ (for $`(28,19)`$, the only surviving aggregate configurations $`(A,B,|Z|)=(16,12,0)`$ and $`(15,12,1)`$ are eliminated in one line by Fano-line parity: every Fano-complement 4-set meets every Fano line $`L`$ in 0 or 2 vertices, while no Fano line belongs to $`\mathcal{H}^*`$, contradicting odd sum $`3d = 27`$ on a Fano line!). This proves:
   - **Infinite exact families:** $`C(3n, 2n, 4) \ge 12`$ ($`\forall n \ge 4`$), hence **$C(9m, 6m, 4) = 12$** and **$C(12m, 8m, 4) = 12$** ($`\forall m \ge 1`$).
   - **6 brand-new exact covering numbers:** `C(22,15,4)=12` *(1996 30-year open problem)*, `C(24,16,4)=12`, `C(27,18,4)=12`, `C(28,19,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12`.
   - **31 additional improved lower bounds** (3 direct at $`t=4`$ + 28 upward cascades across $`t \in \{5,6,7,8\}`$, including `C(26,19,8): 44 -> 51 (+7)`), totaling **37 net-new cells**.
4. **Positive Controls:** Explicit 1-based coverings `positive_controls/positive_control_C_37_25_4_b11.txt` (66,045/66,045 4-subsets) and `positive_control_C_25_17_4_b11.txt` (12,650/12,650 4-subsets) verify sharpness.

---

## 3. Theorem 2: Sharp Ceiling $`25/19`$ for $`b = 11, t = 5`$ (17 Net-New Records)

### Lemma 2.1 ($`b = 7, t = 4, \max |E| \le 2`$ Exhaustive Tutte–Berge Bound)

> For every integer $`n \ge 2`$, $`C(4n - 1, 3n - 1, 4) \ge 8`$; furthermore, $`C(28, 21, 4) \ge 8`$.

**Proof.** Suppose a $`(v, k, 4)`$-covering with $`b = 7`$ blocks exists where $`L(v-1,k-1,3) \ge 5`$ and $`L(v-3,k-3,1) \ge 2`$ (pure Schönheim holds for $`(4n-1, 3n-1)`$ and $`(28, 21)`$). Then $`|E| \le 2`$ and $`|U_3| \le 5 \implies \nu(G) \le 2`$. By Proposition 4 ($`n=7, \nu_0=2`$), there are exactly 4 maximal graph classes: $`K_5 \sqcup 2K_1`$ ($`\mathrm{LP} = 9/7`$), $`K_3 \sqcup K_3 \sqcup K_1`$ ($`\mathrm{LP} = 4/3`$), $`K_1 \vee (K_3 \sqcup 3K_1)`$ ($`\mathrm{LP} = 9/7`$), and $`K_2 \vee 5K_1`$ ($`\mathrm{LP} = 5/4`$) (252 labeled graphs). Exact rational duals across all 4 classes certify $`\max \mathrm{LP} = 4/3`$, attained uniquely by $`K_3 \sqcup K_3 \sqcup K_1`$. Since $`(4n-1)/(3n-1) > 4/3`$ strictly for all $`n \ge 2`$, this yields $`C(4n-1, 3n-1, 4) \ge 8`$. For $`(28, 21, 4)`$ ($`28/21 = 4/3`$), only $`K_3 \sqcup K_3 \sqcup K_1`$ survives; deficit $`d = 7`$ forces 7 singletons on the isolated vertex (leaving 21 points for the two $`K_3`$'s), and since $`3 \times 7 = 21`$ is odd, each $`K_3`$ requires $`\ge 1`$ singleton, giving at most $`19 \times 2 + 2 \times 1 = 40 < 42 = 6 \times 7`$ missing incidences on the two $`K_3`$'s (also confirmed by HiGHS MILP: $`\max v(k=21) = 27 < 28`$). $`\square`$

### Theorem 2 (Certified Exhaustion of $`b = 11, t = 5, \max |E| \le 3`$)

> Let $`\mathcal{H} = ([11], \mathcal{F})`$ satisfy $`|E| \le 3`$, $`|U_3| \le 8`$, $`|U_4| \le 9`$, and $`|U_5| \le 10`$.

1. **Exact Computational Certification (`src/prove_b11_t5_exact.cpp`):** Decomposing exhaustively into `Case3`, `Case2A`, `Case2B`, `Case1A` (12 orbits; note zero triples on $`\{9,10\}`$ gives explicit dual $`W=(2^9,4^2) \implies \mathrm{LP} \le 13/10`$), and `Case1B` (23 orbits; note $`\le 1`$ vertex of $`\{7,8,9,10\}`$ in triples gives explicit dual $`W=(2^8,4^3) \implies \mathrm{LP} \le 14/11`$):
   - At $`P/Q = 1333/1000`$: **8,564,351 nodes**, `fb = 0`, **0 survivors** (`44.747s`, `logs/run_b11_t5_1333.log`).
   - At $`P/Q = 1318/1000`$: **29,870,323 nodes**, `fb = 0`, **15 survivors** (`131.922s`, `logs/run_b11_t5_1318.log`). Independent exact integer duals (`verify_all_wave2.py` Check 2) and HiGHS LP/MILP confirm **global max LP $`\le 101/77 \approx 1.311688 < 25/19 \approx 1.315789 < 1.318`$** and $`\max v(k=22) = 28 < 29`$ across all 15 survivors (all harmless MWU false positives).
2. **Consequences:** Combined with Lemma 2.1 and pure Schönheim ($`r = 2..5`$):
   - **Infinite exact families:** $`C(4n, 3n, 5) \ge 12`$ ($`\forall n \ge 2`$), hence **$C(16m, 12m, 5) = 12$** and **$C(20m, 15m, 5) = 12$** ($`\forall m \ge 1`$).
   - **4 brand-new exact covering numbers:** `C(24,18,5)=12`, `C(28,21,5)=12`, `C(29,22,5)=12`, `C(32,24,5)=12`.
   - **13 additional improved lower bounds** (1 direct `C(31,23,5): 11 -> 12` + 12 upward cascades across $`t \in \{6,7,8\}`$), totaling **17 net-new cells**.
3. **Sharp Positive Control:** `positive_controls/positive_control_C_25_19_5_b11.txt` (from $`K_4^{(3)} \sqcup K_4^{(3)} \sqcup K_3`$ with multiplicities $`2, 2, 3`$) achieves ratio $`25/19 \approx 1.315789`$ and covers all 53,130 5-subsets (verified by Python and standalone C++ `verify_cover.exe`).

---

## 4. Theorem 3: First Exact $`t = 6`$ Covering Numbers `C(24,19,6)=14` and `C(28,22,6)=14` (6 Net-New Records)

### Lemmas 3.1–3.3 (Self-Contained Small-$`b`$ Subproblems)

- **Lemma 3.1:** $`C(22, 17, 4) \ge 7`$ and $`C(26, 20, 4) \ge 7`$. **Proof.** At $`b=6`$, pure Schönheim gives $`L(21,16,3) = L(25,19,3) = 4`$ ($`|E| \le 2`$) and $`L(20,15,2) = L(24,18,2) = 3`$ ($`|U_2| \le 3 \implies \nu(G) \le 1`$). By Proposition 4 ($`n=6, \nu_0=1`$), the only maximal graphs are $`K_1 \vee 5K_1`$ ($`\mathrm{LP}=5/4`$) and $`K_3 \sqcup 3K_1`$ ($`\mathrm{LP}=9/7 \approx 1.2857`$). Both $`22/17 \approx 1.2941`$ and $`26/20 = 1.30`$ strictly exceed $`9/7`$. $`\square`$
- **Lemma 3.2:** $`C(27, 21, 5) \ge 9`$. **Proof.** At $`b=8`$, Lemma 3.1 ($`C(26,20,4) \ge 7`$) gives $`|E| \le 1`$, so $`\mathrm{LP} \le 8/7 \approx 1.1429 < 27/21 \approx 1.2857`$. $`\square`$
- **Lemma 3.3:** $`C(23, 18, 5) \ge 10`$. **Proof.** At $`b=9`$, Lemma 3.1 ($`C(22,17,4) \ge 7`$) gives $`|E| \le 2`$, and pure Schönheim $`L(19,14,1)=2`$ gives $`|U_4| \le 7 \implies \nu(G) \le 3`$. By Proposition 4 ($`n=9, \nu_0=3`$), there are 7 maximal graph classes; 6 are certified $`\mathrm{LP} \le 5/4 < 23/18`$ by exact rational duals. On the 7th ($`K_3 \sqcup K_3 \sqcup K_3`$), deficit $`d=5`$ gives odd degree sum $`3 \times 5 = 15`$ per $`K_3`$; exact MILP (and parity) gives $`\max v(k=18) = 22 < 23`$. $`\square`$

### Lemma 3.4 (Elimination of All 4-Sets in `C(28, 22, 6)` at $`b = 13`$)

> No 13-block $`(28, 22, 6)`$-covering design contains any missing-set of size 4.

**Proof.** By Lemma 3.2 ($`|E| \le 4`$), Lemma 3.1 ($`|U_2| \le 6`$), and pure Schönheim ($`|U_3| \le 9, |U_4| \le 10, |U_5| \le 11, |U_6| \le 12`$), suppose WLOG $`E_1 = \{0,1,2,3\} \in \mathcal{F}`$ and let $`R = \{4,\dots,12\}`$ ($`|R|=9`$). By $`|U_2| \le 6`$, every $`F \in \mathcal{F}`$ has $`|F \cap R| \le 2`$. Define the projected graph $`G_R^{\text{proj}}`$ on $`R`$ of all pairs $`F \cap R`$ with $`|F \cap R| = 2`$; by $`|U_5| \le 11`$, $`\nu(G_R^{\text{proj}}) \le 3`$. Of the 7 maximal Tutte–Berge types on $`|R|=9`$, 6 satisfy $`\mathrm{LP} \le 5/4 < 28/22 = 14/11`$ (exact rational duals). Only $`K_3 \sqcup K_3 \sqcup K_3`$ ($`\{4,5,6\} \sqcup \{7,8,9\} \sqcup \{10,11,12\}`$) survives. Applying weight $`W = (0^4, 1^9)`$ ($`S = 9`$, $`\mathrm{comp}_W(E_1) = 9`$, all other edges $`\ge 7`$) yields the **exact tie** $`9 \times 22 = 198 = 9 + 27 \times 7`$. By complementary slackness, $`E_1`$ has multiplicity 1 and all 27 remaining points split as 9 per triangle (3 on each pair of each $`K_3`$), with each vertex in $`\{0,1,2,3\}`$ appearing 5 times (20 total incidences):

1. **Case 1 (some remaining point is a 4-set):** WLOG $`F = \{0,1,4,5\}`$ in $`T_1`$. By $`|U_2| \le 6`$, no point in $`T_2`$ or $`T_3`$ can contain $`2`$ or $`3`$. Thus all 10 incidences of $`\{2,3\}`$ lie in the remaining 8 points of $`T_1`$; by pigeonhole, at least two points of $`T_1`$ are 4-sets containing $`\{2,3\}`$, which by $`|U_2| \le 6`$ also exclude $`0`$ and $`1`$ from $`T_2, T_3`$. Hence all 20 incidences lie in $`T_1`$'s 9 points, impossible since $`9 \times 2 = 18 < 20`$.
2. **Case 2 (all 27 remaining points have size $`\le 3`$):** Each remaining point contains at most 1 vertex from $`\{0,1,2,3\}`$. Exhaustive machine verification over all **4,698** valid $`3 \times 4`$ triangle-color count matrices (`verify_all_wave2.py` Check 3) confirms **0 survivors**: every matrix guarantees a selection of 2 distinct pairs per triangle covering all 9 vertices of $`R`$ and all 4 vertices of $`\{0,1,2,3\}`$ in 6 edges, violating $`|U_6| \le 12`$. $`\square`$

### Theorem 3 (`C(28, 22, 6) = 14` and `C(24, 19, 6) = 14`)

> Let $`\mathcal{H} = ([13], \mathcal{F})`$ satisfy $`|E| \le 3`$, $`|U_4| \le 10`$, $`|U_5| \le 11`$, and $`|U_6| \le 12`$.

Under $`S_{13}`$ symmetry:
- Zero triples ($`\mathrm{LP} \le 13/11`$), star of triples ($`\mathrm{LP} \le 12/10`$), and all 2-intersecting non-star triples ($`s \le 4 \implies \mathrm{LP} \le 35/29`$) all lie strictly below $`1.21`$.
- `Case2B`, `Case2A`, and `Case 2-disj hub67+5K1` certify at root in 1 node ($`\mathrm{LP} \le 5/4`$).
- In `Case 2-disj` (no 3 disjoint triples, $`E_1=\{0,1,2\}, E_2=\{3,4,5\}`$, $`|R|=7`$, $`\nu(G_R^{\text{proj}}) \le 2`$), Tutte–Berge types `K5+2K1` ($`W=(0^6,1^5,2^2)`$) and `hub6+K3+3K1` ($`W=(0^7,1^3,2^3)`$) both satisfy $`9k \ge 7v + 4`$, immediately contradicting both $`(24, 19)`$ ($`171 < 172`$) and $`(28, 22)`$ ($`198 < 200`$).
- The remaining cases — 7 exact sub-orbits of `Case 2-disj K3+K3+K1` (note: in `2K3_no12`, zero 2-in-$`R`$ triples gives explicit dual $`W=(1^6,2^6,3^1) \implies \mathrm{LP} \le 21/17 \approx 1.2353`$, so at least one 2-in-$`R`$ triple exists, WLOG $`\{0,6,7\}`$) and 11 exact orbits of `Case 3-disj` ($`s \le 10 \implies \mathrm{LP} \le 29/23 < 1.263`$, forcing triples on $`\ge 2`$ vertices of $`R`$) — are certified by `src/prove_b13_t6_orbits.cpp`:
  - At $`P/Q = 1272/1000 < 28/22`$: **3,149,193 nodes**, `fb = 0`, **0 survivors** (`27.496s`, `logs/run_b13_t6_1272.log`). Combined with Lemma 3.4, this proves **`C(28, 22, 6) = 14`**.
  - At $`P/Q = 1263/1000 < 24/19`$: **18,181,433 nodes**, `fb = 0`, **0 survivors** (`142.953s`, `logs/run_b13_t6_1263.log`). Combined with Lemma 3.3, this proves **`C(24, 19, 6) = 14`**.
- **Cascades:** `C(25,20,7): 17 -> 18`, `C(29,23,7): 17 -> 18`, `C(26,21,8): 22 -> 23`, `C(30,24,8): 22 -> 23` (**6 net-new cells total**).
- **Positive Control:** `positive_controls/positive_control_C_15_12_6_b13.txt` ($`3 K_4^{(3)} \sqcup K_1`$, $`\mathrm{LP} = 5/4 = 1.25`$) covers all 5,005 6-subsets.

---

## 5. Theorem 4: First Exact $`t = 7`$ and $`t = 8`$ Covering Numbers `C(22,18,7)=15` and `C(23,19,8)=19` (2 Net-New Records)

### Lemma 4.1 (`C(21, 17, 6) >= 11` from First Principles)

> At $`b = 10`$, pure Schönheim gives $`L(20,16,5) = 8`$ ($`|E| \le 2`$) and $`L(17,13,2) = 3`$ ($`|U_4| \le 7 \implies \nu(G) \le 3`$). By Proposition 4 ($`n=10, \nu_0=3`$), all 7 maximal Tutte–Berge graphs have exact rational dual $`\mathrm{LP} \le 11/9 \approx 1.2222 < 21/17 \approx 1.2353`$. Hence $`C(21, 17, 6) \ge 11`$. $`\square`$

### Theorem 4 (`C(22, 18, 7) = 15` and `C(23, 19, 8) = 19`)

Suppose a 14-block $`(22, 18, 7)`$-covering design exists. By Lemma 4.1 ($`|E| \le 3`$) and pure Schönheim ($`|U_2| \le 6, |U_3| \le 8, |U_4| \le 10, |U_5| \le 11, |U_6| \le 12, |U_7| \le 13`$):

1. Zero triples ($`\mathrm{LP} \le 14/12 = 7/6`$), star of triples ($`\mathrm{LP} \le 13/11`$), and all 2-intersecting non-star triples ($`s \le 4 \implies \mathrm{LP} \le 38/32 = 19/16`$) all satisfy $`\mathrm{LP} < 11/9 = 22/18`$.
2. `Case2B` (`1 node`, `0.000s`), `Case2A` (`15 nodes`, `0.002s`), and `Case1_T4_hub67` (`1 node`, `0.001s`) are certified $`< 1221/1000 < 11/9`$ by `src/prove_b14_t7_exact.cpp` (`logs/run_b14_t7_case2_T4.log`).
3. In `Case 1` ($`E_1=\{0,1,2\}, E_2=\{3,4,5\}`$, $`|R|=8`$, $`|F \cap R| \le 2`$ by $`|U_3| \le 8`$, $`\nu(G_R^{\text{proj}}) \le 2`$ by $`|U_5| \le 11`$), the remaining 3 Tutte–Berge types on $`|R|=8`$ resolve completely:
   - **`T1: K5+3K1`** with $`W = (0^6, 1^5, 2^3)`$ ($`S=11`$, $`\mathrm{comp}_W(E_1)=\mathrm{comp}_W(E_2)=11`$, others $`\ge 9`$): $`11 \times 18 = 198 \ge 11 + 11 + 20 \times 9 = 202`$, **contradiction**.
   - **`T3: hub6+K3+4K1`** with $`W = (0^7, 1^3, 2^4)`$ ($`S=11`$, $`\mathrm{comp}_W(E_1)=\mathrm{comp}_W(E_2)=11`$, others $`\ge 9`$): $`198 \ge 202`$, **contradiction**.
   - **`T2: K3+K3+2K1`** with $`W = (0^6, 1^6, 2^2)`$ ($`S=10`$, $`\mathrm{comp}_W(E_1)=\mathrm{comp}_W(E_2)=10`$, others $`\ge 8`$): exact tie $`10 \times 18 = 180 = 10 + 10 + 20 \times 8`$. Complementary slackness forces $`E_1, E_2`$ with multiplicity 1 and 20 remaining points: 4 on $`\{12\}`$, 4 on $`\{13\}`$, 6 on $`\{6,7,8\}`$ (2 per pair), and 6 on $`\{9,10,11\}`$ (2 per pair), with every vertex of $`\{0,\dots,5\}`$ having degree exactly 3 across the 20 points. Under the exact order-72 automorphism group $`\mathrm{Aut}(E_1, E_2) = S_3 \wr S_2`$, all valid 4-tuples on $`\{12\}`$ reduce to **371 canonical orbits**. Exhaustive exact C++ search (`src/prove_b14_t7_T2.cpp`, `logs/run_b14_t7_T2.log`) visits **66,566,039 nodes** in **14.110s** and finds **0 solutions**.
4. Therefore **`C(22, 18, 7) = 15`** (matching LJCR UB = 15), and upward Schönheim immediately forces

$$
C(23, 19, 8) \ge \left\lceil \frac{23 \cdot 15}{19} \right\rceil = \left\lceil \frac{345}{19} \right\rceil = 19 = \mathrm{UB}(23, 19, 8),
$$

proving **`C(23, 19, 8) = 19`**. $`\square`$

5. **Sharp Positive Controls:** `positive_control_C_30_25_7_b14.txt` (2,035,800/2,035,800 7-subsets) and `positive_control_C_34_28_7_b14.txt` ($`K_4^{(3)} \sqcup K_4^{(3)} \sqcup K_3 \sqcup K_3`$, ratio $`17/14 \approx 1.2143`$, 5,379,616/5,379,616 7-subsets) verify sharpness.

---

## 6. Reproducibility

Run the full independent verification suite (~5 seconds; requires Python 3 + `numpy` + `scipy`):
```bash
python verify_all_wave2.py
```
All C++11/14 provers compile with zero external dependencies (`g++ -O3 -std=c++14 -pthread ...`). Complete machine-readable tables of all 62 net-new world records are provided in `results_table.tsv` and `results_summary.json`.
