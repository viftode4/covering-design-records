# Machine-Certified Lower Bounds and Exact Covering Numbers: Wave 3 Proof Manuscript

**Author:** Minjie Yuan  
**Date:** December 20, 2026  
**Repository / Archive Companion:** `https://github.com/yuanminjie1-max/covering-design-records`  

**Scope & Strict Novelty Accounting.** All results in this manuscript are strictly beyond:
1. The La Jolla Covering Repository frozen March 1, 2026 (`ljcr_coverdata_2026.json`),
2. Alfonso Gippini Requeijo's October 2026 preprint (`arXiv:2610.31696`, 25 settled covering numbers refuting $`L \le 10`$ blocks / exact values $`\le 11`$, together with their complete Schönheim/monotonicity closure), and
3. Our prior **Wave 2 Complete Bundle** (`wave2_complete/`, 62 net-new cells including 14 exact optima across $`t \in \{4,5,6,7,8\}`$).

**Wave 3 Headline Results.** Six self-contained theorems establish **31 additional net-new world records** across **all six dimensions** $`t \in \{3, 4, 5, 6, 7, 8\}`$ — including **6 brand-new exact covering numbers** (two jumping two full levels above LJCR) and the infinite $`t=3`$ family $`C(5n+2, 3n+1, 3) \ge 10`$ ($`\forall n \ge 2`$):

| Exact Optimum Settled | Old LJCR Range | New Exact Value | Jump | Key Theorem & Obstruction |
| :--- | :---: | :---: | :---: | :--- |
| **$`C(33, 25, 5)`$** | $`10 \dots 12`$ | **$`12`$** | **+2** | **W3-3**: Wave 2 `b=11,t=5` (15 surv $`\le 32 < 33`$) + 578-downset exact zero-slack elimination on $`K_3+K_3+K_1`$ |
| **$`C(27, 21, 6)`$** | $`13 \dots 15`$ | **$`15`$** | **+2** | **W3-4**: Pure structural + zero-slack $`4{+}3{+}3`$ + 166-downset elimination on $`K_3+K_3+K_1`$ (cascades $`C(28,22,7):17\to 20`$, $`C(29,23,8):22\to 26`$) |
| **$`C(21, 17, 7)`$** | $`15 \dots 16`$ | **$`16`$** | +1 | **W3-5**: `b=15,t=7` `3K3` certified (`0.267s`) + zero-slack Hall capacity $`27 > 24`$ on $`K_3+3K_1`$ |
| **$`C(27, 22, 7)`$** | $`15 \dots 16`$ | **$`16`$** | +1 | **W3-5**: `b=15,t=7` `3K3` + odd-degree parity + bin-packing + $`Q+E_1`$ 7-pt cover (`0` surv; cascades $`C(28,23,8):19\to 20`$) |
| **$`C(24, 20, 8)`$** | $`17 \dots 18`$ | **$`18`$** | +1 | **W3-6**: `b=17,t=8` zero-slack Type A ($`12>10`$), Type B (`0` surv), T2 ($`18>16`$, $`27>25`$), 4-disj ($`16>8`$) + TB-seeded $`C(23,19,7)\ge 14`$ (`21.9s`) |
| **$`C(30, 25, 8)`$** | $`17 \dots 18`$ | **$`18`$** | +1 | **W3-6**: `b=17,t=8` 3-odd-clique parity + T2 exact capacity $`5{+}5{+}11=21>20`$ + 4-disj $`(4,4,4)`$ infeasibility |

Combined with Wave 2 (62 cells, 14 exact optima), the cumulative **Wave 2 + Wave 3** total reaches **93 net-new world records**, including **20 brand-new exact covering numbers** spanning $`t \in \{3,4,5,6,7,8\}`$.

---

## 0. Unified Dual Hypergraph & Exact Integer Certification Framework

A $`(v, k, t)`$ covering design $`\mathcal{B} = \{B_0, \dots, B_{b-1}\}`$ of size $`b`$ corresponds bijectively to a multiset of $`v`$ missing-set hyperedges $`E_p = \{i \in [b] : p \notin B_i\}`$ ($`p \in [v]`$) on ground set $`[b] = \{0, \dots, b-1\}`$ satisfying:

1. **Uniform degree**: Every vertex $`i \in [b]`$ has degree $`\deg(i) = v - k`$ (equivalently $`\sum_{p=1}^v \mathbf{1}[i \notin E_p] = k`$).
2. **$r$-union bounds ($`1 \le r \le t`$):** For every $`r`$-tuple of points $`p_1, \dots, p_r`$, the complement of $`\bigcup_{j=1}^r E_{p_j}`$ forms a $`(v-r, k-r, t-r)`$ covering design, hence

$$
\left|\bigcup_{j=1}^r E_{p_j}\right| \le r_r := b - C(v-r, k-r, t-r), \qquad \text{with } r_t \le b - 1.
$$

3. **Exact 64-Bit Integer Weak LP Duality**: Given non-negative integer weights $`W \in \mathbb{Z}_{\ge 0}^b`$ with $`S = \sum_{i=0}^{b-1} W_i > 0`$ and threshold $`P/Q < v/k`$, let $`\mathrm{comp}_W(E) = S - \sum_{i \in E} W_i`$. If every allowed hyperedge $`E`$ satisfies the exact 64-bit integer inequality $`P \cdot \mathrm{comp}_W(E) > Q \cdot S`$, then

$$
k \cdot S = \sum_{p=1}^v \mathrm{comp}_W(E_p) > \frac{Q}{P} \cdot v \cdot S \implies \frac{v}{k} < \frac{P}{Q},
$$

