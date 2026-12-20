# Sharp Fractional Covering Threshold 37/25 for 11-Block 4-Coverings and Twenty-Seven New Lower Bounds

**Authors:** Minjie Yuan  
**Date:** December 20, 2026  
**Repository / Archive Companion:** `https://github.com/yuanminjie1-max/covering-design-records`  
**Methodology:** Dual Complement-Hypergraph Decomposition, Exact 64-Bit Integer Weak-Duality Clause Branching, and Exact Integer Linear Programming (HiGHS)

---

## Abstract

Let $C(v, k, t)$ denote the covering number—the minimum number of $k$-subsets (blocks) of a $v$-element ground set such that every $t$-subset is contained in at least one block. We prove a sharp structural and fractional threshold theorem for 11-block $4$-coverings: **no $(v, k, 4)$-covering design with $b = 11$ blocks and minimum point degree $`d_{\min} = C(v-1, k-1, 3) \ge 7`$ can achieve ratio $v / k > 37/25 = 1.48$**. Moreover, the ceiling $37/25$ is **exact and uniquely realized** (up to $`S_{11}`$ block relabeling) by a single 66-edge $PG(2,2)$-complement hypergraph, which attains $C(37m, 25m, 4) = 11$ for all $m \ge 1$.

Our proof is **100% self-contained from first principles** (requiring zero external covering-number citations beyond elementary Schönheim counting and a self-verified parity lemma over all $`2^{15} = 32{,}768`$ graphs on 6 vertices), and every pruning and branching step in the exhaustive C++ search is certified by **exact 64-bit integer arithmetic** (zero floating-point trust). As immediate consequences—strictly beyond both the frozen March 2026 La Jolla Covering Repository (LJCR) and the October 2026 results of Gippini Requeijo (`arXiv:2610.31696`, which settled 25 entries by refuting $L \le 10$ blocks, giving exact covering numbers $\le 11$)—we establish:

1. **Infinite Exact Families:** $C(v, k, 4) \ge 12$ for every $k \ge 4$ with $v/k \ge 3/2$; in particular, $C(3n, 2n, 4) \ge 12$ for all $n \ge 4$, and **$C(9m, 6m, 4) = 12$** and **$C(12m, 8m, 4) = 12$** for every integer $m \ge 1$.
2. **Four New Exact Covering Numbers** (`gap = 1 -> 0`):

$$
C(24, 16, 4) = 12, \qquad C(27, 18, 4) = 12, \qquad C(34, 23, 4) = 12, \qquad C(36, 24, 4) = 12.
$$

3. **Twenty-Three Additional Improved Lower Bounds** (3 direct at $t = 4$ and 20 via elementary Schönheim upward recursion across $`t \in \{5, 6, 7, 8\}`$, up to $C(34, 24, 8): 51 \to 56$), for a total of **27 net-new lower-bound records** in the standard $v \le 99, k \le 25$ table.

---

## 1. Definitions and Elementary Preliminaries

Let $`[b] = \{0, 1, \dots, b-1\}`$. A $(v, k, t)$-covering design with $b$ blocks is a family of blocks $`B_0, B_1, \dots, B_{b-1} \subseteq [v]`$, each of size $`|B_i| \le k`$, such that every $t$-subset of $[v]$ is contained in at least one $`B_i`$. The elementary Schönheim bound $L(v, k, t)$ is defined recursively by $L(v, k, 0) = 1$ and

$$
L(v, k, t) = \left\lceil \frac{v}{k}\thinspace  L(v-1, k-1, t-1) \right\rceil \le C(v, k, t).
$$

### Lemma 1 (Elementary Schönheim Bounds for $v/k \ge 3/2$)

> For all integers $v, k$ satisfying $k \ge 4$ and $v / k \ge 3/2$:
>
> $$
> L(v-3, k-3, 1) \ge 2, \qquad L(v-2, k-2, 2) \ge 4, \qquad L(v-1, k-1, 3) \ge 7.
> $$

**Proof.**
1. Since $v \ge \frac{3}{2} k > k$, we have $v - 3 > k - 3 \ge 1$, hence $L(v-3, k-3, 1) = \lceil (v-3)/(k-3) \rceil \ge 2$.
2. Multiplying $v \ge \frac{3}{2}k$ by $2$ gives $2(v-2) \ge 3k - 4 = 3(k-2) + 2 > 3(k-2)$, hence $L(v-2, k-2, 2) \ge \lceil 2(v-2)/(k-2) \rceil \ge 4$.
3. Multiplying $v \ge \frac{3}{2}k$ by $4$ gives $4(v-1) \ge 6k - 4 = 6(k-1) + 2 > 6(k-1)$, hence $L(v-1, k-1, 3) \ge \lceil 4(v-1)/(k-1) \rceil \ge 7$. $\square$

