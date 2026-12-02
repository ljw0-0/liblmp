#include "lmp.h"
#include "impl.h"
#include <assert.h>
#include <string.h>
#include <limits.h>

#define SET_STR_THRESHOLD 128
#if SET_STR_THRESHOLD < 2*LIMB_WIDTH
# error "SET_STR_THRESHOLD < 2*LIMB_WIDTH"
#endif

static size_t lmpn_set_str_basic(limb_t *a, const unsigned char *str, size_t str_len, int base) {
    size_t n = 1;
    *a = *str;
    while (--str_len) {
        limb_t u = lmpn_mul_1(a, a, n, base);
        if (u) {a[n] = u; ++n;}
        if (lmpn_add_1(a, a, n, *++str)) {a[n] = 1; ++n;}
    }
    return n;
}

typedef struct {
    uintptr_t a;
    size_t n;
} dc_t;
static size_t _lmpn_set_str_dc(limb_t *a, const unsigned char *str, size_t len, int base, const dc_t *pow, limb_t *ws) {
    if (len < SET_STR_THRESHOLD) return lmpn_set_str_basic(a, str, len, base);
    size_t l = len >> 1;
    limb_t *tmp = ws;
    limb_t *child_ws = tmp + pow->n + 1;
    size_t sz = _lmpn_set_str_dc(tmp, str, l, base, pow + 1, child_ws);
    assert(sz && sz <= pow->n);
    lmpn_mul_ws(a, (const limb_t *)(const void *)pow->a, pow->n, tmp, sz, child_ws);
    size_t msz = pow->n + sz;
    sz = _lmpn_set_str_dc(tmp, str + l, l, base, pow + 1, child_ws);
    assert(sz);
    lmpn_add(a, a, msz, tmp, sz);
    while (msz && !a[--msz]);
    ++msz;
    if (len & 1) {
        limb_t ad = lmpn_mul_1(a, a, msz, base);
        ad += lmpn_add_1(a, a, msz, str[len - 1]);
        if (ad) { a[msz] = ad; ++msz; }
    }
    return msz;
}

static size_t lmpn_set_str_dc(limb_t *a, const unsigned char *str, size_t str_len, int base, limb_t *ws) {
    dc_t pow[SIZE_WIDTH];
    int k = 0;
    for (size_t i = str_len >> 1; i; i >>= 1) ++k;
    pow[--k] = (dc_t){base, 1};
    limb_t b = base;
    while (b <= LIMB_MAX / b) {
        if ((str_len >> k) & 1) {
            if (b * b > LIMB_MAX / base) break;
            b *= b * base;
        } else b *= b;
        pow[--k] = (dc_t){b, 1};
    }
    limb_t len3[3];
    limb_mul(len3 + 1, len3, b, b);
    if ((str_len >> k) & 1) {
        limb_t tmp;
        limb_mul(&tmp, len3, *len3, base);
        limb_mul(len3 + 2, len3 + 1, len3[1], base);
        len3[2] += ((len3[1] += tmp) < tmp);
        pow[--k] = (dc_t){(uintptr_t)(const void *)len3, 3 - !(len3[2])};
    } else pow[--k] = (dc_t){(uintptr_t)(const void *)len3, 2};

    size_t power_cap = 2 * str_len + 2 * SIZE_WIDTH + 8;
    limb_t *power_ws = ws;
    limb_t *square_ws = power_ws + power_cap;
    limb_t *rec_ws = square_ws + lmpn_mul_n_ws_size(str_len + 2);
    size_t power_used = 0;
    while (k) {
        size_t m = (pow[k].n << 1) | 1;
        limb_t *t = power_ws + power_used;
        power_used += m;
        assert(power_used <= power_cap);
        lmpn_mul_n_ws(t, (const limb_t *)(const void *)pow[k].a, (const limb_t *)(const void *)pow[k].a, pow[k].n, square_ws);
        if ((str_len >> k) & 1) t[pow[k].n << 1] = lmpn_mul_1(t, t, pow[k].n << 1, base);
        else --m;
        while (m && !t[--m]);
        pow[--k] = (dc_t){(uintptr_t)(const void *)t, m + 1};
        assert(m > 1);
    }
    return _lmpn_set_str_dc(a, str, str_len, base, pow, rec_ws);
}

static size_t lmpn_set_str_impl(limb_t *a, const unsigned char *str, size_t str_len, int base, limb_t *ws) {
    while (str_len && !*str) {
        --str_len;
        ++str;
    }
    if (str_len == 0) {
        a[0] = 0;
        return 1;
    }
    if (!(base & (base - 1))) {
        int k = log2n(base);
        size_t total_bits = str_len * (size_t)k;
        size_t n = (total_bits - 1) / LIMB_WIDTH + 1;
        memset(a, 0, n * sizeof(*a));
        size_t bit_pos = 0;
        for (size_t i = str_len; i-- > 0; ) {
            size_t limb_index = bit_pos / LIMB_WIDTH;
            unsigned int bit_offset = (unsigned int)(bit_pos % LIMB_WIDTH);
            limb_t digit = str[i];
            a[limb_index] |= digit << bit_offset;
            if (bit_offset + (unsigned int)k > LIMB_WIDTH) a[limb_index + 1] |= digit >> (LIMB_WIDTH - bit_offset);
            bit_pos += (size_t)k;
        }
        return lmpn_norm(a, n);
    }
    return str_len < SET_STR_THRESHOLD ? lmpn_set_str_basic(a, str, str_len, base) : lmpn_set_str_dc(a, str, str_len, base, ws);
}

size_t lmpn_set_str_ws_size(size_t str_len, int base) {
    assert(base > 1 && base <= UCHAR_MAX + 1);
    if (str_len < SET_STR_THRESHOLD || !(base & (base - 1))) return 0;
    size_t power_cap = 2 * str_len + 2 * SIZE_WIDTH + 8;
    size_t rec_ws = (SIZE_WIDTH + 1) * (str_len + 1) + lmpn_mul_ws_size(2 * str_len + 1, str_len + 1);
    return power_cap + lmpn_mul_n_ws_size(str_len + 2) + rec_ws;
}

size_t lmpn_set_str_ws(limb_t *a, const unsigned char *str, size_t str_len, int base, limb_t *ws) {
    return lmpn_set_str_impl(a, str, str_len, base, ws);
}

size_t lmpn_set_str(limb_t *a, const unsigned char *str, size_t str_len, int base) {
    size_t ws_size = lmpn_set_str_ws_size(str_len, base);
    limb_t *ws = ws_size ? lmpn_alloc(ws_size) : NULL;
    if (LMP_UNLIKELY(ws_size && !ws)) return 0;
    size_t n = lmpn_set_str_ws(a, str, str_len, base, ws);
    free(ws);
    return n;
}
