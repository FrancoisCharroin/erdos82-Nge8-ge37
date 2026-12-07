/* Exact C99 discrete verifier for Erdős #82 (N_{>= k_min}, n <= 64).
 * Zero external libraries. Compile:
 *   gcc -O3 -march=native -std=c99 -Wall -Wextra -Werror verify_exact_k.c -o verify_exact_k.exe
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static inline int pop64(uint64_t x) {
    return __builtin_popcountll(x);
}

static inline int ctz64(uint64_t x) {
    return __builtin_ctzll(x);
}

static inline uint64_t full_mask(int n) {
    return (n >= 64) ? ~0ULL : ((1ULL << n) - 1ULL);
}

static int decode_g6(const char *s, int *n_out, uint64_t *adj) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' '))
        len--;
    if (len == 0) return -1;
    int n = 0;
    size_t pos = 0;
    if ((unsigned char)s[0] == 126u) {
        if (len < 4 || (unsigned char)s[1] == 126u) return -1;
        n = (((unsigned char)s[1] - 63) << 12) |
            (((unsigned char)s[2] - 63) << 6) |
            ((unsigned char)s[3] - 63);
        pos = 4;
    } else {
        n = (unsigned char)s[0] - 63;
        pos = 1;
    }
    if (n <= 0 || n > 64) return -1;
    size_t exp_chars = (size_t)((n * (n - 1) / 2 + 5) / 6);
    if (len != pos + exp_chars) return -1;
    memset(adj, 0, sizeof(uint64_t) * 64);
    int bit_idx = 5;
    for (int j = 1; j < n; j++) {
        for (int i = 0; i < j; i++) {
            int val = (unsigned char)s[pos] - 63;
            if (val < 0 || val > 63) return -1;
            if ((val >> bit_idx) & 1) {
                adj[i] |= (1ULL << j);
                adj[j] |= (1ULL << i);
            }
            if (--bit_idx < 0) {
                bit_idx = 5;
                pos++;
            }
        }
    }
    *n_out = n;
    return 0;
}

static int verify_mask_exact(const uint64_t *adj, int n, int k_min, int r, uint64_t mask) {
    int sz = pop64(mask);
    if (sz < k_min || sz <= r) return 0;
    for (uint64_t m = mask; m; ) {
        int v = ctz64(m);
        m &= m - 1ULL;
        if (v >= n || pop64(adj[v] & mask) != r) return 0;
    }
    return 1;
}

static uint64_t r_core_prune(const uint64_t *adj, uint64_t alive, int r, int req, int min_non) {
    while (alive) {
        int na = pop64(alive);
        if (na < req) return 0ULL;
        int changed = 0;
        for (uint64_t m = alive; m; ) {
            uint64_t lsb = m & (~m + 1ULL);
            int v = ctz64(lsb);
            m ^= lsb;
            int dv = pop64(adj[v] & alive);
            if (dv < r || (na - 1 - dv) < min_non) {
                alive ^= lsb;
                changed = 1;
            }
        }
        if (!changed) break;
    }
    return alive;
}

static int solve_regular_ge_k(const uint64_t *adj, int n, int k_min, int count_mode,
                              int cap, int *out_r, uint64_t *out_mask, int hist[65][65]) {
    uint64_t full = full_mask(n);
    uint64_t st_ch[256], st_ca[256];
    int total_hits = 0;
    if (count_mode) memset(hist, 0, sizeof(int) * 65 * 65);

    for (int r = 0; r < n; r++) {
        int req = (k_min > r + 1) ? k_min : (r + 1);
        if ((r & 1) && (req & 1)) req++;
        if (req > n) continue;
        int min_non = req - 1 - r;
        uint64_t alive = r_core_prune(adj, full, r, req, min_non);
        if (pop64(alive) < req) continue;

        int top = 0;
        st_ch[top] = 0ULL;
        st_ca[top] = alive;
        top++;

        while (top > 0) {
            if (count_mode && total_hits >= cap) return total_hits;
            top--;
            uint64_t ch = st_ch[top], ca = st_ca[top];
            int ok = 1;
            for (;;) {
                int tot = pop64(ch) + pop64(ca);
                if (tot < req) { ok = 0; break; }
                int changed = 0;
                for (uint64_t m = ch; m; ) {
                    int v = ctz64(m);
                    m &= m - 1ULL;
                    int din = pop64(adj[v] & ch);
                    uint64_t rem_nb = adj[v] & ca;
                    int drem = pop64(rem_nb);
                    if (din > r || din + drem < r || (tot - 1 - din - drem) < min_non) {
                        ok = 0; break;
                    }
                    if (din == r && rem_nb) {
                        ca ^= rem_nb;
                        tot -= drem;
                        changed = 1;
                    } else if (din + drem == r && rem_nb) {
                        ch |= rem_nb;
                        ca ^= rem_nb;
                        changed = 1;
                    }
                }
                if (!ok) break;
                if (changed) continue;
                for (uint64_t m = ca; m; ) {
                    uint64_t lsb = m & (~m + 1ULL);
                    int v = ctz64(lsb);
                    m ^= lsb;
                    int win = pop64(adj[v] & ch);
                    int wrem = pop64(adj[v] & ca);
                    if (win > r || win + wrem < r || (tot - 1 - win - wrem) < min_non) {
                        ca ^= lsb;
                        tot--;
                        changed = 1;
                    }
                }
                if (!changed) break;
            }
            if (!ok) continue;

            int tot = pop64(ch) + pop64(ca);
            if (tot == req && ca) {
                ch |= ca;
                ca = 0ULL;
                if (verify_mask_exact(adj, n, k_min, r, ch)) {
                    if (!count_mode) { *out_r = r; *out_mask = ch; return 1; }
                    hist[pop64(ch)][r]++;
                    total_hits++;
                }
                continue;
            }

            int best_u = -1, best_sl = n + 1;
            for (uint64_t m = ch; m; ) {
                int v = ctz64(m);
                m &= m - 1ULL;
                int din = pop64(adj[v] & ch);
                if (din < r) {
                    int sl = din + pop64(adj[v] & ca) - r;
                    if (sl < best_sl) { best_sl = sl; best_u = v; }
                }
            }

            if (best_u >= 0) {
                uint64_t cands = adj[best_u] & ca;
                if (!cands) continue;
                uint64_t bv = 0ULL;
                int best_in = -1, best_ca = n + 1;
                for (uint64_t m = cands; m; ) {
                    uint64_t lsb = m & (~m + 1ULL);
                    int x = ctz64(lsb);
                    m ^= lsb;
                    int xi = pop64(adj[x] & ch), xc = pop64(adj[x] & ca);
                    if (xi > best_in || (xi == best_in && xc < best_ca)) {
                        best_in = xi; best_ca = xc; bv = lsb;
                    }
                }
                st_ch[top] = ch;          st_ca[top] = ca ^ bv; top++;
                st_ch[top] = ch | bv;     st_ca[top] = ca ^ bv; top++;
            } else {
                if (ch && pop64(ch) >= req && verify_mask_exact(adj, n, k_min, r, ch)) {
                    if (!count_mode) { *out_r = r; *out_mask = ch; return 1; }
                    if (!ca) {
                        hist[pop64(ch)][r]++;
                        total_hits++;
                    }
                }
                if (ca) {
                    uint64_t bv = 0ULL;
                    int bd = n + 1;
                    for (uint64_t m = ca; m; ) {
                        uint64_t lsb = m & (~m + 1ULL);
                        int v = ctz64(lsb);
                        m ^= lsb;
                        int d = pop64(adj[v] & ca);
                        if (d < bd) { bd = d; bv = lsb; }
                    }
                    st_ch[top] = ch;      st_ca[top] = ca ^ bv; top++;
                    st_ch[top] = ch | bv; st_ca[top] = ca ^ bv; top++;
                }
            }
        }
    }
    return count_mode ? total_hits : 0;
}

int main(int argc, char **argv) {
    int hist_mode = 0;
    const char *path = NULL;
    int k_min = 8, cap = 4096;
    int pos = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--hist") == 0) { hist_mode = 1; continue; }
        if (pos == 0) path = argv[i];
        else if (pos == 1) k_min = atoi(argv[i]);
        else if (pos == 2) cap = atoi(argv[i]);
        pos++;
    }
    if (!path) {
        fprintf(stderr, "Usage: %s [--hist] <file.g6> [k_min=8] [cap=4096]\n", argv[0]);
        return 2;
    }
    FILE *fp = fopen(path, "r");
    if (!fp) { perror("fopen"); return 2; }
    clock_t t0 = clock();
    char line[1024];
    uint64_t adj[64];
    int graphs = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '\n' || line[0] == '\r') continue;
        int n = 0, out_r = -1;
        uint64_t out_mask = 0ULL;
        if (decode_g6(line, &n, adj) != 0) {
            fprintf(stderr, "Invalid graph6 line\n");
            fclose(fp);
            return 2;
        }
        graphs++;
        if (hist_mode) {
            int hist[65][65];
            int tot = solve_regular_ge_k(adj, n, k_min, 1, cap, &out_r, &out_mask, hist);
            printf("HIST graph=%d n=%d k_min=%d total=%d%s\n",
                   graphs, n, k_min, tot, (tot >= cap) ? " (CAPPED)" : "");
            for (int s = k_min; s <= n; s++) {
                for (int r = 0; r < s; r++) {
                    if (hist[s][r] > 0)
                        printf("  (s=%d, r=%d): %d\n", s, r, hist[s][r]);
                }
            }
        } else if (solve_regular_ge_k(adj, n, k_min, 0, 1, &out_r, &out_mask, NULL)) {
            printf("FOUND_REGULAR_SUBGRAPH graph=%d n=%d r=%d order=%d mask=0x%llx\n",
                   graphs, n, out_r, pop64(out_mask), (unsigned long long)out_mask);
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    double el = (double)(clock() - t0) / CLOCKS_PER_SEC;
    if (!hist_mode)
        printf("CERTIFIED_FREE_OF_REGULAR_SUBGRAPHS_GE_%d graphs=%d elapsed=%.4fs\n",
               k_min, graphs, el);
    else
        printf("HIST_DONE graphs=%d elapsed=%.4fs\n", graphs, el);
    return 0;
}