### Lemma 2 (Exact Parity Lemma for $b = 6, t = 3$)

> For every integer $a \ge 1$, $C(6a + 3, 4a + 2, 3) \ge 7$. In particular, $C(21, 14, 3) \ge 7$, $C(27, 18, 3) \ge 7$, and $C(33, 22, 3) \ge 7$.

**Proof.**
Set $v = 6a + 3$ and $k = 4a + 2$ ($a \ge 1$), and suppose for contradiction that a 6-block $(v, k, 3)$-covering exists. By Schönheim's bound:

$$
L(v-2, k-2, 1) = \left\lceil \frac{6a+1}{4a} \right\rceil = 2, \qquad L(v-1, k-1, 2) = \left\lceil \frac{2(6a+2)}{4a+1} \right\rceil = \left\lceil 3 + \frac{1}{4a+1} \right\rceil = 4.
$$

Thus every point $x \in [v]$ lies in at least $4$ of the $6$ blocks, so its missed-block set $`E_x = \{i \in [6] : x \notin B_i\}`$ satisfies $`|E_x| \le 2`$. Let $G = ([6], \mathcal{H})$ be the graph formed by all pairs $`E_x`$ of size $2$ that occur with positive multiplicity. Covering all $3$-subsets requires that no three edges of $G$ have union $[6]$—equivalently, $G$ has **no perfect matching** (matching number $\nu(G) \le 2$).

By exhaustive inspection of all $`2^{15} = 32{,}768`$ graphs on $[6]$ (independently verified in `verify_all_proofs.py`, Check 2; also immediate from the Tutte–Berge formula), there are exactly $`7{,}945`$ perfect-matching-free graphs and $91$ inclusion-maximal ones, falling into four isomorphism classes:
1. $`K_3 \sqcup K_3`$ (10 copies): two vertex-disjoint triangles, say on $`\{0,1,2\}`$ and $`\{3,4,5\}`$.
2. $`K_5 \sqcup K_1`$ (6 copies): LP maximum $7/5 = 1.40$ (certified by $`W = (1,1,1,1,1,2)`$).
3. $`K_3 \sqcup \text{Star}`$ (60 copies): triangle $`\{0,1,2\}`$ plus star from $3$ to $`\{4,5\}`$ plus edges touching $3$, LP maximum $7/5 = 1.40$ (certified by $`W = (1,1,1,0,2,2)`$).
4. Vertex cover of size 2 ($`K_2 + \overline{K_4}`$, 15 copies): LP maximum $4/3 = 1.333$ (certified by $`W = (0,0,1,1,1,1)`$).

For the three classes with $\mathrm{LP} \le 7/5$, we immediately get $v \le \frac{7}{5}k < \frac{3}{2}k = 6a + 3$. It remains only to exclude $`G = K_3 \sqcup K_3`$. For each $E \subseteq [6]$, let $`m_E \ge 0`$ be the integer multiplicity of points with missed set $E$. Let $`v_1 = m_{01} + m_{02} + m_{12}`$, $`v_2 = m_{34} + m_{35} + m_{45}`$, $`s_1 = m_0 + m_1 + m_2`$, $`s_2 = m_3 + m_4 + m_5`$, and $`z = m_\emptyset`$, so $`v = v_1 + v_2 + s_1 + s_2 + z`$. Summing the three block capacity inequalities $`|B_i| \le k`$ over $`i \in \{0,1,2\}`$ and over $`i \in \{3,4,5\}`$ gives:

$$
v_1 + 3v_2 + 2s_1 + 3s_2 + 3z \le 3k, \qquad 3v_1 + v_2 + 3s_1 + 2s_2 + 3z \le 3k.
$$

Adding both inequalities yields $`4(v_1 + v_2) + 5(s_1 + s_2) + 6z \le 6k = 4(6a+3) = 4v`$, forcing $`s_1 = s_2 = z = 0`$ and equality in both inequalities:

$$
v_1 + 3v_2 = 3k = 12a + 6, \qquad 3v_1 + v_2 = 3k = 12a + 6 \implies v_1 = v_2 = \frac{3k}{4} = 3a + \frac{3}{2} \notin \mathbb{Z},
$$