contradicting $`v/k > P/Q`$. Whenever a subset $`F`$ of forced edges (e.g., $`m`$ disjoint triples with $`W(E_j) = 0`$, $`\mathrm{comp}_W(E_j) = S`$) is present while every other edge satisfies $`\mathrm{comp}_W(E) \ge c_{\min}`$, we get the sharpened **forced-edge inequality**:

$$
S \cdot k = \sum_{p=1}^v \mathrm{comp}_W(E_p) \ge c_{\min} \cdot v + m \cdot (S - c_{\min}), \qquad \mathrm{slack} := S \cdot k - \bigl(c_{\min} \cdot v + m \cdot (S - c_{\min})\bigr) \ge 0.
$$

Whenever $`\mathrm{slack} < 0`$, the configuration is refuted in one line. When $`\mathrm{slack} \ge 0`$ is small ($`0, 1, 2, 3, 4`$), complementary slackness tightly locks the vertex-incidence counts into finite group structures verified exhaustively by `verify_all_wave3.py`.

4. **Universal Pairwise-Intersecting Triple Bound**: Let every pair of triples in a hypergraph on $`[b]`$ ($`b \ge 6`$) intersect (no two disjoint triples) and assume the triples do not form a Star. Two exhaustive cases arise:
   - *Subcase (a) (All triples pairwise 2-intersect, the $`K_4^{(3)}`$ case):* Since the triples do not share a common pair, every triple lies inside a single 4-element subset $`U \subset [b]`$ ($`|U|=4`$). Assigning $`W_i = 2`$ for $`i \in U`$ and $`W_i = 3`$ for $`i \notin U`$ yields $`S = 3b - 4`$ and $`W(E) \le 6`$ for every triple (inside $`U`$), pair, and singleton, proving $`\mathrm{LP} \le (3b - 4)/(3b - 10) < (2b - 6)/(2b - 10)`$ for all $`b \ge 6`$ — since $`(3b-4)(2b-10) - (2b-6)(3b-10) = -20 < 0`$ (e.g., $`41/35 < 6/5`$ at $`b=15`$ and $`47/41 < 7/6`$ at $`b=17`$).
   - *Subcase (b) (Some two triples $`E_1, E_2`$ intersect in a single vertex $`\{x\}`$):* Non-star provides a third triple $`E_3`$ with $`x \notin E_3`$, so $`E_1 \cap E_2 \cap E_3 = \emptyset`$ and $`U = E_1 \cup E_2 \cup E_3`$ has size $`|U| \le 6`$. Every triple $`F`$ must intersect each of $`E_1, E_2, E_3`$, forcing $`|F \cap U| \ge 2`$ and hence $`|F \setminus U| \le 1`$. Assigning $`W_i = 1`$ for $`i \in U`$ and $`W_i = 2`$ for $`i \notin U`$ yields $`W(E) \le 4`$ for every triple, pair, and singleton, with total weight $`S = 2b - |U| \ge 2b - 6`$, proving

$$
\mathrm{LP} \le \frac{2b - 6}{2b - 10}.
$$

In both subcases, $`\mathrm{LP} \le (2b-6)/(2b-10)`$ holds universally: for $`b = 15`$ this gives $`\mathrm{LP} \le 24/20 = 6/5 = 1.2000`$ (killing all $`v/k > 6/5`$ in one line), and for $`b = 17`$ it gives $`\mathrm{LP} \le 28/24 = 7/6 = 1.1667 < 6/5`$ (killing all $`v/k \ge 6/5`$ in one line).

---

## Theorem W3-1 ($`b = 9, t = 3, \max |E| \le 4`$): First $`t = 3`$ Breakthrough & Infinite Family

> **Theorem W3-1.** Let $`v > k \ge 3`$ satisfy $`C(v-1, k-1, 2) \ge 5`$ and $`v/k > 1651/1000`$. Then $`C(v, k, 3) \ge 10`$. In particular:
> - **Infinite Families**: $`C(5n+2, 3n+1, 3) \ge 10`$ and $`C(5n, 3n, 3) \ge 10`$ for all $`n \ge 2`$.
> - **Net-New LJCR Records (16 cells across $`t = 3\dots 8`$):** $`C(22, 13, 3) \ge 10`$, $`C(32, 19, 3) \ge 10`$, $`C(37, 22, 3) \ge 10`$, plus 13 Schönheim cascades across $`t = 4, 5, 6, 7, 8`$ (strictly beyond the 12 $`t=3`$ exact values of `arXiv:2610.31696`, all 12 of which are independently re-proved in $`< 0.9\text{s}`$).
> - **Sharp Positive Control**: $`C(41, 25, 3) = 9`$ ($`v/k = 41/25 = 1.640000`$, exact LP ceiling of $`b=9, t=3, \max |E| \le 4`$, double-verified in `positive_controls/positive_control_C_41_25_3_b9.txt`).

