# Witness for $N_{\ge 8} \ge 37$ ($F(36) \le 7$) — Erdős Problem #82

This repository provides a self-contained, zero-trust verification package for an explicit **36-vertex, 318-edge** simple undirected graph $G_{36}$ containing **no induced regular subgraph of order $\ge 8$**, establishing the lower bound:

$$N_{\ge 8} \ge 37 \qquad (F(36) \le 7)$$

for Erdős Problem #82, extending our constructive regular-Ramsey witness series beyond $N_{\ge 7} \ge 31$ ([DOI: 10.5281/zenodo.24908196](https://doi.org/10.5281/zenodo.24908196)).

---

## 1. Witness Data (`data/`)

- `data/witness_ge8_n36_primary.g6`: primary triple-certified 36-vertex witness $G_{36}$:
```text
cIozFYDYv{n|~~b\H~~\H~F`MCCG@b[xkHjyAqBOO?@^~~~B`GTR^n_|b`?gYG?MGFg@ILcolC}V~MWZVoGJ\^xqf[Ua?WMI|rlm`xJYqt
```
- `data/witness_ge8_n36_pool32.g6`: pool of 32 certified 36-vertex witnesses avoiding all induced regular subgraphs of order $\ge 8$.
- `data/w1_witness_ge8_n36.json`: full adjacency bitmask, edge list, sorted degree sequence, and certification record for $G_{36}$.

---

## 2. Exact Graph Invariants ($G_{36}$) & Structural Notes

| Property | Value |
|---|---|
| Order $n$ | `36` |
| Edges $m$ | `318` (density `50.48%`) |
| Sorted degree sequence | `[4, 9, 9, 10, 10, 10, 12, 12, 13, 14, 14, 14, 15, 15, 15, 15, 16, 17, 18, 18, 19, 20, 20, 20, 21, 23, 23, 23, 24, 24, 24, 25, 25, 26, 27, 32]` |
| Degree assortativity $r$ | `-0.1983` |
| Clique number $\omega(G_{36})$ | `7` |
| Independence number $\alpha(G_{36})$ | `7` |
| Induced regular subgraphs of order $7$ | `1087` |
| Max order of an induced regular subgraph $F(G_{36})$ | `7` (`0` induced regular subgraphs of order $\ge 8$) |

**Structural Notes:**
- **Split-logistic geometry:** $G_{36}$ exhibits a strongly disassortative degree staircase (`deg = [4..32]`, $r = -0.1983$), separating low-degree and high-degree vertices to suppress balanced regular neighborhoods.
- **$K_7 / I_7$ saturation:** Both $\omega(G_{36}) = 7$ and $\alpha(G_{36}) = 7$ sit tightly at the $k - 1 = 7$ boundary without forming any $K_8$ or $I_8$.
- **Parity effect at $s = 8$:** For odd degree $r$, an $r$-regular subgraph must have even order $s$; consequently $s = 8$ admits all parities $r \in \{0,\dots,7\}$, making $s = 8$ the dominant constraint frontier (`sub7 = 1087`).

---

## 3. Verification (`verifiers/`)

### 1) Standalone C99 Exact Verifier (`verifiers/verify_exact_k.c`)
```bash
gcc -O3 -std=c99 -Wall -Wextra -Werror verifiers/verify_exact_k.c -o verify_exact_k
./verify_exact_k data/witness_ge8_n36_primary.g6 8
./verify_exact_k data/witness_ge8_n36_pool32.g6 8
```

### 2) Zero-Dependency Pure Python Verifier (`verifiers/verify_exact_pure.py`)
```bash
python3 verifiers/verify_exact_pure.py data/witness_ge8_n36_primary.g6 8
```

### 3) Independent SAT Verifier (`verifiers/verify_sat.py` — PySAT `Cadical195`, 36/36 UNSAT)
```bash
pip install python-sat
python3 verifiers/verify_sat.py data/witness_ge8_n36_primary.g6 8
```

### 4) Independent Unpruned HiGHS MILP Verifier (`verifiers/verify_milp.py` — 36/36 INFEASIBLE)
```bash
pip install numpy scipy
python3 verifiers/verify_milp.py data/witness_ge8_n36_primary.g6 8
```

---

## 4. References

- P. Erdős, S. Fajtlowicz, and W. Staton, *Degree sequences in triangle-free graphs*, Discrete Math. **92** (1991), 85–88 (Erdős Problem #82, posed 1988).
- P. W. Dyson and B. D. McKay, *Induced regular subgraphs* (2026), [arXiv:2604.08215](https://arxiv.org/abs/2604.08215).
- A. E. Levy, *Constructive bounds for induced regular subgraphs* (2026), [arXiv:2608.08169](https://arxiv.org/abs/2608.08169).
- F. Charroin, *Witness for $N_{\ge 7} \ge 31$ ($F(30) \le 6$) — Erdős Problem #82* (2026), [DOI: 10.5281/zenodo.24908196](https://doi.org/10.5281/zenodo.24908196).
- OEIS [A394563](https://oeis.org/A394563) ($N_{\ge k}$) and [A390257](https://oeis.org/A390257) ($F(n)$).