a contradiction. (Also directly verified by exact HiGHS integer programming over all 91 maximal graphs at $`k \in \{14, 18, 22\}`$ in `verify_all_proofs.py`.) $\square$

---

## 2. Dual Complement-Hypergraph Formulation & Non-Star Lifting

### Lemma 3 (Dual Equivalence and Non-Star Lifting)

> Suppose $v > k \ge t \ge 1$ and $b \ge 1$, with proven subproblem lower bounds $`C(v-r, k-r, t-r) \ge d_r`$ for $r = 1, \dots, t$ (where $`d_t = 1`$). Then $C(v, k, t) \le b$ implies the existence of a hypergraph $`\mathcal{H} \subseteq \{E \subseteq [b] : 2 \le |E| \le b - d_1\}`$ satisfying:
>
> $$
> \forall r \in \lbrace 1, \dots, t\rbrace, \quad \forall E_1, \dots, E_r \in \mathcal{H}: \qquad \left|\bigcup_{j=1}^r E_j\right| \le b - d_r \qquad \text{(NSL)}
> $$
>
> together with non-negative integers $`m_E \in \mathbb{Z}_{\ge 0}`$ for $`E \in \mathcal{H} \cup \{\{i\} : i \in [b]\} \cup \{\emptyset\}`$ such that:
>
> $$
> \sum_{E :  i \notin E} m_E \le k \quad (\forall i \in [b]) \qquad \text{and} \qquad \sum_E m_E \ge v. \qquad \text{(IP)}
> $$

