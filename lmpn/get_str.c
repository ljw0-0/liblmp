#include "lmp.h"
#include "impl.h"
#include <assert.h>
#include <string.h>
#include <limits.h>

#define GET_STR_THRESHOLD 100
#if GET_STR_THRESHOLD < LIMB_WIDTH
# error "GET_STR_THRESHOLD < LIMB_WIDTH"
#endif

static size_t lmpn_get_str_basic_ws(unsigned char *str, const limb_t *a, size_t n, int base, limb_t *tmp) {
    size_t len = 0;
    memcpy(tmp, a, n * sizeof(limb_t));
    while (n) {
        str[len++] = lmpn_div_qr_1(tmp, tmp, n, base);
        if (tmp[n-1] == 0) --n;
    }
    for (unsigned char *r = str + len - 1; str < r; --r) {
        unsigned char tmpc = *r;
        *r = *str;
        *str = tmpc;
        ++str;
    }
    return len;
}

typedef struct {
    uintptr_t a;
    size_t n;
} dc_t;

static size_t _lmpn_get_str_dc(unsigned char *str, const limb_t *a, size_t n, int base, const dc_t *pow, size_t k, int pad, limb_t *ws) {
    if (n == 0) {
        if (pad) { memset(str, 0, k); return k; }
        return 0;
    }

    if (n <= GET_STR_THRESHOLD || k <= 1) {
        size_t len = lmpn_get_str_basic_ws(str, a, n, base, ws);
        if (len == 0) {
            if (pad) { memset(str, 0, k); return k; }
            return 0;
        }
        if (pad && len < k) {
            memmove(str + (k - len), str, len);
            memset(str, 0, k - len);
            return k;
        }
        return len;
    }

    size_t k_half = k >> 1;

    int cmp = (n < pow->n) ? -1 : (n > pow->n) ? 1 : lmpn_cmp(a, (limb_t *)pow->a, n);
    if (cmp < 0) {
        size_t len = _lmpn_get_str_dc(str, a, n, base, pow + 1, k_half, 0, ws);
        if (!len) return 0;
        if (pad && len < k) {
            memmove(str + (k - len), str, len);
            memset(str, 0, k - len);
            return k;
        }
        return len;
    }

    limb_t *q = ws;
    limb_t *r = q + n - pow->n + 1;
    limb_t *child_ws = r + pow->n;

    lmpn_div_qr_ws(q, r, a, n, (limb_t *)pow->a, pow->n, child_ws);

    size_t qn = n - pow->n + 1;
    while (qn > 0 && q[qn-1] == 0) --qn;
    size_t rn = pow->n;
    while (rn > 0 && r[rn-1] == 0) --rn;

    size_t qlen = _lmpn_get_str_dc(str, q, qn, base, pow + 1, k_half, pad, child_ws);
    if (LMP_UNLIKELY(!qlen)) return 0;

    size_t rlen = _lmpn_get_str_dc(str + qlen, r, rn, base, pow + 1, k_half, 1, child_ws);
    if (LMP_UNLIKELY(!rlen)) return 0;

    return qlen + rlen;
}

static size_t lmpn_get_str_dc(unsigned char *str, const limb_t *a, size_t n, int base, limb_t *ws) {
    int bits_per_digit = 0;
    for (size_t t = base; t > 1; t >>= 1) ++bits_per_digit;
    size_t L_est = ((size_t)n * LIMB_WIDTH + bits_per_digit - 1) / bits_per_digit + 1;

    // 向上取整到 2 的幂
    size_t L = 1;
    while (L < L_est) L <<= 1;
    if (L < 2) L = 2;

    dc_t pow[SIZE_WIDTH];
    int k = 0;
    for (size_t t = L >> 1; t; t >>= 1) ++k;

    pow[--k] = (dc_t){base, 1};
    limb_t b = base;
    while (b <= LIMB_MAX / b) {
        if ((L >> k) & 1) {
            if (b * b > LIMB_MAX / base) break;
            b *= b * base;
        } else b *= b;
        pow[--k] = (dc_t){b, 1};
    }

    limb_t len3[3];
    limb_mul(len3 + 1, len3, b, b);
    if ((L >> k) & 1) {
        limb_t tmp;
        limb_mul(&tmp, len3, *len3, base);
        limb_mul(len3 + 2, len3 + 1, len3[1], base);
        len3[2] += ((len3[1] += tmp) < tmp);
        pow[--k] = (dc_t){(uintptr_t)len3, 3 - !(len3[2])};
    } else pow[--k] = (dc_t){(uintptr_t)len3, 2};

    size_t power_cap = 8 * n + 4 * SIZE_WIDTH + 16;
    size_t max_power_n = 4 * n + SIZE_WIDTH + 8;
    limb_t *power_ws = ws;
    limb_t *square_ws = power_ws + power_cap;
    limb_t *rec_ws = square_ws + lmpn_mul_n_ws_size(max_power_n);
    size_t power_used = 0;

    while (k) {
        size_t m = pow[k].n << 1 | 1;
        limb_t *t = power_ws + power_used;
        power_used += m;
        assert(power_used <= power_cap);
        lmpn_mul_n_ws(t, (limb_t *)pow[k].a, (limb_t *)pow[k].a, pow[k].n, square_ws);
        if ((L >> k) & 1) t[pow[k].n << 1] = lmpn_mul_1(t, t, pow[k].n << 1, base);
        else --m;
        while (m && !t[--m]);
        pow[--k] = (dc_t){(uintptr_t)t, m + 1};
        assert(m > 1);
    }

    return _lmpn_get_str_dc(str, a, n, base, pow, L, 0, rec_ws);
}

