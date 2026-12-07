#include "lmp.h"
#include "impl.h"
#include <assert.h>
#include <string.h>

#define BDIV_MUL_THRESHOLD 16384
#define BDIV_BLOCK_THRESHOLD 512
#define BDIV_BLOCK_SIZE 1024

static void bdiv_q_basecase(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m) {
    limb_t inv = limb_inv(b[0]);
    while (n > m) {
        lmpn_sub_1(a+m, a+m, n-m, lmpn_submul_1(a, b, m, *q=inv*(*a)));
        ++a; ++q;
        --n;
    }
    do {
        lmpn_submul_1(a, b, n, *q=inv*(*a));
        ++a; ++q;
    } while (--n);
}

static size_t bdiv_q_inverse_ws_size(size_t n, size_t m) {
    size_t ws = 0, t = 1;
    while (t < n) {
        size_t r = t > n - t ? n : 2 * t;
        size_t bn = m < r ? m : r;
        size_t part = lmpn_mul_ws_size(bn, t);
        size_t correction = lmpn_mul_ws_size(t, r - t);
        if (part > ws) ws = part;
        if (correction > ws) ws = correction;
        t = r;
    }
    return ws;
}

static void bdiv_q_inverse(limb_t *inv, const limb_t *b, size_t n, size_t m,
                           limb_t *product, limb_t *correction, limb_t *mul_ws) {
    size_t t = 1;
    inv[0] = limb_inv(b[0]);
    while (t < n) {
        size_t r = t > n - t ? n : 2 * t;
        size_t bn = m < r ? m : r;
        size_t product_len = bn + t;

        lmpn_mul_ws(product, b, bn, inv, t, mul_ws);
        if (product_len < r)
            memset(product + product_len, 0, (r - product_len) * sizeof(limb_t));
        lmpn_sub_1(product, product, r, 1);
        lmpn_mul_ws(correction, inv, t, product + t, r - t, mul_ws);
        lmpn_neg(inv + t, correction, r - t);
        t = r;
    }
}

static int bdiv_q_use_mul(size_t n, size_t m) {
    return n >= BDIV_MUL_THRESHOLD && m >= n / 2 + n % 2;
}

static int bdiv_q_use_block(size_t n, size_t m) {
    return n >= 2048 && m >= BDIV_BLOCK_THRESHOLD && !bdiv_q_use_mul(n, m);
}

size_t _lmpn_bdiv_q_ws_size(size_t n, size_t m) {
    size_t ws, part;
    assert(n >= m && m > 0);

    if (bdiv_q_use_block(n, m)) {
        size_t block = m < BDIV_BLOCK_SIZE ? m : BDIV_BLOCK_SIZE;
        ws = bdiv_q_inverse_ws_size(block, m);
        part = lmpn_mul_ws_size(block, block);
        if (part > ws) ws = part;
        part = lmpn_mul_ws_size(block, m);
        if (part > ws) ws = part;
        size_t tail = n % block;
        if (tail) {
            part = lmpn_mul_ws_size(tail, m);
            if (part > ws) ws = part;
            part = lmpn_mul_ws_size(tail, tail);
            if (part > ws) ws = part;
        }
        return 3 * block + m + ws;
    }

    if (!bdiv_q_use_mul(n, m)) return 0;

    ws = bdiv_q_inverse_ws_size(n, m);
    part = lmpn_mul_ws_size(n, n);
    if (part > ws) ws = part;
    return 4 * n + ws;
}

void _lmpn_bdiv_q_ws(limb_t *q, limb_t *a, size_t n,
                     const limb_t *b, size_t m, limb_t *ws) {
    assert(n >= m && m > 0 && (b[0] & 1));
    if (bdiv_q_use_block(n, m)) {
        size_t block = m < BDIV_BLOCK_SIZE ? m : BDIV_BLOCK_SIZE;
        limb_t *inv = ws;
        limb_t *product = inv + block;
        limb_t *correction = product + block + m;
        limb_t *mul_ws = correction + block;

        bdiv_q_inverse(inv, b, block, m, product, correction, mul_ws);
        for (size_t offset = 0; offset < n;) {
            size_t k = n - offset < block ? n - offset : block;
            size_t product_len = k + m;
            size_t remain = n - offset;
            size_t sub_len = product_len < remain ? product_len : remain;

            lmpn_mul_ws(product, a + offset, k, inv, k, mul_ws);
            memcpy(q + offset, product, k * sizeof(limb_t));
            lmpn_mul_ws(product, q + offset, k, b, m, mul_ws);
            int borrow = lmpn_sub_n(a + offset, a + offset, product, sub_len);
            if (sub_len < remain)
                lmpn_sub_1(a + offset + sub_len, a + offset + sub_len,
                           remain - sub_len, borrow);
            offset += k;
        }
        return;
    }

    if (!bdiv_q_use_mul(n, m)) {
        bdiv_q_basecase(q, a, n, b, m);
        return;
    }

    limb_t *inv = ws;
    limb_t *product = inv + n;
    limb_t *correction = product + 2 * n;
    limb_t *mul_ws = correction + n;
    bdiv_q_inverse(inv, b, n, m, product, correction, mul_ws);

    lmpn_mul_ws(product, a, n, inv, n, mul_ws);
    memcpy(q, product, n * sizeof(limb_t));
    memset(a, 0, n * sizeof(limb_t));
}

int _lmpn_bdiv_q(limb_t *q, limb_t *a, size_t n, const limb_t *b, size_t m) {
    size_t ws_size;
    limb_t *ws;
    assert(n >= m && m > 0 && (b[0] & 1));
    ws_size = _lmpn_bdiv_q_ws_size(n, m);
    ws = ws_size ? lmpn_alloc(ws_size) : NULL;
    if (unlikely(ws_size && !ws)) return 1;
    _lmpn_bdiv_q_ws(q, a, n, b, m, ws);
    free(ws);
    return 0;
}