**Proof.**
1. **Self-Contained Sublemma W3-1.1 ($`C(v', k', 2) \ge 5`$ whenever $`v'/k' > 5/3`$):** At $`b' = 4, t' = 2`$, $`r_1' \le 4 - \lceil (v'-1)/(k'-1) \rceil \le 2`$ (pairs only) and $`r_2' \le 3`$ forces $`\nu(G_4) \le 1`$. By Tutte–Berge on $`n=4, \nu \le 1`$, the only two maximal graphs are $`\mathrm{Star}(0)`$ ($`\mathrm{LP} = 3/2`$) and $`K_3 + K_1`$ ($`\mathrm{LP} = 5/3`$). Hence $`v'/k' > 5/3 \implies C(v', k', 2) \ge 5`$. For $`(v, k) = (5n+2, 3n+1)`$ ($`n \ge 2`$), $`(v-1)/(k-1) = (5n+1)/(3n) > 5/3`$, so $`d_1 \ge 5`$ holds universally.
2. **Union bounds at $`b = 9, t = 3`$:** $`r_1 \le 9 - 5 = 4`$; $`r_2 \le 9 - C(v-2, k-2, 1) \le 7`$; $`r_3 \le 8`$. Notice $`r_2 \le 7`$ implies every pair of 4-sets intersects ($`|E_1 \cap E_2| \ge 1`$).
3. **Exhaustive $`S_9`$ Decomposition**:
   - No 4-sets: $`\mathrm{LP} \le 9/6 = 3/2 < 1.651`$.
   - Star (all 4-sets share vertex 0): $`W = (0, 1^8) \implies \mathrm{LP} \le 8/5 = 1.600 < 1.651`$.
   - Non-star intersecting 4-sets on $`[9]`$: Partition by minimum pairwise intersection $`\min |E_i \cap E_j| \in \{3, 2, 1\}`$. On 9 vertices, `Case1A` ($`|E_1 \cup E_2 \cup E_3| = 9`$) is **impossible** by $`r_3 \le 8`$! Thus ONLY 7 canonical seed cases exist (`Case3`, `Case2A`, `Case2Bi`, `Case2Bii`, `Case1B`, `Case1D`, `Case1E`).
4. **Exact 64-Bit Integer Certification (`src/prove_b9_t3_exact.cpp`)**:
   - At $`P/Q = 1666/1000`$: **70,286 nodes, `fb = 0`, `survivors = 0`** in `0.67s` (`logs/run_b9_t3_1666.log`).
   - At $`P/Q = 1651/1000`$: **113,873 nodes, `fb = 0`, `survivors = 0`** in `0.87s` (`logs/run_b9_t3_1651.log`). $`\square`$

---

## Theorem W3-2 ($`C(31, 21, 4) \ge 11`$): Pure 10-Line Algebraic Proof

> **Theorem W3-2.** $`C(31, 21, 4) \ge 11`$, yielding **5 net-new world records** ($`C(31,21,4):10\to 11`$, $`C(32,22,5):15\to 16`$, $`C(33,23,6):22\to 23`$, $`C(34,24,7):32\to 33`$, $`C(35,25,8):45\to 47`$).
> - **Sharp Positive Control**: $`C(13, 9, 4) = 10`$ ($`13/9 = 1.4444`$, $`\text{Fano-comp} + K_3`$, double-verified in `positive_controls/positive_control_C_13_9_4_b10.txt`).

**Proof.** Assume $`C(31, 21, 4) \le 10`$ ($`v = 31, k = 21, \deg = 10`$). Pure Schönheim gives $`d_1 = L(30,20,3) = 6`$, $`d_2 = L(29,19,2) = 4`$, $`d_3 = L(28,18,1) = 2`$, so $`r_1 \le 4`$, $`r_2 \le 6`$, $`r_3 \le 8`$, $`r_4 \le 9`$.
1. **Zero 4-sets ($`\max |E| \le 3`$):** $`\mathrm{LP} \le 10/7 = 1.4286 < 31/21 = 1.4762`$. Contradiction.
2. **At least one 4-set $`E_1 = \{0,1,2,3\}`$:** Let $`R = \{4,5,6,7,8,9\}`$ ($`|R| = 6`$). By $`r_2 \le 6`$, every edge $`F`$ has $`|F \cap R| \le 2`$. By $`r_4 \le 9`$, no 3 disjoint pairs exist in $`R`$ ($`4+6=10 > 9`$), so $`\nu(G_R) \le 2`$.
3. By Tutte–Berge on $`|R| = 6, \nu \le 2`$, there are 4 maximal graph types: `K5+K1`, `hub+K3+2K1`, `2hubs+4K1` all satisfy $`\mathrm{LP} \le 7/5 = 1.4000 < 31/21`$ (certified by exact rational duals and `verify_all_wave3.py` Check 2).
4. **Sole surviving type `K3 + K3`** ($`T_1 = \{4,5,6\}`$, $`T_2 = \{7,8,9\}`$): Assign $`W = (0^4, 1^6)`$, $`S = 6`$, $`\mathrm{comp}_W(E_1) = 6`$, all other edges $`\mathrm{comp}_W(F) \ge 4`$. Then

$$
6 \cdot 21 = 126 = 6 + 30 \cdot 4 \qquad (\text{EXACT ZERO SLACK}).
$$

Hence $`E_1`$ has multiplicity 1, and the remaining 30 points split into 15 pairs in $`T_1`$ (5 per pair) and 15 pairs in $`T_2`$ (5 per pair), each holding $`\le 2`$ vertices of $`\{0,1,2,3\}`$. The total incidence count of $`\{0,1,2,3\}`$ across these 30 points is $`4 \cdot (10 - 1) = 36`$. For any $`P \in T_1`$ and $`Q \in T_2`$, their projections $`P \cap R \subset T_1`$ and $`Q \cap R \subset T_2`$ are disjoint pairs contributing 4 vertices in $`R`$, so $`r_2 \le 6`$ forces $`|(P \cup Q) \cap \{0,1,2,3\}| \le 2`$. Let $`U_1, U_2 \subset \{0,1,2,3\}`$ be the unions of $`P \cap \{0..3\}`$ over $`P \in T_1`$ and $`Q \cap \{0..3\}`$ over $`Q \in T_2`$. By pigeonhole ($`36 > 30`$), some point holds 2 vertices of $`\{0..3\}`$; WLOG $`P_0 \in T_1`$ has $`P_0 \cap \{0..3\} = \{0, 1\}`$. Then $`U_2 \subset \{0, 1\}`$, forcing all $`9 + 9 = 18`$ incidences of $`\{2, 3\}`$ into the 15 points of $`T_1`$. By pigeonhole ($`18 > 15`$), some $`P_1 \in T_1`$ has $`P_1 \cap \{0..3\} = \{2, 3\}`$, forcing $`U_2 \subset \{0, 1\} \cap \{2, 3\} = \emptyset`$. Consequently all 36 incidences of $`\{0..3\}`$ lie inside the 15 points of $`T_1`$, contradicting its capacity $`15 \times 2 = 30 < 36`$. $`\square`$