static size_t lmpn_get_str_impl(unsigned char *str, const limb_t *a, size_t n, int base, limb_t *ws) {
    size_t len = 0;
    if (base - 1 == UCHAR_MAX) {
        const limb_t *p = a + n - 1;
        limb_t b = *p;
        int i = sizeof(limb_t) - 1;
        while (!(b >> (i * CHAR_BIT)) && i) --i;
        while (i >= 0) {
            str[len++] = (b >> (i * CHAR_BIT)) & UCHAR_MAX;
            --i;
        }
        for (--p; p >= a; --p) {
            b = *p;
            for (i = sizeof(limb_t) - 1; i >= 0; --i) str[len++] = (b >> (i * CHAR_BIT)) & UCHAR_MAX;
        }
    } else if (!(base & (base - 1))) {
        size_t bits = n * LIMB_WIDTH - limb_clz(a[n-1]);
        int k = log2n(base);
        const limb_t *p = a + n - 1;
        limb_t b = *p;
        if (LIMB_WIDTH % k == 0) {
            const int div = LIMB_WIDTH / k, lmm = (bits - (n-1) * LIMB_WIDTH - 1) / k + 1;
            len = lmm;
            for (int _c = 1; _c <= lmm; ++_c) {
                str[len - _c] = b & (base - 1);
                b >>= k;
            }
            for (--p; p >= a; --p) {
                b = *p;
                len += div;
                for (int _c = 1; _c <= div; ++_c) {
                    str[len - _c] = b & (base - 1);
                    b >>= k;
                }
            }
        } else {
            unsigned char lst;
            int diff;
            int i;
            const int b_high = bits % k, lmm = bits - (n-1) * LIMB_WIDTH - b_high;
            if (b_high) { str[0] = b >> lmm; len = 1; } else len = 0;
            i = lmm - k;
            for (; i >= k; i -= k) str[len++] = (b >> i) & (base - 1);
            if (i >= 0) lst = b << (diff = k - i);
            else lst = 0, diff = k;
            for (--p; p >= a; --p) {
                b = *p;
                str[len++] = lst | (b >> (LIMB_WIDTH - diff));
                i = LIMB_WIDTH - diff - k;
                for (; i >= k; i -= k) str[len++] = (b >> i) & (base - 1);
                if (i >= 0) lst = b << (diff = k - i);
                else lst = 0, diff = k;
            }
            assert(lst == 0);
        }
    } else if (n <= GET_STR_THRESHOLD) len = lmpn_get_str_basic_ws(str, a, n, base, ws);
    else len = lmpn_get_str_dc(str, a, n, base, ws);
    if (len == 0) return 0;
    str[len] = '\0';
    return len;
}

size_t lmpn_get_str_ws_size(size_t n, int base) {
    assert(n >= 1 && base > 1 && base <= UCHAR_MAX + 1);
    if (base == UCHAR_MAX + 1 || !(base & (base - 1))) return 0;
    if (n <= GET_STR_THRESHOLD) return n;
    size_t power_cap = 8 * n + 4 * SIZE_WIDTH + 16;
    size_t max_power_n = 4 * n + SIZE_WIDTH + 8;
    size_t div_ws = lmpn_div_qr_ws_size(2 * n + 1, n + 1);
    size_t rec_ws = (SIZE_WIDTH + 1) * (n + 1) + div_ws;
    return power_cap + lmpn_mul_n_ws_size(max_power_n) + rec_ws;
}

size_t lmpn_get_str_ws(unsigned char *str, const limb_t *a, size_t n, int base, limb_t *ws) {
    return lmpn_get_str_impl(str, a, n, base, ws);
}

size_t lmpn_get_str(unsigned char *str, const limb_t *a, size_t n, int base) {
    size_t ws_size = lmpn_get_str_ws_size(n, base);
    limb_t *ws = ws_size ? lmpn_alloc(ws_size) : NULL;
    if (LMP_UNLIKELY(ws_size && !ws)) return 0;
    size_t len = lmpn_get_str_ws(str, a, n, base, ws);
    free(ws);
    return len;
}