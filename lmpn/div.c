#include "lmp.h"
#include <string.h>

static size_t div_generic_ws_size(size_t n, size_t m, int with_q) {
    size_t core_ws_size = with_q ? _lmpn_div_qr_ws_size(n, m)
                                 : _lmpn_div_r_ws_size(n, m);
    return n + m + core_ws_size;
}

size_t lmpn_div_qr_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    return div_generic_ws_size(n, m, 1);
}

size_t lmpn_div_q_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    return div_generic_ws_size(n, m, 1);
}

size_t lmpn_div_r_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    return div_generic_ws_size(n, m, 0);
}

size_t lmpn_cdiv_qr_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    return div_generic_ws_size(n, m, 1);
}

size_t lmpn_cdiv_q_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    return div_generic_ws_size(n, m, 1);
}

size_t lmpn_cdiv_r_ws_size(size_t n, size_t m) {
    assert(n >= m && m >= 1);
    return div_generic_ws_size(n, m, 0);
}

static int generic_ws(limb_t *q, limb_t *r, int cdiv,
                     const limb_t *a, size_t n, const limb_t *b, size_t m,
                     limb_t *ws) {
    limb_t *tmp_a, *tmp_b, *core_ws;
    int clz;

    assert(n >= m && m >= 1);
    tmp_a = ws;
    tmp_b = tmp_a + n;
    clz = limb_clz(b[m - 1]);

    if (clz) {
        limb_t hi;
        limb_t *tp;
        core_ws = tmp_b + m;
        hi = lmpn_lshift(tmp_a, a, n, clz);
        lmpn_lshift(tmp_b, b, m, clz);
        tp = tmp_a + n - m;

        if (q) {
            limb_t qh = limb_div(hi, tmp_a[n - 1], tmp_b[m - 1]);
            limb_t borrow = lmpn_submul_1(tp, tmp_b, m, qh);
            while (borrow > hi) {
                --qh;
                borrow -= lmpn_add_n(tp, tp, tmp_b, m);
            }
            q[n - m] = qh;
        } else {
            limb_t borrow = lmpn_submul_1(tp, tmp_b, m,
                                          limb_div(hi, tmp_a[n - 1], tmp_b[m - 1]));
            while (borrow > hi) borrow -= lmpn_add_n(tp, tp, tmp_b, m);
        }

        if (n > m) {
            if (q) {
                if (LMP_UNLIKELY(_lmpn_div_qr_ws(q, tmp_a, n, tmp_b, m, core_ws)))
                    return 1;
            } else if (LMP_UNLIKELY(_lmpn_div_r_ws(tmp_a, n, tmp_b, m, core_ws))) {
                return 1;
            }
        }

        if (cdiv && !lmpn_is_zero(tmp_a, m)) {
            if (q) lmpn_add_1(q, q, n - m + 1, 1);
            if (r) lmpn_subrsh_n(r, b, tmp_a, m, clz);
        } else if (r) {
            lmpn_rshift(r, tmp_a, m, clz);
        }
    } else {
        memcpy(tmp_a, a, n * sizeof(limb_t));
        core_ws = tmp_b;
        if (tmp_a[n - 1] >= b[m - 1]) {
            limb_t *tp = tmp_a + n - m;
            limb_t qh = tmp_a[n - 1] / b[m - 1];
            limb_t borrow = lmpn_submul_1(tp, b, m, qh);
            while (borrow) {
                --qh;
                borrow -= lmpn_add_n(tp, tp, b, m);
            }
            if (q) q[n - m] = qh;
        } else {
            if (q) q[n - m] = 0;
        }

        if (n > m) {
            if (q) {
                if (LMP_UNLIKELY(_lmpn_div_qr_ws(q, tmp_a, n, b, m, core_ws)))
                    return 1;
            } else if (LMP_UNLIKELY(_lmpn_div_r_ws(tmp_a, n, b, m, core_ws))) {
                return 1;
            }
        }

        if (cdiv && !lmpn_is_zero(tmp_a, m)) {
            if (q) lmpn_add_1(q, q, n - m + 1, 1);
            if (r) lmpn_sub_n(r, b, tmp_a, m);
        } else if (r) {
            memcpy(r, tmp_a, m * sizeof(limb_t));
        }
    }
    return 0;
}

int lmpn_div_qr_ws(limb_t *q, limb_t *r, const limb_t *a, size_t n,
                   const limb_t *b, size_t m, limb_t *ws) {
    return generic_ws(q, r, 0, a, n, b, m, ws);
}

int lmpn_div_q_ws(limb_t *q, const limb_t *a, size_t n,
                  const limb_t *b, size_t m, limb_t *ws) {
    return generic_ws(q, NULL, 0, a, n, b, m, ws);
}

int lmpn_div_r_ws(limb_t *r, const limb_t *a, size_t n,
                  const limb_t *b, size_t m, limb_t *ws) {
    return generic_ws(NULL, r, 0, a, n, b, m, ws);
}

int lmpn_cdiv_qr_ws(limb_t *q, limb_t *r, const limb_t *a, size_t n,
                    const limb_t *b, size_t m, limb_t *ws) {
    return generic_ws(q, r, 1, a, n, b, m, ws);
}

int lmpn_cdiv_q_ws(limb_t *q, const limb_t *a, size_t n,
                   const limb_t *b, size_t m, limb_t *ws) {
    return generic_ws(q, NULL, 1, a, n, b, m, ws);
}

int lmpn_cdiv_r_ws(limb_t *r, const limb_t *a, size_t n,
                   const limb_t *b, size_t m, limb_t *ws) {
    return generic_ws(NULL, r, 1, a, n, b, m, ws);
}

static int generic_alloc(limb_t *q, limb_t *r, int cdiv,
                         const limb_t *a, size_t n, const limb_t *b, size_t m) {
    size_t ws_size = div_generic_ws_size(n, m, q != NULL);
    limb_t *ws = lmpn_alloc(ws_size);
    int ret;
    if (LMP_UNLIKELY(!ws)) return 1;
    ret = generic_ws(q, r, cdiv, a, n, b, m, ws);
    free(ws);
    return ret;
}

int lmpn_div_qr(limb_t *q, limb_t *r, const limb_t *a, size_t n,
                const limb_t *b, size_t m) {
    return generic_alloc(q, r, 0, a, n, b, m);
}

int lmpn_div_q(limb_t *q, const limb_t *a, size_t n,
               const limb_t *b, size_t m) {
    return generic_alloc(q, NULL, 0, a, n, b, m);
}

int lmpn_div_r(limb_t *r, const limb_t *a, size_t n,
               const limb_t *b, size_t m) {
    return generic_alloc(NULL, r, 0, a, n, b, m);
}

int lmpn_cdiv_q(limb_t *q, const limb_t *a, size_t n,
                const limb_t *b, size_t m) {
    return generic_alloc(q, NULL, 1, a, n, b, m);
}

int lmpn_cdiv_r(limb_t *r, const limb_t *a, size_t n,
                const limb_t *b, size_t m) {
    return generic_alloc(NULL, r, 1, a, n, b, m);
}

int lmpn_cdiv_qr(limb_t *q, limb_t *r, const limb_t *a, size_t n,
                 const limb_t *b, size_t m) {
    return generic_alloc(q, r, 1, a, n, b, m);
}