---

## Theorem W3-3 ($`C(33, 25, 5) = 12`$, +2 Jump — 19th Exact Optimum)

> **Theorem W3-3.** $`C(33, 25, 5) = 12`$ (improving LJCR $`10 \dots 12`$ by $+2$ to an exact optimum).
> - **Positive Controls**: $`C(26, 20, 5) = 10`$ (`positive_controls/positive_control_C_26_20_5_b10.txt`) and $`C(25, 19, 5) = 11`$ (`positive_controls/positive_control_C_25_19_5_b11.txt`, $`25/19 = 1.3158`$).
> - **Bonus self-contained certification**: `src/prove_b10_t5_exact.cpp` also independently proves $`C(33,25,5) \ge 11`$ at $`P/Q = 1319/1000`$ in `0.293s` (`13,961` nodes, `fb = 0`, `survivors = 0`).

**Proof.** Assume $`C(33, 25, 5) \le 11`$ ($`v = 33, k = 25, \deg = 8`$).
1. **Self-Contained Union Bounds**: Pure Schönheim gives $`d_1 = L(32,24,4) = 7`$, $`d_3 = L(30,22,2) = 3`$, $`d_4 = L(29,21,1) = 2`$. For $`d_2 = C(31,23,3)`$: at $`b' = 4, t' = 3`$, $`L(30,22,2) = 3 \implies \max |E'| \le 1 \implies \mathrm{LP} \le 4/3 < 31/23`$, so $`d_2 \ge 5`$. Hence $`r_1 \le 4`$, $`r_2 \le 6`$, $`r_3 \le 8`$, $`r_4 \le 9`$, $`r_5 \le 10`$.
2. **Case 1 (Zero 4-sets, $`\max |E| \le 3`$):** The union bounds $`r_1 \le 3, r_2 \le 6, r_3 \le 8, r_4 \le 9, r_5 \le 10`$ match `src/prove_b11_t5_exact.cpp` verbatim. At $`P/Q = 1318/1000 < 33/25 = 1.3200`$, `logs/run_b11_t5_1318.log` certifies **exact 15 survivor families** (`survivors/surv_b11_t5_1318.txt`, `fb = 0`). Independent exact rational duals and HiGHS LP/MILP audit (`verify_all_wave3.py` Check 3) verify that all 15 families satisfy $`\max \mathrm{LP} = 1.311688 < 67/51 < 25/19 < 33/25`$ and $`\max \mathrm{MILP}(k=25) = 32 < 33`$. Contradiction.
3. **Case 2 ($`\ge 1`$ 4-set $`E_1 = \{0,1,2,3\}`$):** Let $`R = \{4,\dots,10\}`$ ($`|R| = 7`$). By $`r_2 \le 6`$, $`|F \cap R| \le 2`$ for every edge $`F`$; by $`r_4 \le 9`$, $`\nu(G_R) \le 2`$ ($`4 + 6 = 10 > 9`$). Among the 4 Tutte–Berge types on $`|R|=7, \nu \le 2`$:
   - `K5+2K1`, `hub+K3+3K1`, `2hubs+5K1`: $`\mathrm{LP} \le 9/7 = 1.2857 < 33/25`$ (all 3 dead in 1 line, `slack = -8`).
   - **Sole surviving type `K3 + K3 + K1`** ($`A = \{4,5,6\}`$, $`B = \{7,8,9\}`$, $`C = \{10\}`$): $`W = (0^4, 1^6, 2^1)`$, $`S = 8`$, giving **exact zero slack** $`8 \cdot 25 = 200 = 6 \cdot 33 + 2`$. Thus $`E_1`$ has multiplicity 1, $`A`$ has 12 points (4 per pair, each holding $`\le 2`$ of $`\{0..3\}`$), $`B`$ has 12 points (4 per pair, $`\le 2`$ of $`\{0..3\}`$), $`C`$ has 8 points ($`\le 3`$ of $`\{0..3\}`$), and each $`u \in \{0,1,2,3\}`$ has degree $`8 - 1 = 7`$. Since any 2-cover of $`A`$ + 2-cover of $`B`$ + 1 point of $`C`$ = 5 points covering $`R`$, they cannot cover $`\{0,1,2,3\}`$. Over all $`\binom{39}{4} = 82,251`$ symmetry-reduced $`3 \times 4`$ incidence matrices, basic guaranteed subsets prune all but 290 matrices; exact integer-packing feasibility against all **578 inclusion-maximal avoiding downset triples** $`(D_A, D_B, D_C)`$ of $`2^{[4]} \setminus \{[4]\}`$ (using all 166 downsets) leaves **0 surviving matrices** (`verify_all_wave3.py` Check 3). Contradiction. Since $`C(33,25,5) \le 12`$ in LJCR, $`C(33,25,5) = 12`$. $`\square`$

---

## Theorem W3-4 ($`C(27, 21, 6) = 15`$, +2 Jump — 20th Exact Optimum)

