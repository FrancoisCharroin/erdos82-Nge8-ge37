"""Independent PySAT (Cadical195) Sinz sequential-counter SAT verifier for N_{>= k}."""
import os
import sys
import time
from pysat.solvers import Cadical195


def decode_g6(line):
    s = line.strip()
    if ord(s[0]) == 126:
        n = ((ord(s[1]) - 63) << 12) | ((ord(s[2]) - 63) << 6) | (ord(s[3]) - 63)
        pos = 4
    else:
        n = ord(s[0]) - 63
        pos = 1
    bits = [((ord(ch) - 63) >> sh) & 1 for ch in s[pos:] for sh in range(5, -1, -1)]
    adj, p = [0] * n, 0
    for j in range(1, n):
        for i in range(j):
            if bits[p]:
                adj[i] |= 1 << j
                adj[j] |= 1 << i
            p += 1
    return n, adj


def _sinz_at_most(lits, cap, guard, next_var, clauses):
    m = len(lits)
    if cap >= m:
        return next_var
    if cap <= 0:
        for l in lits:
            clauses.append([-guard, -l] if guard else [-l])
        return next_var
    s = [[next_var + i * cap + j for j in range(cap)] for i in range(m - 1)]
    next_var += (m - 1) * cap
    clauses.append([-lits[0], s[0][0]])
    for j in range(1, cap):
        clauses.append([-s[0][j]])
    for i in range(1, m - 1):
        clauses.extend([[-lits[i], s[i][0]], [-s[i - 1][0], s[i][0]]])
        for j in range(1, cap):
            clauses.extend([[-s[i - 1][j], s[i][j]], [-lits[i], -s[i - 1][j - 1], s[i][j]]])
        clauses.append(([-guard] if guard else []) + [-lits[i], -s[i - 1][cap - 1]])
    clauses.append(([-guard] if guard else []) + [-lits[m - 1], -s[m - 2][cap - 1]])
    return next_var


def build_cnf_for_r(n, adj, r, k):
    min_sz = max(k, r + 1)
    clauses, nv = [], n + 1
    if min_sz > n:
        clauses.append([])
        return nv - 1, clauses
    nv = _sinz_at_most([-(v + 1) for v in range(n)], n - min_sz, None, nv, clauses)
    for v in range(n):
        g = v + 1
        nbrs = [u + 1 for u in range(n) if (adj[v] >> u) & 1]
        if len(nbrs) < r:
            clauses.append([-g])
            continue
        if r > 0:
            nv = _sinz_at_most([-l for l in nbrs], len(nbrs) - r, g, nv, clauses)
        if len(nbrs) > r:
            nv = _sinz_at_most(nbrs, r, g, nv, clauses)
    return nv - 1, clauses


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    default_g6 = os.path.join(os.path.dirname(here), "data", "witness_ge8_n36_primary.g6")
    g6_path = sys.argv[1] if len(sys.argv) > 1 else default_g6
    k = int(sys.argv[2]) if len(sys.argv) > 2 else 8
    with open(g6_path, "r", encoding="utf-8") as f:
        lines = [ln.strip() for ln in f if ln.strip()]
    t0 = time.perf_counter()
    for idx, ln in enumerate(lines, 1):
        n, adj = decode_g6(ln)
        for r in range(n):
            _, clauses = build_cnf_for_r(n, adj, r, k)
            with Cadical195(bootstrap_with=clauses) as solver:
                if solver.solve():
                    print(f"SAT_FOUND_REGULAR graph={idx} n={n} r={r}")
                    sys.exit(1)
    dt = time.perf_counter() - t0
    print(f"SAT_CERTIFIED_UNSAT: {n}/{n} UNSAT per graph (Cadical195, graphs={len(lines)}, elapsed={dt:.4f}s)")


if __name__ == "__main__":
    main()
