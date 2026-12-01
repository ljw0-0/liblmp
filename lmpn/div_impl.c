#include "lmp.h"
#include <string.h>

#define DIV_DC_THRESHOLD 200

static int lmpn_divmod_3n_2n_ws(limb_t *q, limb_t *a, size_t n,
                                const limb_t *b, size_t m, limb_t *ws);

static void lmpn_divmod_knuth(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m) {
    for (size_t i=n-1;i>=m;--i) {
        q[i-m] = limb_div(a[i], a[i-1], b[m-1]);
        limb_t borrow = lmpn_submul_1(a+i-m, b, m, q[i-m]);
        while (borrow > a[i]) {
            --q[i-m];
            borrow -= lmpn_add_n(a+i-m, a+i-m, b, m);
        }
        a[i] -= borrow;
    }
}

static size_t lmpn_divmod_3n_2n_ws_size(size_t n, size_t m);

static size_t lmpn_divmod_2n_n_ws_size(size_t n, size_t m) {
    size_t lo, hi, first, second;
    if (n - m < DIV_DC_THRESHOLD) return 0;
    lo = m >> 1;
    hi = m - lo;
    first = lmpn_divmod_3n_2n_ws_size(n - hi, m);
    second = lmpn_divmod_3n_2n_ws_size(m + lo, m);
    return first > second ? first : second;
}

static size_t lmpn_divmod_3n_2n_ws_size(size_t n, size_t m) {
    size_t k, division_ws, multiply_ws;
    if (n - m < DIV_DC_THRESHOLD || n - m < m - (m >> 1)) return 0;
    k = n - m;
    division_ws = lmpn_divmod_2n_n_ws_size(2 * k, k);
    multiply_ws = m + lmpn_mul_ws_size(m - k, k);
    return division_ws > multiply_ws ? division_ws : multiply_ws;
}

static size_t lmpn_divmod_dc_ws_size(size_t n, size_t m) {
    size_t ws = 0, part;
    while (n > 2 * m) {
        part = lmpn_divmod_2n_n_ws_size(2 * m, m);
        if (part > ws) ws = part;
        n -= m;
    }
    if (n > 3 * m / 2)
        part = lmpn_divmod_2n_n_ws_size(n, m);
    else if (n - m >= DIV_DC_THRESHOLD)
        part = lmpn_divmod_3n_2n_ws_size(n, m);
    else
        part = 0;
    return part > ws ? part : ws;
}

static int lmpn_divmod_2n_n_ws(limb_t *q, limb_t *a, size_t n,
                               const limb_t *b, size_t m, limb_t *ws) {
    //printf("%d %d\n", n, m);
    if (n-m < DIV_DC_THRESHOLD) {
        lmpn_divmod_knuth(q, a, n, b, m);
        return 0;
    }
    size_t lo = m>>1, hi = m-lo;
    assert(3*m/2 < n);
    assert(n <= 2*m);
    assert(m+hi <= n);
    assert(hi >= lo);
    assert(b[m-1] >> (LIMB_WIDTH-1));
    assert(b[m-1] >= a[n-1]);
    if (LMP_UNLIKELY(lmpn_divmod_3n_2n_ws(q+hi, a+hi, n-hi, b, m, ws))) return 1;
    if (m & 1) {
        // i-m = hi-1, i=m+hi-1
        q[hi-1] = limb_div(a[m+hi-1], a[m+hi-2], b[m-1]);
        limb_t borrow = lmpn_submul_1(a+hi-1, b, m, q[hi-1]);
        while (borrow > a[m+hi-1]) {
            --q[hi-1];
            borrow -= lmpn_add_n(a+hi-1, a+hi-1, b, m);
        }
        a[m+hi-1] -= borrow;
    }
    return lmpn_divmod_3n_2n_ws(q, a, m+lo, b, m, ws);
}