> **Theorem W3-4.** $`C(27, 21, 6) = 15`$ (improving LJCR $`13 \dots 15`$ by $+2$ to an exact optimum), cascading to $`C(28, 22, 7): 17 \to 20`$ and $`C(29, 23, 8): 22 \to 26`$ (**3 net-new cells**).
> - **Sharp Positive Control**: $`C(55, 43, 6) = 14`$ ($`55/43 = 1.2791`$, $`\text{Fano-comp} + K_4^{(3)} + K_3`$, all 28,989,675 6-sets verified by `verify_cover.exe` in `0.75s`!).

**Proof.** Assume $`C(27, 21, 6) \le 14`$ ($`v = 27, k = 21, \deg = 6`$).
1. **Self-Contained Subproblems**:
   - $`C(25,19,4) \ge 7`$: At $`b=6, t=4`$, $`L(24,18,3)=4 \implies r_1 \le 2`$ and $`L(23,17,2)=3 \implies r_2 \le 3 \implies \nu(G_6) \le 1 \implies \mathrm{LP} \le 9/7 < 25/19`$.
   - $`C(26,20,5) \ge 10`$: At $`b=9, t=5`$, $`d_1 \ge 7 \implies r_1 \le 2`$ and $`L(22,16,1)=2 \implies r_4 \le 7 \implies \nu(G_9) \le 3`$; all 7 Tutte–Berge types on $`n=9, \nu \le 3`$ satisfy $`\mathrm{LP} \le 9/7 = 1.2857 < 26/20 = 1.3000`$.
   - Hence at $`b = 14, t = 6`$: $`r_1 \le 4, r_2 \le 7, r_3 \le 10, r_4 \le 11, r_5 \le 12, r_6 \le 13`$.
2. **Case 0 (Zero 4-sets, $`\max |E| \le 3`$):** $`\mathrm{LP} \le 14/11 = 1.2727 < 27/21 = 9/7 = 1.2857`$. Dead in 1 line.
3. **Case 1 ($`\ge 1`$ 4-set $`E_1 = \{0,1,2,3\}`$, no point hits $`\ge 3`$ vertices of $`R = \{4,\dots,13\}`$):** Since $`|F \cap R| \le 2`$ for every edge $`F`$, assigning $`W = (0^4, 1^{10})`$ ($`S = 10`$, $`\mathrm{comp}_W(E_1) = 10`$, and $`\mathrm{comp}_W(F) \ge 8`$ for every edge $`F`$) yields $`\mathrm{LP} \le 10/8 = 5/4 < 9/7`$ — and with forced edge $`E_1`$, $`10 \cdot 21 = 210 \ge 10 + 26 \cdot 8 = 218`$ ($`\mathrm{slack} = -8 < 0`$). Dead in 1 line (no Tutte–Berge split needed).
4. **Case 2 ($`4{+}3{+}3`$: $`E_1 = \{0,1,2,3\}`$, $`E_2`$ with $`E_2 \cap R = \{4,5,6\}`$, and $`E_3`$ with $`E_3 \cap R' = \{7,8,9\}`$):** Note $`r_2 \le 7`$ and $`r_3 \le 10`$ forbid size-4 projections in $`R`$ or $`R'`$, and $`r_4 \le 11`$ forces $`|F \cap R''| \le 1`$ on $`R'' = \{10,11,12,13\}`$. With $`W = (0^{10}, 1^4)`$, $`S = 4`$, we get **exact zero slack** $`4 \cdot 21 = 84 = 3 \cdot 27 + 3`$, forcing $`E_1, E_2, E_3`$ of multiplicity 1 and 4 groups $`G_{10}\dots G_{13}`$ of 6 points each. Since $`E_1, E_2`$ are disjoint from $`\{7,8,9\}`$ while $`E_3`$ contains $`\{7,8,9\}`$, each vertex of $`\{7,8,9\}`$ has exact degree $`6-1=5`$ across $`G_{10}\dots G_{13}`$, and no 4-tuple (one from each $`G_r`$) — nor any single point of $`G_r`$ — may cover all of $`\{7,8,9\}`$ (else $`E_1 + E_2 + 4\text{ pts}`$ covers all 14, violating $`r_6 \le 13`$). Exact 4-group profile check (`verify_all_wave3.py` Check 4) proves `(5,5,5)` on 4 groups of 6 points is **infeasible**.
5. **Case 3 ($`4{+}3`$: $`E_1 = \{0,1,2,3\}`$, $`E_2 \cap R = \{4,5,6\}`$, no point hits $`\ge 3`$ vertices of $`R' = \{7,\dots,13\}`$):** By $`r_5 \le 12`$, $`\nu(G_{R'}) \le 2`$ ($`7 + 6 = 13 > 12`$). Three of the 4 Tutte–Berge types on $`|R'|=7, \nu \le 2`$ die in 1 line (`189 < 193`, `105 < 110`). The sole surviving type is $`A(\{7,8,9\}) + B(\{10,11,12\}) + C(\{13\})`$ with $`W = (0^7, 1^6, 2^1)`$, $`S = 8`$, giving $`\mathrm{slack} = 8\cdot 21 - (6\cdot 27 + 4) = 2`$, so $`2n_0 + n_1 = 2`$:
   - **Subcase (B)** ($`n_0 = 0, n_1 = 2, n_2 = 23`$): Parity ($`3 \cdot 6 = 18`$ even) forces both $`W=1`$ points into the same triangle (WLOG $`A`$: `B1` both on `7`, `B2` on `7` and `8`), and $`\{4,5,6\}`$ has exact degrees `(5,5,5)` (no $`W=1`$ point in $`A`$ or point in $`C`$ can hold all three of $`\{4,5,6\}`$, else $`E_1 + 2(A) + 2(B) + 1(C)`$ covers all 14). Exact profile enumeration proves **0 surviving splits** in both `B1` and `B2`.
   - **Subcase (A)** ($`n_0 = 1, n_1 = 0, n_2 = 24`$): One extra $`W=0`$ point $`Q \subset \{0..6\}`$, with $`A`$ ($`3\times 3`$ pairs), $`B`$ ($`3\times 3`$ pairs), $`C`$ (6 points). Exact enumeration proves `(5,5,5)`, `(4,5,5)`, and `(4,4,5)` for $`\{4,5,6\}`$ are **all infeasible**, forcing $`Q \supset \{4,5,6\}`$ (giving `(4,4,4)`), which has the **unique surviving load** $`((0,0,0), (0,0,0), (4,4,4))`$ — consuming 2 slots per point of $`C`$, leaving $`\le 1`$ slot per point of $`C`$ for $`E_1 = \{0,1,2,3\}`$!
     - If $`E_2`$ or $`Q`$ touches any vertex $`x \in E_1`$ (say $`x = 0`$), picking that 4-set $`\{0,4,5,6\} + 2(A) + 2(B) + 1(C)`$ leaves $`\{1,2,3\}`$ with degrees `(5,5,5)` or `(4,5,5)` — already proved infeasible!
     - Otherwise $`E_2 = Q = \{4,5,6\}`$, so $`E_1 = \{0,1,2,3\}`$ has exact degrees `(5,5,5,5)` across $`A(3\times 3)`$, $`B(3\times 3)`$, and $`C(6, \le 1/\text{slot})`$. Exact 166-downset check over all 289 maximal $`(D_A, D_B, S_C)`$ triples proves **0 survivors** (`verify_all_wave3.py` Check 4).
   Since $`C(27,21,6) \le 15`$ in LJCR, $`C(27,21,6) = 15`$. $`\square`$