**Proof.**
Given a $b$-block $(v, k, t)$-covering $`\{B_i\}_{i \in [b]}`$, map each point $x \in [v]$ to its missed-block set $`E_x = \{i \in [b] : x \notin B_i\}`$. Let $`m_E = |\{x \in [v] : E_x = E\}|`$ and $`\mathcal{H} = \{E : |E| \ge 2,\, m_E > 0\}`$. Fix any $`r \in \{1, \dots, t\}`$ and any $`E_1, \dots, E_r \in \mathcal{H}`$. First suppose $`E_1, \dots, E_r`$ are pairwise distinct: since $`m_{E_j} \ge 1`$ for each $j$, there exist $r$ distinct points $`x_1, \dots, x_r \in [v]`$ with $`E_{x_j} = E_j`$. (If some $`E_j`$ repeats in the tuple, its union equals the union of $r' < r$ distinct elements of $\mathcal{H}$, which is bounded by $`b - d_{r'} \le b - d_r`$ because $`d_1 \ge d_2 \ge \dots \ge d_t = 1`$.) For distinct points $`x_1, \dots, x_r`$, let $`R = [b] \setminus \bigcup_{j=1}^r E_{x_j}`$ be the set of blocks containing all of $`x_1, \dots, x_r`$. Restricting $`\{B_i \setminus \{x_1, \dots, x_r\} : i \in R\}`$ to $`[v] \setminus \{x_1, \dots, x_r\}`$ must cover every $(t-r)$-subset of $`[v] \setminus \{x_1, \dots, x_r\}`$ using $|R|$ blocks of size $\le k - r$. Hence $`|R| \ge C(v-r, k-r, t-r) \ge d_r`$, yielding $`|\bigcup_{j=1}^r E_j| = b - |R| \le b - d_r`$. Finally, $`|B_i| = \sum_{E :\, i \notin E} m_E \le k`$ and $`\sum_E m_E = v`$. $\square$

For our target regime **$b = 11, t = 4$** with $`d_1 = 7, d_2 = 4, d_3 = 2, d_4 = 1`$, condition (NSL) specializes to:
* **(r=1)** $|E| \le 4$ (universe of $\binom{11}{4} + \binom{11}{3} + \binom{11}{2} = 330 + 165 + 55 = 550$ edges),
* **(r=2)** $|A \cup B| \le 7$ (in particular, **every pair of 4-sets satisfies $|A \cap B| \ge 1$**),
* **(r=3)** $|A \cup B \cup C| \le 9$,
* **(r=4)** $A \cup B \cup C \cup D \neq [11]$.

---

## 3. Exact Integer Weak-Duality Certificates & $`S_{11}`$ Symmetry Decomposition

For any hypergraph $\mathcal{H}$ on $[11]$ (with singletons and $\emptyset$ always permitted), define its fractional covering ratio

$$
\mathrm{LP}(\mathcal{H}) = \max \left\lbrace \sum_{E} x_E : x_E \ge 0,\quad \sum_{E :  i \notin E} x_E \le 1 \quad (\forall i \in [11]) \right\rbrace.
$$

Clearly any integer solution to (IP) satisfies $v / k \le \mathrm{LP}(\mathcal{H})$.

### Lemma 4 (Weak LP Duality & Structural Pruning Certificates)

> Let $`W = (W_0, \dots, W_{10}) \in \mathbb{Z}_{\ge 0}^{11}`$ be any non-negative integer vector with $`S = \sum_{i=0}^{10} W_i > 0`$. Define the complement weight $`\mathrm{comp}_W(E) = \sum_{i \notin E} W_i`$. Then:
>
> $$
> \mathrm{LP}(\mathcal{H}) \le \frac{S}{\min_{E \in \mathcal{H} \cup \text{sing} \cup \lbrace\emptyset\rbrace} \mathrm{comp}_W(E)}.
> $$
>
> In particular, for any valid hypergraph $\mathcal{H}$ on $[11]$ with $|E| \le 4$:

1. **Star-Killing Bound:** If all 4-sets in $`\mathcal{H}_4`$ contain a common vertex $r \in [11]$ (including the case $`\mathcal{H}_4 = \emptyset`$), setting $`W_r = 0`$ and $`W_{i \neq r} = 1`$ gives $S = 10$ and $`\mathrm{comp}_W(E) \ge 7`$ for all $E$, hence $`\mathrm{LP}(\mathcal{H}) \le \mathbf{10/7} \approx 1.42857`$.
2. **4-Set Support Bound:** Let $`s = |\bigcup \mathcal{H}_4|`$. Setting $`W_i = 3`$ on $`\bigcup \mathcal{H}_4`$ and $`W_i = 4`$ off $`\bigcup \mathcal{H}_4`$ gives $S = 44 - s$ and $`\mathrm{comp}_W(E) \ge 32 - s`$ for all $E$, hence $`\mathrm{LP}(\mathcal{H}) \le \mathbf{(44-s)/(32-s)}`$. (For $s = 7$, this equals **$37/25 = 1.48$**!)
3. **Pair-Absence Bound:** If $s = 9$ and the unique uncovered pair $`\{p, q\} = [11] \setminus \bigcup \mathcal{H}_4`$ is not contained in any edge of $\mathcal{H}$, setting $`W_p = W_q = 6`$ and $`W_i = 3`$ elsewhere gives $S = 39$ and $`\mathrm{comp}_W(E) \ge 27`$, hence $`\mathrm{LP}(\mathcal{H}) \le \mathbf{39/27 = 13/9} \approx 1.44444`$.

**Proof.** Multiply each block constraint $`\sum_{E :\, i \notin E} x_E \le 1`$ by $`W_i \ge 0`$ and sum over $i \in [11]$:

$$
S = \sum_{i=0}^{10} W_i \ge \sum_{i=0}^{10} W_i \sum_{E :  i \notin E} x_E = \sum_E x_E \thinspace  \mathrm{comp}_W(E) \ge \left(\min_E \mathrm{comp}_W(E)\right) \sum_E x_E.
$$

Dividing yields the bound; substituting the three explicit integer vectors $W$ directly verifies (1)–(3). $\square$

### Lemma 5 (Exact 8-Case $`S_{11}`$ Progressive Symmetry Decomposition)

> Let $\mathcal{H}$ be any valid hypergraph for $b = 11, t = 4$ with $\mathrm{LP}(\mathcal{H}) > 10/7$. Then up to $`S_{11}`$ vertex relabeling, $\mathcal{H}$ belongs to at least one of the following 8 exhaustive branches:

Let $`m_{\min} = \min \{ |A \cap B| : A, B \in \mathcal{H}_4,\, A \neq B \}`$. By Star-Killing (Lemma 4.1), $`\bigcap \mathcal{H}_4 = \emptyset`$, so $`|\mathcal{H}_4| \ge 3`$; by (r=2), every two 4-sets intersect, so $`m_{\min} \in \{1, 2, 3\}`$:

* **Case 3 ($`m_{\min} = 3`$):** WLOG $`E_1 = \{0,1,2,3\}`$, $`E_2 = \{0,1,2,4\}`$. Since $`\bigcap \mathcal{H}_4 = \emptyset`$, some $`E_3 \in \mathcal{H}_4`$ misses one of $`\{0,1,2\}`$ (WLOG $2$); $`|E_3 \cap E_1| = |E_3 \cap E_2| = 3`$ uniquely forces $`E_3 = \{0,1,3,4\}`$. All 4-sets pairwise satisfy $|A \cap B| \ge 3$.
* **Case 2 ($`m_{\min} = 2`$):** WLOG $`E_1 = \{0,1,2,3\}`$, $`E_2 = \{0,1,4,5\}`$, and every two 4-sets intersect in $\ge 2$ vertices. Since $`\bigcap \mathcal{H}_4 = \emptyset`$, WLOG some $`E_3 \in \mathcal{H}_4`$ misses $0$.
  * **Case 2A ($`1 \notin E_3`$):** $`|E_3 \cap \{2,3\}| \ge 2`$ and $`|E_3 \cap \{4,5\}| \ge 2`$ uniquely force $`E_3 = \{2,3,4,5\}`$.
  * **Case 2Bi ($`1 \in E_3`$, type $`(1,1)`$):** $`E_3 = \{1,2,4,6\}`$.
  * **Case 2Bii ($`1 \in E_3`$, type $`(2,1)`$):** $`E_3 = \{1,2,3,4\}`$.
* **Case 1 ($`m_{\min} = 1`$):** WLOG $`E_1 = \{0,1,2,3\}`$, $`E_2 = \{0,4,5,6\}`$. Since $`\bigcap \mathcal{H}_4 = \emptyset`$, there exists $`E_3 \in \mathcal{H}_4`$ with $`0 \notin E_3`$, hitting $`\{1,2,3\}`$ in $a \ge 1$ vertices and $`\{4,5,6\}`$ in $b \ge 1$ vertices ($a+b \le 4$). Up to $`\{1,2,3\} \leftrightarrow \{4,5,6\}`$ and internal permutations, the four exhaustive $(a,b)$ types are:
  * **Case 1A (type $`(1,1)`$):** $`E_3 = \{1,4,7,8\}`$. Observe that for any triple of 4-sets $(A, B, C)$ with pairwise intersections $\ge 1$, inclusion–exclusion gives $|A \cup B \cup C| = 12 - (|A\cap B| + |A\cap C| + |B\cap C|) + |A\cap B\cap C|$. Thus $A \cap B \cap C = \emptyset$ and $|A \cup B \cup C| = 9$ hold **if and only if** $(|A\cap B|, |A\cap C|, |B\cap C|) = (1,1,1)$, which is **uniquely isomorphic to Case 1A**.
  * **Case 1B (type $`(2,1)`$):** $`E_3 = \{1,2,4,7\}`$. Once all surviving families containing a Case 1A triple are enumerated in Case 1A, Case 1B may **soundly forbid all Case 1A triples** ($A \cap B \cap C = \emptyset,\, |A\cup B\cup C| = 9$). Similarly, $A \cap B \cap C = \emptyset$ and $|A \cup B \cup C| = 8$ hold **if and only if** $`\{|A\cap B|, |A\cap C|, |B\cap C|\} = \{1,1,2\}`$, which is **uniquely isomorphic to Case 1B**.
  * **Case 1C (type $`(2,2)`$) & Case 1D (type $`(3,1)`$):** $`E_3 = \{1,2,4,5\}`$ and $`E_3 = \{1,2,3,4\}`$, both **soundly forbidding all Case 1A and Case 1B triples** ($A \cap B \cap C = \emptyset,\, |A\cup B\cup C| \ge 8$). $\square$

> **Remark.** Once Case 1A and Case 1B triples are forbidden, Cases 1C and 1D even admit an elementary 6-line hand proof of $`\mathrm{LP} \le 25/17 \approx 1.4706 < 1.478`$: every 4-set missing $0$ must lie in $`\{1..6\}`$, every edge has $\le 2$ vertices in $`\{7,8,9,10\}`$ by (r=3), and the 2-subsets of $`\{7,8,9,10\}`$ appearing in edges are pairwise intersecting by (r=4), hence either a star—certified by $`W=(0,2,2,2,2,2,2,2,4,4,4)`$ giving $`26/18=13/9`$—or a triangle—certified by $`W=(0,2,2,2,2,2,2,3,3,3,4)`$ giving $`25/17`$. Our C++ solver independently confirms 0 survivors in Cases 1C/1D in 0.002s.

### Lemma 6 (Soundness of Exact 64-Bit Integer Weak-Duality Clause Branching)

> Fix a rational threshold $P / Q > 10/7$ with $`P, Q \in \mathbb{Z}_{>0}`$. At any search node $(\text{chosen}, \text{cand})$, suppose $`W \in \mathbb{Z}_{\ge 0}^{11}`$ with $`S = \sum_{i=0}^{10} W_i > 0`$ satisfies:
>
> $$
> \forall e \in \text{chosen} \cup \lbrace\lbrace i\rbrace : i \in [11]\rbrace \cup \lbrace\emptyset\rbrace: \qquad P \cdot \mathrm{comp}_W(e) > Q \cdot S.
> $$
>
> Define the candidate hitting-set clause $`V(W) = \{ v \in \text{cand} : P \cdot \mathrm{comp}_W(v) \le Q \cdot S \}`$. Then every valid hypergraph $\mathcal{H}$ with $\text{chosen} \subseteq \mathcal{H} \subseteq \text{chosen} \cup \text{cand}$ and $\mathrm{LP}(\mathcal{H}) \ge P / Q$ satisfies $\mathcal{H} \cap V(W) \neq \emptyset$.

**Proof.** If $\mathcal{H} \cap V(W) = \emptyset$, then every $`e \in \mathcal{H} \cup \text{sing} \cup \{\emptyset\}`$ satisfies $`\mathrm{comp}_W(e) > \frac{Q}{P} S`$ (note also that any previously excluded sub-edge $e' \subset e \in \text{chosen}$ automatically satisfies $`\mathrm{comp}_W(e') \ge \mathrm{comp}_W(e) > \frac{Q}{P}S`$ since $`W_i \ge 0`$). By Lemma 4, $\mathrm{LP}(\mathcal{H}) < P / Q$, a contradiction. Hence if $V(W) = \emptyset$ the entire subtree is soundly pruned; otherwise partitioning the subtree disjointly by $`\{v_1 \in \mathcal{H}\},\; \{v_1 \notin \mathcal{H}, v_2 \in \mathcal{H}\},\; \dots,\; \{v_1,\dots,v_{m-1}\notin \mathcal{H}, v_m \in \mathcal{H}\}`$ for $`V(W)=\{v_1,\dots,v_m\}`$ is 100% exhaustive.

In `prove_b11_t4.cpp`, floating-point multiplicative weights (MWU) is used **solely as an untrusted oracle** to propose vectors $`w \in \mathbb{R}_{\ge 0}^{11}`$. Every proposed vector is quantized to exact integers $`W_i \in [0, 10^6]`$ ($S \le 1.1 \times 10^7$, so $P \cdot S < 2 \times 10^{10} \ll 2^{63} - 1$) and verified strictly via 64-bit integer multiplication `THR_P * comp_W_int(e, W) > THR_Q * S` before any pruning or clause extraction occurs. $\square$

---

## 4. Computational Results and Main Theorems

Executing `prove_b11_t4.cpp` on 28 CPU threads produces two exact 64-bit integer-certified runs (complete logs preserved in `logs/run_1481_1000.log` and `logs/run_1478_1000.log`):

| Certified Sweep | Total Nodes | Exact Integer Prunes (`pfast + pdual`) | Fallback (`fb`) | Survivors | Wall Time (28 threads) |
| :--- | ---: | ---: | ---: | ---: | ---: |
| **`P/Q = 1481/1000` (`1.481`)** | 13,472,813 | 10,825,492 | 0 | **0** | 67.755 s |
| **`P/Q = 1478/1000` (`1.478`)** | 17,796,264 | 14,289,111 | 0 | **11** (10 unique) | 85.116 s |

1. **Global Fractional Ceiling Run ($P/Q = 1481/1000 = 1.481$):**
   * All 8 exhaustive cases complete with **0 survivors** (`Case3`: 0, `Case2A`: 887 nodes / 0, `Case2Bi`: 161 / 0, `Case2Bii`: 831 / 0, `Case1A`: 12,967,397 / 0, `Case1B`: 503,537 / 0, `Case1C`: pruned at root / 0, `Case1D`: 0).
2. **Sharp Lower-Threshold Run ($P/Q = 1478/1000 = 1.478$):**
   * `Case3`, `Case2Bii`, `Case1A` (16,996,850 nodes), `Case1B` (797,017 nodes), `Case1C`, `Case1D` all terminate with **0 survivors**; only `Case2A` (10) and `Case2Bi` (1) produce survivors (`survivors_1478_1000.txt`), which deduplicate to **10 isomorphic copies of a single 66-edge maximal hypergraph $`\mathcal{H}^*`$** consisting of the 7 four-subsets forming the complement of the Fano plane $PG(2,2)$ on 7 blocks plus 32 triples and 27 pairs.
   * For every copy of $`\mathcal{H}^*`$, Lemma 4.2 certifies $`\mathrm{LP}(\mathcal{H}^*) \le 37/25 = 1.48`$ via exact integer dual $`W \in \{3, 4\}^{11}`$.
   * **Positive Control:** Solving (IP) on $`\mathcal{H}^*`$ at $k = 25$ and $k = 17$ explicitly constructs valid 11-block coverings for **`C(37, 25, 4) = 11`** (`positive_control_C_37_25_4_b11.txt`, 100% brute-force verified across all $`\binom{37}{4} = 66{,}045`$ four-subsets) and **`C(25, 17, 4) = 11`** (`positive_control_C_25_17_4_b11.txt`, 100% verified across all $`\binom{25}{4} = 12{,}650`$ four-subsets).
   * **Negative Control / Exact Integer Exclusion:** Every copy of $`\mathcal{H}^*`$ decomposes with **zero cross-edges** between the 7-block Fano support $U$ and the 4 outside blocks $`V_{\text{out}} = [11] \setminus U`$ (28 triples and 21 pairs lie entirely inside $U$; 4 triples and 6 pairs lie entirely inside $`V_{\text{out}}`$). Letting $`A = \sum_{\emptyset \neq E \subseteq U} m_E`$, $`B = \sum_{\emptyset \neq E \subseteq V_{\text{out}}} m_E`$, and $`Z = m_\emptyset`$ ($v = A + B + Z$), summing $`|B_i| \le k`$ over $U$ and over $`V_{\text{out}}`$ yields the two exact integer inequalities $3A + 7B + 7Z \le 7k$ and $4A + B + 4Z \le 4k$. These immediately certify (zero MILP solver needed, independently confirmed by HiGHS on all 10 distinct survivors of `1478/1000`):
     * $k = 16 \implies v \le \lfloor 37 \cdot 16 / 25 \rfloor = 23 < 24$
     * $k = 18 \implies v \le \lfloor 37 \cdot 18 / 25 \rfloor = 26 < 27$
     * $k = 20 \implies v \le \lfloor 37 \cdot 20 / 25 \rfloor = 29 < 30$
     * $k = 22 \implies v \le \lfloor 37 \cdot 22 / 25 \rfloor = 32 < 33$
     * $k = 23 \implies v \le 33 < 34$ (and $< 35$): if $v = A + B + Z \ge 34$, then $3v + 4(B + Z) \le 161 \implies B + Z \le \lfloor 59/4 \rfloor = 14$ and $v + 3(A + Z) \le 92 \implies A + Z \le \lfloor 58/3 \rfloor = 19$, giving $v \le (A+Z) + (B+Z) \le 33 < 34$, contradiction!
     * $k = 24 \implies v \le \lfloor 37 \cdot 24 / 25 \rfloor = 35 < 36$

### Main Theorem 1 (Sharp Fractional Phase Transition)

> Every $(v, k, 4)$-covering design with $b = 11$ blocks and $C(v-1, k-1, 3) \ge 7$, $C(v-2, k-2, 2) \ge 4$, $C(v-3, k-3, 1) \ge 2$ satisfies $v / k \le 37 / 25 = 1.48$, with equality attained for all $(v, k) = (37m, 25m)$ ($m \ge 1$).

### Main Theorem 2 (Infinite Exact Covering Families)

> For every integer pair $(v, k)$ with $k \ge 4$ and $v / k \ge 3/2$, $C(v, k, 4) \ge 12$. Combining with point blow-ups of the elementary 12-block coverings $C(9, 6, 4) = 12$ and $C(12, 8, 4) = 12$, we obtain:
>
> $$
> C(9m, 6m, 4) = 12 \quad \text{and} \quad C(12m, 8m, 4) = 12 \qquad (\forall m \ge 1).
> $$

### Main Theorem 3 (Four New Exact Covering Numbers and 27 Net-New Table Records)

Combining Main Theorem 1, Lemma 1, Lemma 2 ($C(33, 22, 3) \ge 7$), and exact integer exclusion on $`\mathcal{H}^*`$ at $k = 23$ establishes:

$$
C(24, 16, 4) = 12, \qquad C(27, 18, 4) = 12, \qquad C(34, 23, 4) = 12, \qquad C(36, 24, 4) = 12,
$$

together with $C(30, 20, 4) \ge 12$, $C(33, 22, 4) \ge 12$, $C(35, 23, 4) \ge 12$, and 20 cascaded Schönheim improvements across $`t \in \{5, 6, 7, 8\}`$ (all strictly beyond both the frozen March 2026 LJCR table and the October 2026 `arXiv:2610.31696` closure):

| Parameter | Old LB | New LB | Delta | Known UB | Status | Derivation |
| :--- | :---: | :---: | :---: | :---: | :--- | :--- |
| **`C(24,16,4)`** | 11 | **12** | +1 | 12 | **EXACT** | Direct (pure Schönheim `d1=7`) |
| **`C(27,18,4)`** | 11 | **12** | +1 | 12 | **EXACT** | Direct (pure Schönheim `d1=7`) |
| **`C(34,23,4)`** | 11 | **12** | +1 | 12 | **EXACT** | Direct (`1478/1000` MILP + Lemma 2 `C(33,22,3)>=7`) |
| **`C(36,24,4)`** | 11 | **12** | +1 | 12 | **EXACT** | Direct (pure Schönheim `d1=7`) |
| `C(30,20,4)` | 11 | **12** | +1 | 13 | Improved LB | Direct (pure Schönheim `d1=7`) |
| `C(33,22,4)` | 11 | **12** | +1 | 13 | Improved LB | Direct (pure Schönheim `d1=7`) |
| `C(35,23,4)` | 11 | **12** | +1 | 14 | Improved LB | Direct (pure Schönheim `d1=7`) |
| `C(25,17,5)` | 17 | **18** | +1 | 20 | Improved LB | Schönheim cascade from `C(24,16,4)>=12` |
| `C(28,19,5)` | 17 | **18** | +1 | 23 | Improved LB | Schönheim cascade from `C(27,18,4)>=12` |
| `C(31,21,5)` | 17 | **18** | +1 | 23 | Improved LB | Schönheim cascade from `C(30,20,4)>=12` |
| `C(34,23,5)` | 17 | **18** | +1 | 24 | Improved LB | Schönheim cascade from `C(33,22,4)>=12` |
| `C(35,24,5)` | 17 | **18** | +1 | 22 | Improved LB | Schönheim cascade from `C(34,23,4)>=12` |
| `C(36,24,5)` | 17 | **18** | +1 | 24 | Improved LB | Schönheim cascade from `C(35,23,4)>=12` |
| `C(37,25,5)` | 17 | **18** | +1 | 22 | Improved LB | Schönheim cascade from `C(36,24,4)>=12` |
| `C(26,18,6)` | 25 | **26** | +1 | 34 | Improved LB | Schönheim cascade |
| `C(29,20,6)` | 25 | **27** | +2 | 37 | Improved LB | Schönheim cascade |
| `C(32,22,6)` | 25 | **27** | +2 | 38 | Improved LB | Schönheim cascade |
| `C(35,24,6)` | 25 | **27** | +2 | 40 | Improved LB | Schönheim cascade |
| `C(36,25,6)` | 25 | **26** | +1 | 36 | Improved LB | Schönheim cascade |
| `C(37,25,6)` | 26 | **27** | +1 | 44 | Improved LB | Schönheim cascade |
| `C(27,19,7)` | 36 | **37** | +1 | 49 | Improved LB | Schönheim cascade |
| `C(30,21,7)` | 36 | **39** | +3 | 62 | Improved LB | Schönheim cascade |
| `C(33,23,7)` | 36 | **39** | +3 | 62 | Improved LB | Schönheim cascade |
| `C(36,25,7)` | 36 | **39** | +3 | 64 | Improved LB | Schönheim cascade |
| `C(28,20,8)` | 51 | **52** | +1 | 87 | Improved LB | Schönheim cascade |
| `C(31,22,8)` | 51 | **55** | +4 | 96 | Improved LB | Schönheim cascade |
| `C(34,24,8)` | 51 | **56** | +5 | 103 | Improved LB | Schönheim cascade |

---

## 5. Independent Reproduction Instructions

```bash
# 1. Compile the self-contained C++14 exact 64-bit integer prover (zero third-party libs)
g++ -O3 -std=c++14 -pthread prove_b11_t4.cpp -o prove_b11_t4

# 2. Run the two certified sweeps (~2.5 minutes total on 28 cores; ~60 minutes on 1 core)
./prove_b11_t4 1481 1000 28 survivors_1481_1000.txt
./prove_b11_t4 1478 1000 28 survivors_1478_1000.txt

# 3. Run the independent Python verification suite (requires numpy + scipy)
python verify_all_proofs.py
```

All checksums of source code, execution logs, survivor lists, positive-control coverings, and summary tables are recorded in `SHA256SUMS.txt`.
