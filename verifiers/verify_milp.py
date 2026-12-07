"""Independent unpruned HiGHS MILP verifier (scipy.optimize.milp) for N_{>= k}."""
import os
import sys
import time
import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp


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


def milp_unpruned_check(n, adj, k, time_limit=60.0):
    A = np.array([[(adj[u] >> v) & 1 for v in range(n)] for u in range(n)], dtype=np.float64)
    d = A.sum(axis=1)
    for r in range(n):
        min_sz = max(k, r + 1)
        if min_sz > n:
            continue
        M1, M2 = A.copy(), A.copy()
        M1[np.arange(n), np.arange(n)] -= r
        M2[np.arange(n), np.arange(n)] += d - r
        M = np.vstack([M1, M2, np.ones((1, n), dtype=np.float64)])
        lb = np.concatenate([np.zeros(n), np.full(n, -np.inf), [float(min_sz)]])
        ub = np.concatenate([np.full(n, np.inf), d, [float(n)]])
        res = milp(c=np.zeros(n), integrality=np.ones(n, np.int32), bounds=Bounds(0.0, 1.0),
                   constraints=LinearConstraint(M, lb, ub),
                   options={"presolve": True, "mip_rel_gap": 0.0, "time_limit": time_limit})
        if res.status == 0:
            S = [i for i in range(n) if res.x[i] > 0.5]
            return False, r, S
        if res.status != 2:
            raise RuntimeError(f"HiGHS unexpected status={res.status} at r={r}")
    return True, None, None


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    default_g6 = os.path.join(os.path.dirname(here), "data", "witness_ge8_n36_primary.g6")
    g6_path = sys.argv[1] if len(sys.argv) > 1 else default_g6
    k = int(sys.argv[2]) if len(sys.argv) > 2 else 8
    with open(g6_path, "r", encoding="utf-8") as f:
        ln = next(x.strip() for x in f if x.strip())
    n, adj = decode_g6(ln)
    t0 = time.perf_counter()
    ok, hit_r, hit_S = milp_unpruned_check(n, adj, k)
    dt = time.perf_counter() - t0
    if not ok:
        print(f"HIGHS_FOUND_REGULAR: r={hit_r} S={hit_S} ({dt:.4f}s)")
        sys.exit(1)
    print(f"HIGHS_UNPRUNED_CERTIFIED: {n}/{n} INFEASIBLE status==2 (elapsed={dt:.4f}s)")


if __name__ == "__main__":
    main()