---

## Theorem W3-5 ($`b = 15, t = 7`$): $`C(21, 17, 7) = 16`$, $`C(27, 22, 7) = 16`$, $`C(31, 25, 7) \ge 16`$

> **Theorem W3-5.** $`C(21, 17, 7) = 16`$ (exact), $`C(27, 22, 7) = 16`$ (exact, cascading $`C(28,23,8): 19 \to 20`$), and $`C(31, 25, 7) \ge 16`$ (**4 net-new cells**, including 2 exact optima at $`t = 7`$).
> - **Sharp Positive Control**: $`C(33, 27, 7) = 15`$ ($`11/9 = 1.2222`$, $`3K_4^{(3)} + K_3`$, all 4,272,048 7-sets verified by `verify_cover.exe` in `0.073s`!).

**Proof.** For all three $`(v, k) \in \{(21,17), (27,22), (31,25)\}`$, we have $`v/k \ge 27/22 = 1.227273 > 1227/1000`$.
1. **Self-Contained Subproblems ($`d_1 \ge 12 \implies \max |E| \le 3`$):**
   - At $`(v-2, k-2, 5)`$ with $`b = 8`$, pure Schönheim gives $`r_1 \le 2, r_3 \le 5 \implies \nu(G_8) \le 2`$; all 4 Tutte–Berge types satisfy $`\mathrm{LP} \le 5/4`$ (strictly $`< 19/15`$ and $`< 29/23`$; for $`(25,20,5)`$, exact tie $`25/20 = 5/4`$ on $`K_3+K_3+2K_1`$ dies by odd-degree parity $`3 \cdot 5 = 15`$!). Hence $`C(v-2, k-2, 5) \ge 9`$.
   - At $`(v-1, k-1, 6)`$ with $`b = 11`$, $`d_1 \ge 9 \implies \max |E| \le 2 \implies \mathrm{LP} \le 11/9 < (v-1)/(k-1)`$, proving $`C(v-1, k-1, 6) \ge 12`$.
   - Union bounds at $`b = 15, t = 7`$: $`r_1 \le 3, r_2 \le 6, r_3 \le 9, r_4 \le 11, r_5 \le 12, r_6 \le 13, r_7 \le 14`$.
2. **No 2 disjoint triples (`No triples`, `Star`, `Case3/2B/2A`)**: Universal weight $`W = (1^{|U|}, 2^{15-|U|})`$ gives $`\mathrm{LP} \le 24/20 = 6/5 < 27/22`$. Dead in 1 line.
3. **Case 2-disj ($`E_1, E_2`$, $`|R| = 9`$, $`\nu(G_R) \le 3`$ by $`r_6 \le 13`$):**
   - 4/7 Tutte–Berge types have $`\mathrm{LP} \le 11/9 < 27/22`$. Dead in 1 line.
   - `K5+K3+K1` and `hub+2K3+2K1`: for $`(21,17)`$ (`85 < 86`) and $`(31,25)`$ (`250 < 252`), dead in 1 line; for $`(27,22)`$, exact zero slack `220 = 220` dies in 1 line by odd-degree parity (`5*5=25` and `3*5=15` odd!).
   - **`3*K3` (`s=0, p=(3,3,3)`)**: `src/prove_b15_t7_exact.cpp` (`3K3` prefix) certifies **`13,888` nodes, `fb = 0`, `survivors = 0`** at $`P/Q = 1227/1000 < 27/22`$ in `0.267s` (`logs/run_b15_t7_1227_3k3.log`), killing all three targets simultaneously!