static int lmpn_divmod_3n_2n_ws(limb_t *q, limb_t *a, size_t n,
                                const limb_t *b, size_t m, limb_t *ws) {
    if (n-m < DIV_DC_THRESHOLD || n-m < m-(m>>1)) {
        lmpn_divmod_knuth(q, a, n, b, m);
        return 0;
    }
    size_t lo = m>>1, hi = m-lo;
    assert(m < n);
    assert(n <= (3*m)/2);
    assert(hi >= lo);
    assert((b[m-1] >> (LIMB_WIDTH-1)));
    assert(b[m-1] >= a[n-1]);

    assert(lmpn_cmp(a+hi+lo, b+lo, hi) == -1);
    limb_t k = n-m; // n>=2*k = 2n-2m -> n - 2m <= 0, m >= k -> m>=n-m -> 2m>=n
    // n-m >= 2m-n -> 2n >= 3m -> n >= 1.5m
    if (LMP_UNLIKELY(lmpn_divmod_2n_n_ws(q, a+n-2*k, 2*k, b+m-k, k, ws))) return 1;
    limb_t *d = ws;
    limb_t *mul_ws = ws + m;
    lmpn_mul_ws(d, b, m-k, q, n-m, mul_ws);
    int borrow = lmpn_sub(a, a, n, d, m);

    while (borrow) {
        lmpn_sub_1(q, q, n-m, 1);
        borrow -= lmpn_add(a, a, n, b, m);
    }

    assert(lmpn_cmp(a, b, m) < 0);
    return 0;
}

static int lmpn_divmod_dc_ws(limb_t *q, limb_t *a, size_t n,
                             const limb_t *b, size_t m, limb_t *ws) {
    while (n > 2*m) {
        n -= m;
        if (LMP_UNLIKELY(lmpn_divmod_2n_n_ws(q+n-m, a+n-m, 2*m, b, m, ws))) return 1;
    }
    if (n > 3*m/2) return lmpn_divmod_2n_n_ws(q, a, n, b, m, ws);
    else if (n - m >= DIV_DC_THRESHOLD) return lmpn_divmod_3n_2n_ws(q, a, n, b, m, ws);
    else if (n >= m) {lmpn_divmod_knuth(q, a, n, b, m); return 0;}
    else return 0;
}

size_t _lmpn_div_qr_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    if (n-m < DIV_DC_THRESHOLD) return 0;
    return lmpn_divmod_dc_ws_size(n, m);
}

size_t _lmpn_div_r_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    if (n-m < DIV_DC_THRESHOLD) return 0;
    return n - m + lmpn_divmod_dc_ws_size(n, m);
}

int _lmpn_div_qr_ws(limb_t *q, limb_t *a, size_t n, const limb_t *b,
                    size_t m, limb_t *ws) {
    assert(n >= m && m >= 1);
    assert(b[m-1] >> (LIMB_WIDTH-1));
    if (n-m < DIV_DC_THRESHOLD) {lmpn_divmod_knuth(q, a, n, b, m); return 0;}
    else return lmpn_divmod_dc_ws(q, a, n, b, m, ws);
}

int _lmpn_div_r_ws(limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    assert(n >= m && m >= 1);
    assert(b[m-1] >> (LIMB_WIDTH-1));
    if (n-m < DIV_DC_THRESHOLD) {
        for (size_t i=n-1;i>=m;--i) {
            limb_t borrow = lmpn_submul_1(a+i-m, b, m, limb_div(a[i], a[i-1], b[m-1]));
            while (borrow > a[i]) borrow -= lmpn_add_n(a+i-m, a+i-m, b, m);
            a[i] -= borrow;
        }
        return 0;
    } else {
        limb_t *q = ws;
        return lmpn_divmod_dc_ws(q, a, n, b, m, ws + (n - m));
    }
}

int _lmpn_div_qr(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m) {
    size_t ws_size = _lmpn_div_qr_ws_size(n, m);
    limb_t *ws = ws_size ? lmpn_alloc(ws_size) : NULL;
    if (LMP_UNLIKELY(ws_size && !ws)) return 1;
    int ret = _lmpn_div_qr_ws(q, a, n, b, m, ws);
    free(ws);
    return ret;
}

int _lmpn_div_r(limb_t *a, size_t n, const limb_t *b, size_t m) {
    size_t ws_size = _lmpn_div_r_ws_size(n, m);
    limb_t *ws = ws_size ? lmpn_alloc(ws_size) : NULL;
    if (LMP_UNLIKELY(ws_size && !ws)) return 1;
    int ret = _lmpn_div_r_ws(a, n, b, m, ws);
    free(ws);
    return ret;
}