4. **Case 3-disj ($`E_1, E_2, E_3`$, $`|R| = 6`$, $`\nu(G_R) \le 1`$ by $`r_5 \le 12`$):**
   - `Star(9)`: dead in 1 line for all three (`85<87`, `110<111`, `125<127`).
   - **`K3 + 3K1`** ($`A = \{9,10,11\}`$, $`B=\{12\}, C=\{13\}, D=\{14\}`$, $`W = (0^9, 1^3, 2^3)`$, $`S = 9`$):
     - **$`C(21,17,7) = 16`$** ($`\deg = 4`$, zero slack $`153 = 153`$): Every surviving single-triple `(3,3,3)` matrix has $`\sum A = 0 \implies \sum(B+C+D) = 9`$, forcing $`3 \times 9 = 27 > 24 = \mathrm{cap}(B+C+D)`$.
     - **$`C(27,22,7) = 16`$** ($`\deg = 5`$ odd, slack $`3 = 2n_0 + n_1`$): Odd parity on $`A`$ ($`3\cdot 5 = 15`$) forces $`n_1 \in \{1, 3\}`$. Subcase 2a (`3 W1 on 9`) has 0 survivors; Subcase 2b (`2,1,0`) needs $`\min \sum A = 7 \implies 21 > 12`$; Subcase 2c (`1,1,1`) needs $`\min \sum A = 12 \implies 36 > 12`$. In Subcase 1 ($`n_0=1, n_1=1`$), `(4,4,4)` is infeasible $`\implies Q = \{0,3,6\}`$ forces all 3 triples to `(3,4,4)`, where $`\sum A \in \{0, 6\}`$; since $`\mathrm{cap}(A)=9`$, at most 1 triple ($`E_1`$) uses $`\sum A = 6`$ (unique load `(5,0,0)` in $`B,C,D`$) while $`E_2, E_3`$ use $`\sum A = 0`$ (exact surviving loads `(6,5,0)` or `(7,4,0)` in $`B,C,D`$ of cap 10 each). Bin packing forces the unique layout $`B = E_2(6)+E_3(4)`$, $`C = E_3(7)`$, $`D = E_1(5)+E_2(5)`$, where exact pairing enumeration proves the 7-point set $`Q + E_1 + 2(A) + B + C + D`$ covers all 15 vertices (`0` survivors!).
     - **$`C(31,25,7) \ge 16`$** ($`\deg = 6`$, slack $`2 = 2n_0 + n_1`$): Case (B) (`B1`, `B2`, `degs=(5,5,5)`) has 0 survivors. In Case (A) ($`n_0=1, n_1=0`$), `(5,5,5)` has 0 survivors $`\implies Q=\{0,3,6\}`$ forces all 3 triples to `(4,5,5)`, where $`\min \sum(B+C+D) = 14 \implies 3 \times 14 = 42 > 36 = \mathrm{cap}(B+C+D)`$.
5. **Case $`\ge 4`$-disj**: $`4 \cdot 3 = 12 > 11 = r_4`$, impossible. $`\square`$

---

## Theorem W3-6 ($`b = 17, t = 8`$): Two Brand-New $`t = 8`$ Exact Optima ($`C(24, 20, 8) = 18`$ & $`C(30, 25, 8) = 18`$)

> **Theorem W3-6.** $`C(24, 20, 8) = 18`$ and $`C(30, 25, 8) = 18`$ (**2 brand-new exact optima at $`t = 8`$**, matching LJCR upper bounds 18).
> - **Sharp Positive Control**: $`C(19, 16, 8) = 17`$ ($`19/16 = 1.1875`$, $`4K_4^{(3)} + K_1`$, all 75,582 8-sets verified by `verify_cover.exe` in `0.002s`!).

**Proof.** Both targets have $`v/k = 6/5 = 1.2000`$ and $`b = 17, t = 8`$.
1. **Self-Contained Subproblems ($`d_1 \ge 14 \implies \max |E| \le 3`$):**
   - **$`C(23,19,7) \ge 14`$**: $`C(21,17,5) \ge 8`$ ($`b=7, \nu \le 1`$, $`\mathrm{LP} \le 11/9 < 21/17`$) $`\implies C(22,18,6) \ge 10`$ ($`b=9`$, $`r_1 \le 1 \implies \mathrm{LP} \le 9/8 < 11/9`$). At $`b=13, t=7`$, $`r_1 \le 3, r_2 \le 5`$: `No triples` ($`13/11`$), `Star` ($`12/10`$), and `Case3` ($`W=(2^4,3^9) \implies 35/29`$) all lie below $`23/19`$; in `Case2B` ($`r_5 \le 10 \implies \nu(G_R) \le 2`$ on $`|R|=8`$) and `Case2A` ($`r_6 \le 11 \implies \nu(G_R) \le 2`$ on $`|R|=7`$), `src/prove_b13_t7_tb.cpp` certifies all $`4 + 4 = 8`$ Tutte–Berge types at $`P/Q = 1210/1000 < 23/19`$ with **`2,351,823` nodes, `fb = 0`, `survivors = 0`** in `21.9s` (`logs/run_b13_t7_1210.log`).
   - **$`C(29,24,7) \ge 14`$**: Pure Schönheim gives $`C(26,21,4)\ge 5, C(25,20,3)\ge 4 \implies C(27,22,5) \ge 8`$ ($`b=7, r_2\le 3 \implies \nu \le 1 \implies 11/9 < 27/22`$) $`\implies C(28,23,6) \ge 11`$ ($`b=10, \nu \le 3`$: 6/7 TB types $`\le 6/5 < 28/23`$, and $`3K_3+K_1`$ has $`\mathrm{slack}=1 < 3`$ odd triangles!) $`\implies C(29,24,7) \ge 14`$ ($`b=13, \max |E| \le 2 \implies 13/11 < 29/24`$).
   - Union bounds at $`b = 17, t = 8`$: $`r_1 \le 3, r_2 \le 7, r_3 \le 9, r_4 \le 12, r_5 \le 13, r_6 \le 14, r_7 \le 15, r_8 \le 16`$.
2. **No 2 disjoint triples**: Universal weight $`W = (1^{|U|}, 2^{17-|U|})`$ gives $`\mathrm{LP} \le 28/24 = 7/6 < 6/5`$. Dead in 1 line.
3. **Case 2-disj ($`|R| = 11`$, $`\nu(G_R) \le 4`$ by $`r_7 \le 15`$):** 9/11 TB types die in 1 line. Only Type A `(5,3,3)` and Type B `hub+(3,3,3,1)` survive:
   - **$`C(24,20,8)`$** ($`\deg = 4`$, zero slack $`220 = 220`$): In Type A, all 7 non-isomorphic 4-regular multigraphs on $`K_5`$ have every active edge in a 3-edge cover $`\implies \min \sum K_5 = 6`$ per triple $`\implies 2 \times 6 = 12 > 10 = \mathrm{cap}(K_5)`$. In Type B, exact 4-color profile check on $`\{E_1 \cup \{\text{hub}\}\}`$ proves **0 surviving single-triple+hub profiles**.
   - **$`C(30,25,8)`$** ($`\deg = 5`$ odd, slack 1): Both `(5,3,3)` and `hub+(3,3,3,1)` have **3 disjoint odd cliques** ($`K_5, K_3, K_3`$ or $`3K_3`$), forcing $`\ge 3`$ points of $`W \le 1`$, contradicting $`\mathrm{slack} = 1 < 3`$!
4. **Case 3-disj ($`|R| = 8`$, $`\nu(G_R) \le 2`$ by $`r_6 \le 14`$):** `T4`, `T1`, `T3` die in 1 line (`120<123`, `220<222`; `150<153`, `275<276`). Sole remaining type is `T2` ($`A(K_3) + B(K_3) + C(K_1) + D(K_1)`$, $`W = (0^9, 1^6, 2^2), S = 10`$):
   - **$`C(24,20,8)`$** ($`\deg = 4`$, slack $`2 = 2n_0 + n_1`$):
     - Case (A) ($`n_0=1, n_1=0`$): $`\min \sum(C+D)`$ is `9` for `(3,3,3)`, `6` for `(2,3,3)`, `4` for `(2,2,3)`, `0` for `(2,2,2)`, so all partitions of $`|Q| \le 3`$ across $`(E_1, E_2, E_3)`$ require $`\ge 18 > 16 = \mathrm{cap}(C+D)`$.
     - Case (B) ($`n_0=0, n_1=2`$): Parity forces both $`W=1`$ points into $`A`$ (`B1` or `B2`); exact slot enumeration proves $`\max \sum B = 0`$ for every surviving `(3,3,3)` matrix $`\implies 3 \times 9 = 27 > 25 = \mathrm{cap}(A_{\text{full}}+C+D)`$.
   - **$`C(30,25,8)`$** ($`\deg = 5`$ odd, slack $`4 = 2n_0 + n_1`$): Odd parity on both $`A`$ and $`B`$ forces $`n_1 \in \{2, 4\}`$:
     - Subcase II ($`n_0=0, n_1=4`$, WLOG $`A \in \{2a, 2b, 2c\}, B = 1`$): `2a` has 0 survivors; `2b` requires $`\min \sum A = 7 \implies 21 > 12`$; `2c` requires $`\min \sum A = 12 \implies 36 > 12`$.
     - Subcase I ($`n_0=1, n_1=2`$, $`A=1, B=1`$): `(4,4,4)` has 0 survivors $`\implies Q = \{0,3,6\}`$ forces all 3 triples to `(3,4,4)`, where the ONLY surviving $`(A, B, C+D)`$ loads are `(0,0,11)`, `(0,6,5)`, `(6,0,5)`. Since $`\mathrm{cap}(A) = \mathrm{cap}(B) = 9`$, at most one triple uses `(6,0,5)` and at most one uses `(0,6,5)`, forcing $`\sum(C+D) \ge 5 + 5 + 11 = 21 > 20 = \mathrm{cap}(C+D)`$!
5. **Case 4-disj ($`|R| = 5`$, $`\nu(G_R) = 0`$ by $`r_5 \le 13`$, $`W = (0^{12}, 1^5)`$):**
   - **$`C(24,20,8)`$** (zero slack $`100 = 100`$): Across 5 groups of 4 points (cap 8 each), the UNIQUE surviving single-triple `(3,3,3)` load shape is `(5, 4, 0, 0, 0)`. Since $`5 + 4 = 9 > 8`$, the four load-5 groups must be 4 distinct exclusive groups, forcing all four load-4 demands (16 incidences) into the 1 remaining group of capacity 8 ($`16 > 8`$).
   - **$`C(30,25,8)`$** (slack $`1 \implies n_0 = 1`$, $`|Q| \le 3`$): By pigeonhole across 4 disjoint triples, at least one triple is missed by $`Q`$ and has degrees `(4,4,4)`, which is proved **infeasible** on 5 groups of 5 points!
6. **Case $`\ge 5`$-disj**: $`5 \cdot 3 = 15 > 13 = r_5`$, impossible. Since LJCR gives upper bounds 18 for both, $`C(24,20,8) = 18`$ and $`C(30,25,8) = 18`$. $`\square`$
