#include "lmp.h"
#include "impl.h"
#include <assert.h>
#include <string.h>

#define MUL_TOOM22_THRESHOLD 20
#define MUL_TOOM33_THRESHOLD 41
#define MUL_TOOM44_THRESHOLD 58
#define MUL_NTT_THRESHOLD 2000
#define MUL_BASECASE_MAX_UN 500

#define SQR_TOOM22_THRESHOLD 20
#define SQR_TOOM33_THRESHOLD 41
#define SQR_TOOM44_THRESHOLD 58
#define SQR_NTT_THRESHOLD 2000

/* --------- size --------- */

static size_t toom22_ws_size(size_t n) {
    size_t l;
    if (n < MUL_TOOM22_THRESHOLD) return 0;
    l = n - (n >> 1);
    return 4 * l + 4 + toom22_ws_size(l + 1);
}

static size_t toom33_ws_size(size_t n) {
    size_t l;
    if (n < MUL_TOOM33_THRESHOLD) return toom22_ws_size(n);
    l = (n + 2) / 3;
    return 10 * l + 9 + toom33_ws_size(l + 1);
}

static size_t max_size(size_t a, size_t b) {
    return a > b ? a : b;
}

static size_t toom44_ws_size(size_t n, size_t m) {
    size_t l, ha, hb, inner;
    if (n < m) { size_t t = n; n = m; m = t; }
    if (m < MUL_TOOM44_THRESHOLD) return toom33_ws_size(n);
    l = (n + 3) >> 2;
    ha = n - 3 * l;
    hb = m - 3 * l;
    inner = toom44_ws_size(l + 1, l + 1);
    inner = max_size(inner, toom44_ws_size(l, l));
    inner = max_size(inner, lmpn_mul_ws_size(ha, hb));
    return 10 * l + 6 + inner;
}

static size_t toom32_ws_size(size_t n, size_t m) {
    size_t l, ha, hb, inner;
    if (!(m > 5 && m + 2 < n && n < 3 * m - 8))
        return toom33_ws_size(n);
    l = 2 * n >= 3 * m ? (n + 2) / 3 : (m + 1) >> 1;
    ha = n - 2 * l;
    hb = m - l;
    inner = toom33_ws_size(l + 1);
    if (ha < hb) { size_t t = ha; ha = hb; hb = t; }
    return 8 * l + 6 + max_size(inner, toom32_ws_size(ha, hb));
}

static size_t toom42_ws_size(size_t n, size_t m) {
    size_t l, ha, hb, inner;
    l = n >= 2 * m ? (n + 3) >> 2 : (m + 1) >> 1;
    ha = n - 3 * l;
    hb = m - l;
    inner = lmpn_mul_ws_size(l, l);
    inner = max_size(inner, lmpn_mul_ws_size(l + 1, l));
    inner = max_size(inner, lmpn_mul_ws_size(l + 1, l + 1));
    inner = max_size(inner, lmpn_mul_ws_size(ha, hb));
    return 11 * l + 9 + inner;
}

static size_t ntt_ws_size(size_t n, size_t m) {
    size_t L = 1;
    while (L < n + m) L <<= 1;
    return 4 * L;
}

size_t lmpn_mul_n_ws_size(size_t n) {
    return n < MUL_NTT_THRESHOLD ? toom44_ws_size(n, n) : ntt_ws_size(n, n);
}

size_t lmpn_mul_ws_size(size_t n, size_t m) {
    if (n < m) { size_t t = n; n = m; m = t; }

    if (n < MUL_TOOM22_THRESHOLD) return 0;

    if (n == m) {
        return n < MUL_NTT_THRESHOLD ? toom44_ws_size(n, m) : ntt_ws_size(n, n);
    }

    /* 情况 1：m 很小，basecase 分块 */
    if (m < MUL_TOOM22_THRESHOLD) {
        if (n <= MUL_BASECASE_MAX_UN) return 0;
        return m;   /* inner_ws = 0, tp = m */
    }

    /* 情况 2：NTT 分块 */
    if (n >= 8 * m && m >= MUL_NTT_THRESHOLD) {
        size_t chunk = 3 * m;
        size_t tail = n - chunk;
        size_t inner_ws = ntt_ws_size(chunk, m);
        while (2 * tail >= 7 * m) tail -= chunk;
        return inner_ws + m + (tail ? lmpn_mul_ws_size(tail, m) : 0);
    }

    /* 情况 3：用 2:1 Toom32 分块处理极不平衡输入 */
    if (n >= 4 * m - 15) {
        size_t chunk = 2 * m;
        size_t tail = n - chunk;
        size_t inner_ws = toom32_ws_size(chunk, m);
        while (tail >= 3 * m - 8) tail -= chunk;
        return inner_ws + m + (tail ? lmpn_mul_ws_size(tail, m) : 0);
    }

    /* 情况 4：正常分派 */
    if (m < MUL_TOOM33_THRESHOLD) {
        if (4 * n < 5 * m) return toom22_ws_size(n);
        if (4 * n < 7 * m) return toom32_ws_size(n, m);
        return toom42_ws_size(n, m);
    }
    if (m < MUL_TOOM44_THRESHOLD) {
        if (6 * n < 7 * m) return toom33_ws_size(n);
        if (2 * n < 3 * m || 4 * n < 7 * m)
            return toom32_ws_size(n, m);
        return toom42_ws_size(n, m);
    }
    if (3 * n <= 4 * m - 12) return toom44_ws_size(n, m);
    if (2 * n < 3 * m || 4 * n < 7 * m)
        return toom32_ws_size(n, m);
    return toom42_ws_size(n, m);
}

/* -------- helper -------- */

/* 求值：xp = x0 + x1 + x2 + x3, xm = |x0 - x1 + x2 - x3|
 * 输入: x0 (n), x1 (n), x2 (n), x3 (s, s<=n)
 * 输出: xp (n+1), xm (n+1, 绝对值)
 * tp: 临时, n+1 limb
 * 返回: 1 表示 xm 实际为负（取绝对值之前）
 */
static int toom_eval_dgr3_pm1(limb_t *xp, limb_t *xm, const limb_t *x0, size_t n, size_t s, limb_t *tp) {
    const limb_t *x1 = x0 + n;
    const limb_t *x2 = x0 + 2 * n;
    const limb_t *x3 = x0 + 3 * n;
    int neg;

    xp[n] = lmpn_add_n(xp, x0, x2, n);
    tp[n] = lmpn_add(tp, x1, n, x3, s);
    neg = lmpn_sub_n(xm, xp, tp, n + 1);
    lmpn_add_n(xp, xp, tp, n + 1);
    if (neg) lmpn_neg(xm, xm, n + 1);
    return neg;
}

/* 求值：xp = x0 + 2x1 + 4x2 + 8x3, xm = |x0 - 2x1 + 4x2 - 8x3|
 * tp: 临时, 2n+2 limb (前 n+1 存 t1, 后 n+1 存 t2)
 */
static int toom_eval_dgr3_pm2(limb_t *xp, limb_t *xm, const limb_t *x0, size_t n, size_t s, limb_t *tp) {
    const limb_t *x1 = x0 + n;
    const limb_t *x2 = x0 + 2 * n;
    const limb_t *x3 = x0 + 3 * n;
    limb_t *t1 = tp;
    limb_t *t2 = tp + (n + 1);
    limb_t hi, sh;
    int neg;

    /* t1 = x0 + 4*x2 */
    t1[n] = lmpn_addlsh2_n(t1, x0, x2, n);

    /* t2 = x1 + 4*x3 (s < n 时补齐) */
    t2[n] = lmpn_addlsh2(t2, x1, n, x3, s);

    /* t2 = 2 * t2 */
    hi = t2[n];
    sh = lmpn_lshift(t2, t2, n, 1);
    t2[n] = 2 * hi + sh;

    neg = lmpn_sub_n(xm, t1, t2, n + 1);
    lmpn_add_n(xp, t1, t2, n + 1);
    if (neg) lmpn_neg(xm, xm, n + 1);
    return neg;
}

/* ------ Interpolate ------*/

/*
 * c 布局：c[0..2k) = v0, c[3k..3k+twor) = vinf
 * v1, vm1 在 ws 上，各 2k+1
 * 结果原地累加回 c
 */
static void interpolate_4pts(limb_t *c, limb_t *v1, limb_t *vm1, limb_t *c2, const limb_t *vinf, size_t k, size_t twor, int sa) {
    size_t t = 2 * k + 1;

    if (sa) {
        lmpn_sub_n(c2, v1, vm1, t);
        lmpn_add_n(v1, v1, vm1, t);
    } else {
        lmpn_add_n(c2, v1, vm1, t);
        lmpn_sub_n(v1, v1, vm1, t);
    }

    lmpn_rshift(c2, c2, t, 1);
    lmpn_sub(c2, c2, t, c, 2 * k);
    lmpn_rshift(v1, v1, t, 1);
    lmpn_sub(v1, v1, t, vinf, twor);

    memset(c + 2 * k, 0, k * sizeof(limb_t));
    lmpn_add(c + k, v1, t, c + k, k);
    lmpn_add(c + 2 * k, c2, t, c + 2 * k, k + 1);
    lmpn_add(c + 3 * k, vinf, twor, c + 3 * k, k + 1);
}

/*
 * interpolate_5pts -- Toom-3 系列（5 点插值）的原地插值
 *
 * 输入：
 *   c:    输出缓冲区，长度 n+m = 4k + twor
 *         布局：c[0..2k) = v0, c[2k..4k+1) = v1, c[4k..4k+twor) = vinf
 *   v2:   v2 的值，长度 2k+1
 *   vm1:  vm1 的值，长度 2k+1
 *   k:    分块长度
 *   twor: vinf 的长度（ha+hb）
 *   sa:   符号标志（0 表示 v1/vm1 同号，1 表示异号）
 *   vinf0: vinf[0] 的原值（v1 写入前保存的）
 *
 * 输出：
 *   c 原地更新为最终乘积的 5 个系数 c0..c4
 */
static void interpolate_5pts(limb_t *c, limb_t *v2, limb_t *vm1, size_t k, size_t twor, int sa, limb_t vinf0) {
    size_t twok = 2 * k, kk1 = twok + 1;
    limb_t *c1 = c + k, *v1 = c1 + k, *c3 = v1 + k, *vinf = c3 + k;
    limb_t cy, saved;

    /* (1) v2 = (v2 ± vm1) / 3 */
    if (sa) lmpn_add_n(v2, v2, vm1, kk1);
    else    lmpn_sub_n(v2, v2, vm1, kk1);
    lmpn_divexact_by3(v2, v2, kk1);

    /* (2) vm1 = (v1 ± vm1) / 2 */
    if (sa) {
        lmpn_add_n(vm1, v1, vm1, kk1);
        lmpn_rshift(vm1, vm1, kk1, 1);
    } else {
        lmpn_sub_n(vm1, v1, vm1, kk1);
        lmpn_rshift(vm1, vm1, kk1, 1);
    }

    /* (3) v1 = v1 - v0，借位从 vinf[0] 扣 */
    vinf[0] -= lmpn_sub_n(v1, v1, c, twok);

    /* (4) v2 = (v2 - v1) / 2 */
    lmpn_sub_n(v2, v2, v1, kk1);
    lmpn_rshift(v2, v2, kk1, 1);

    /* (5) v1 = v1 - vm1 */
    lmpn_sub_n(v1, v1, vm1, kk1);

    /* 把 vm1 加到 c1（c+k），进位传到 c3+1 */
    cy = lmpn_add_n(c1, c1, vm1, kk1);
    lmpn_add_1(c3 + 1, c3 + 1, twor + k - 1, cy);

    /* (6) v2 = v2 - 2*vinf */
    saved = vinf[0];
    vinf[0] = vinf0;
    cy = lmpn_lshift(vm1, vinf, twor, 1);
    cy += lmpn_sub_n(v2, v2, vm1, twor);
    if (cy) lmpn_sub_1(v2 + twor, v2 + twor, kk1 - twor, cy);

    /* (7) vinf += v2 的高半；v1 -= vinf；恢复 vinf0 */
    if (twor > k + 1) {
        cy = lmpn_add_n(vinf, vinf, v2 + k, k + 1);
        lmpn_add_1(c3 + kk1, c3 + kk1, twor - k - 1, cy);
    } else {
        lmpn_add_n(vinf, vinf, v2 + k, twor);
    }
    cy = lmpn_sub_n(v1, v1, vinf, twor);
    vinf0 = vinf[0];
    vinf[0] = saved;
    if (cy) lmpn_sub_1(v1 + twor, v1 + twor, kk1 - twor, cy);

    /* (8) c1 -= v2 的低半；v1 减借位 */
    cy = lmpn_sub_n(c1, c1, v2, k);
    if (cy) lmpn_sub_1(v1, v1, kk1, cy);

    /* 最后：c3 += v2 的低半；vinf[0] += 进位；vinf += vinf0 */
    cy = lmpn_add_n(c3, c3, v2, k);
    vinf[0] += cy;
    lmpn_add_1(vinf, vinf, twor, vinf0);
}

/*
 * interpolate_7pts -- Toom-4 系列 7 点原地插值
 *
 * rp:    输出，布局 [v0 (2n)][v1 (2n+1)][空隙][vinf (w6n)]
 *         长度 = 6n + w6n。rp[0..2n) = w0, rp[2n..4n+1) = w2, rp[6n..) = w6。
 * n:     分块长度
 * flags: bit0 = toom7_w1_neg (vm2 = f(-2) 为负)
 *        bit1 = toom7_w3_neg (vm1 = f(-1) 为负)
 * w1:    vm2 = |f(-2)|, 2n+1 limb
 * w3:    vm1 = |f(-1)|, 2n+1 limb
 * w4:    v2 = f(2), 2n+1 limb
 * w5:    vh = 64*f(1/2), 2n+1 limb
 * w6n:   vinf 长度 (s+t)
 * tp:    临时, 2n+1 limb
 */
static void interpolate_7pts(limb_t *rp, size_t n, int flags, limb_t *w1, limb_t *w3, limb_t *w4, limb_t *w5, size_t w6n, limb_t *tp) {
    size_t m = 2 * n + 1;
    limb_t *w0 = rp;
    limb_t *w2 = rp + 2 * n;
    limb_t *w6 = rp + 6 * n;
    limb_t cy;

    /* W5 += W4 */
    lmpn_add_n(w5, w5, w4, m);

    /* W1 = (W4 - W1)/2（若 w1_neg 则 (W1 + W4)/2） */
    if (flags & 1) {
        lmpn_add_n(w1, w1, w4, m);
        lmpn_rshift(w1, w1, m, 1);
    } else {
        lmpn_sub_n(w1, w4, w1, m);
        lmpn_rshift(w1, w1, m, 1);
    }

    /* W4 -= W0；W4 = (W4 - W1)/4 */
    lmpn_sub(w4, w4, m, w0, 2 * n);
    lmpn_sub_n(w4, w4, w1, m);
    lmpn_rshift(w4, w4, m, 2);

    /* W4 -= 16*W6 */
    tp[w6n] = lmpn_lshift(tp, w6, w6n, 4);
    lmpn_sub(w4, w4, m, tp, w6n + 1);

    /* W3 = (W2 - W3)/2（若 w3_neg 则 (W3 + W2)/2） */
    if (flags & 2) {
        lmpn_add_n(w3, w3, w2, m);
        lmpn_rshift(w3, w3, m, 1);
    } else {
        lmpn_sub_n(w3, w2, w3, m);
        lmpn_rshift(w3, w3, m, 1);
    }

    /* W2 -= W3 */
    lmpn_sub_n(w2, w2, w3, m);

    /* W5 -= 65*W2 */
    lmpn_submul_1(w5, w2, m, 65);

    /* W2 -= W6 + W0 */
    lmpn_sub(w2, w2, m, w6, w6n);
    lmpn_sub(w2, w2, m, w0, 2 * n);

    /* W5 += 45*W2；W5 /= 2 */
    lmpn_addmul_1(w5, w2, m, 45);
    lmpn_rshift(w5, w5, m, 1);

    /* W4 -= W2；W4 /= 3 */
    lmpn_sub_n(w4, w4, w2, m);
    lmpn_divexact_by3(w4, w4, m);

    /* W2 -= W4 */
    lmpn_sub_n(w2, w2, w4, m);

    /* W1 = W5 - W1 */
    lmpn_sub_n(w1, w5, w1, m);

    /* W5 -= 8*W3；W5 /= 9 */
    lmpn_lshift(tp, w3, m, 3);
    lmpn_sub_n(w5, w5, tp, m);
    lmpn_divexact_1(w5, w5, m, 9);

    /* W3 -= W5 */
    lmpn_sub_n(w3, w3, w5, m);

    /* W1 /= 15；W1 = (W1 + W5)/2 */
    lmpn_divexact_1(w1, w1, m, 15);
    lmpn_add_n(w1, w1, w5, m);
    lmpn_rshift(w1, w1, m, 1);

    /* W5 -= W1 */
    lmpn_sub_n(w5, w5, w1, m);

    /* 累加：rp 上已有 w0、w2、w6，加上 w1、w3、w4、w5 */
    cy = lmpn_add_n(rp + n, rp + n, w1, m);
    lmpn_add_1(w2 + n + 1, w2 + n + 1, n, cy);

    cy = lmpn_add_n(rp + 3 * n, rp + 3 * n, w3, n);
    lmpn_add_1(w3 + n, w3 + n, n + 1, w2[2 * n] + cy);

    cy = lmpn_add_n(rp + 4 * n, w3 + n, w4, n);
    lmpn_add_1(w4 + n, w4 + n, n + 1, w3[2 * n] + cy);

    cy = lmpn_add_n(rp + 5 * n, w4 + n, w5, n);
    lmpn_add_1(w5 + n, w5 + n, n + 1, w4[2 * n] + cy);

    if (w6n > n + 1) {
        cy = lmpn_add_n(rp + 6 * n, rp + 6 * n, w5 + n, n + 1);
        lmpn_add_1(rp + 7 * n + 1, rp + 7 * n + 1, w6n - n - 1, cy);
    } else {
        lmpn_add_n(rp + 6 * n, rp + 6 * n, w5 + n, w6n);
    }
}

/* --------- Mul ---------- */

static void basecase(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m) {
    memset(c, 0, sizeof(limb_t)*(n+m));
    for (size_t i=0;i<n;++i) {
        limb_t carry = 0;
        for (size_t j=0;j<m;++j) {
            limb_t hi, lo;
            limb_mul(&hi, &lo, a[i], b[j]);
            c[i+j] += carry + lo;
            carry = hi + (carry+lo < lo) + (c[i+j] < carry+lo);
            assert(carry != 0 || hi < LIMB_MAX-1);
        }
        c[i+m] = carry;
    }
}

static void toom22(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    size_t l, ha, hb;
    limb_t *pmul;
    #define a1 a+l
    #define b1 b+l
    #define a0pa1 ws

    if (m < MUL_TOOM22_THRESHOLD) {
        basecase(c, a, n, b, m);
        return;
    }

    l  = n - (n >> 1);      /* l = ceil(n/2) */
    ha = n - l;             /* 高位部分长度 */
    hb = m - l;

    pmul  = ws + 2 * (l + 1);

    /* a0pa1 = a0 + a1, b0pb1 = b0 + b1 */
    a0pa1[l] = lmpn_add(a0pa1, a, l, a1, ha);
    //b0pb1[l] = lmpn_add(b0pb1, b, l, b1, hb);
    ws[(l<<1)+1] = lmpn_add(ws+l+1 /*b0pb1*/, b, l, b1, hb);

    /* pmul = (a0+a1)(b0+b1) */
    toom22(pmul, a0pa1, l + 1, ws+l+1 /*b0pb1*/, l + 1, ws + 4 * l + 4);

    /* c[0..2l) = a0*b0 */
    toom22(c, a, l, b, l, ws + 4 * l + 4);

    /* c[2l..2l+ha+hb) = a1*b1 */
    toom22(c + 2 * l, a1, ha, b1, hb, ws + 4 * l + 4);

    /* pmul -= c[0..2l) + c[2l..2l+ha+hb) */
    lmpn_sub(pmul, pmul, 2 * l + 2, c, 2 * l);
    lmpn_sub(pmul, pmul, 2 * l + 2, c + 2 * l, ha + hb);

    /* c[l..n+m-l) += pmul */
    {
        size_t cn = n + m - l, pn = 2 * l + 2, i;
        if (cn < pn) {
            for (i = cn; i < pn; ++i) assert(pmul[i] == 0);
            pn = cn;
        }
        lmpn_add(c + l, c + l, cn, pmul, pn);
    }
    #undef a1
    #undef b1
    #undef a0pa1
}

static void toom33(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    size_t l, ha, hb, twor;
    limb_t *v0, *v1, *vinf, *vm1, *v2, *scratch_out;
    limb_t vinf0, vinf1;
    int sgn;

    if (m < MUL_TOOM33_THRESHOLD) {
        toom22(c, a, n, b, m, ws);
        return;
    }

    l    = (n + 2) / 3;
    ha   = n - 2 * l;
    hb   = m - 2 * l;
    twor = ha + hb;

    /* c 上的 v0/v1/vinf */
    v0   = c;
    v1   = c + 2 * l;
    vinf = c + 4 * l;

    /* ws 上的 vm1/v2/scratch_out */
    vm1 = ws + 6 * (l + 1);
    v2  = vm1 + (2 * l + 1);
    scratch_out = v2 + (2 * l + 2);

    /* 输入变换：p1/pm1/p2, q1/qm1/q2 */
    ws[(l+1) + l] = lmpn_add(ws+(l+1) /*pm1*/, a, l, a + 2 * l, ha);
    lmpn_add(ws /*p1*/, ws+(l+1) /*pm1*/, l + 1, a + l, l);
    sgn = lmpn_sub(ws+(l+1) /*pm1*/, ws+(l+1) /*pm1*/, l + 1, a + l, l);
    if (sgn) lmpn_neg(ws+(l+1) /*pm1*/, ws+(l+1) /*pm1*/, l + 1);

    ws[2*(l+1) + l] = lmpn_addlsh1_n(ws+2*(l+1) /*p2*/, a, a + l, l);
    lmpn_addlsh2(ws+2*(l+1) /*p2*/, ws+2*(l+1) /*p2*/, l + 1, a + 2 * l, ha);

    ws[4*(l+1) + l] = lmpn_add(ws+4*(l+1) /*qm1*/, b, l, b + 2 * l, hb);
    lmpn_add(ws+3*(l+1) /*q1*/, ws+4*(l+1) /*qm1*/, l + 1, b + l, l);
    if (lmpn_sub(ws+4*(l+1) /*qm1*/, ws+4*(l+1) /*qm1*/, l + 1, b + l, l)) {
        lmpn_neg(ws+4*(l+1) /*qm1*/, ws+4*(l+1) /*qm1*/, l + 1);
        sgn ^= 1;
    }

    ws[5*(l+1) + l] = lmpn_addlsh1_n(ws+5*(l+1) /*q2*/, b, b + l, l);
    lmpn_addlsh2(ws+5*(l+1) /*q2*/, ws+5*(l+1) /*q2*/, l + 1, b + 2 * l, hb);

    /* 递归：v0、vm1、v2、vinf */
    toom33(v0, a, l, b, l, scratch_out);
    toom33(vm1, ws+(l+1) /*pm1*/, l + 1, ws+4*(l+1) /*qm1*/, l + 1, scratch_out);
    toom33(v2, ws+2*(l+1) /*p2*/, l + 1, ws+5*(l+1) /*q2*/, l + 1, scratch_out);
    toom33(vinf, a + 2 * l, ha, b + 2 * l, hb, scratch_out);

    /* v1 最后算，会覆盖 vinf[0] 和 vinf[1]，保存恢复 */
    vinf0 = vinf[0];
    vinf1 = vinf[1];
    toom33(v1, ws /*p1*/, l + 1, ws+3*(l+1) /*q1*/, l + 1, scratch_out);
    vinf[1] = vinf1;

    /* 原地插值（5 点） */
    interpolate_5pts(c, v2, vm1, l, twor, sgn, vinf0);
}

static void toom44(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    size_t l, ha, hb, twor;
    limb_t *v0, *v1, *vinf;
    limb_t *v2, *vm2, *vh, *vm1, *tp, *scratch_out;
    limb_t *apx, *amx, *bpx, *bmx;
    int neg_a1, neg_b1, neg_a3, neg_b3;
    int flags;
    limb_t cy;

    if (m < MUL_TOOM44_THRESHOLD) {
        toom33(c, a, n, b, m, ws);
        return;
    }

    l    = (n + 3) >> 2;
    ha   = n - 3 * l;
    hb   = m - 3 * l;
    twor = ha + hb;

    /* c 上的 v0/v1/vinf */
    v0   = c;
    v1   = c + 2 * l;
    vinf = c + 6 * l;

    /* ws 上的临时 */
    v2   = ws;
    vm2  = v2 + (2 * l + 1);
    vh   = vm2 + (2 * l + 1);
    vm1  = vh + (2 * l + 1);
    tp   = vm1 + (2 * l + 1);          /* 2l+2 */
    scratch_out = tp + (2 * l + 2);

    /* c 上的 apx/amx/bmx/bpx 临时（用 c 的空闲段） */
    apx = c;
    amx = c + l + 1;
    bmx = c + 2 * l + 2;
    bpx = c + 4 * l + 2;

    /* --- v2, vm2 --- */
    neg_a1 = toom_eval_dgr3_pm2(apx, amx, a, l, ha, tp);
    neg_b1 = toom_eval_dgr3_pm2(bpx, bmx, b, l, hb, tp);

    toom44(v2,  apx, l + 1, bpx, l + 1, scratch_out);
    toom44(vm2, amx, l + 1, bmx, l + 1, scratch_out);

    /* --- vh：apx = 8a0 + 4a1 + 2a2 + a3 --- */
    cy = lmpn_addlsh1_n(apx, a + l, a, l);
    cy = 2 * cy + lmpn_addlsh1_n(apx, a + 2 * l, apx, l);
    if (ha < l) {
        limb_t cy2 = lmpn_addlsh1_n(apx, a + 3 * l, apx, ha);
        apx[l] = 2 * cy + lmpn_lshift(apx + ha, apx + ha, l - ha, 1);
        lmpn_add_1(apx + ha, apx + ha, l + 1 - ha, cy2);
    } else {
        apx[l] = 2 * cy + lmpn_addlsh1_n(apx, a + 3 * l, apx, l);
    }

    cy = lmpn_addlsh1_n(bpx, b + l, b, l);
    cy = 2 * cy + lmpn_addlsh1_n(bpx, b + 2 * l, bpx, l);
    if (hb < l) {
        limb_t cy2 = lmpn_addlsh1_n(bpx, b + 3 * l, bpx, hb);
        bpx[l] = 2 * cy + lmpn_lshift(bpx + hb, bpx + hb, l - hb, 1);
        lmpn_add_1(bpx + hb, bpx + hb, l + 1 - hb, cy2);
    } else {
        bpx[l] = 2 * cy + lmpn_addlsh1_n(bpx, b + 3 * l, bpx, l);
    }

    toom44(vh, apx, l + 1, bpx, l + 1, scratch_out);

    /* --- vm1, v1 --- */
    neg_a3 = toom_eval_dgr3_pm1(apx, amx, a, l, ha, tp);
    neg_b3 = toom_eval_dgr3_pm1(bpx, bmx, b, l, hb, tp);

    vm1[2 * l] = 0;
    toom44(vm1, amx, l + 1, bmx, l + 1, scratch_out);
    toom44(v1, apx, l + 1, bpx, l + 1, scratch_out);

    /* --- v0, vinf --- */
    toom44(v0, a, l, b, l, scratch_out);
    lmpn_mul_ws(vinf, a + 3 * l, ha, b + 3 * l, hb, scratch_out);

    /* --- 插值 --- */
    flags = 0;
    if (neg_a1 ^ neg_b1) flags |= 1;   /* toom7_w1_neg: vm2 为负 */
    if (neg_a3 ^ neg_b3) flags |= 2;   /* toom7_w3_neg: vm1 为负 */

    interpolate_7pts(c, l, flags, vm2, vm1, v2, vh, twor, tp);
}

/* ---------------- toom32 ---------------- */
static void toom32(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    size_t l, ha, hb, twor;
    limb_t *p1, *pm1, *q1, *qm1, *v1, *vm1, *vinf, *scratch_out;
    int sgn;

    if (!(m > 5 && m + 2 < n && n < 3 * m - 8)) {
        /* 不满足条件，降级 */
        toom33(c, a, n, b, m, ws);
        return;
    }

    l    = 2 * n >= 3 * m ? (n + 2) / 3 : (m + 1) >> 1;
    ha   = n - 2 * l;
    hb   = m - l;
    twor = ha + hb;

    /* ws 布局：p1(l+1) pm1(l+1) q1(l+1) qm1(l) v1(2l+2) vm1(2l+1) scratch_out */
    p1  = ws;
    pm1 = p1 + (l + 1);
    q1  = pm1 + (l + 1);
    qm1 = q1 + (l + 1);
    v1  = qm1 + l;
    vm1 = v1 + (2 * l + 2);
    scratch_out = vm1 + (2 * l + 1);

    /* 输入变换 */
    pm1[l] = lmpn_add(pm1, a, l, a + 2 * l, ha);
    lmpn_add(p1, pm1, l + 1, a + l, l);
    sgn = lmpn_sub(pm1, pm1, l + 1, a + l, l);
    if (sgn) lmpn_neg(pm1, pm1, l + 1);

    q1[l] = lmpn_add(q1, b, l, b + l, hb);
    if (lmpn_sub(qm1, b, l, b + l, hb)) {
        lmpn_neg(qm1, qm1, l);
        sgn ^= 1;
    }

    /* 递归 */
    toom32(c,           a,       l, b,       l,     scratch_out);   /* v0 -> c[0..2l) */
    if (ha >= hb)
        toom32(vinf = c + 3 * l, a + 2 * l, ha, b + l, hb, scratch_out);
    else
        toom32(vinf = c + 3 * l, b + l, hb, a + 2 * l, ha, scratch_out);
    toom32(v1,  p1,  l + 1, q1,  l + 1, scratch_out);
    toom32(vm1, pm1, l + 1, qm1, l,     scratch_out);

    /* 原地插值（4 点） */
    memcpy(p1 + 2 * l + 1, vinf, twor * sizeof(limb_t));
    interpolate_4pts(c, v1, vm1, p1, p1 + 2 * l + 1, l, twor, sgn);
}

/* ---------------- toom42 ---------------- */
static void toom42(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    size_t l, ha, hb, twor;
    limb_t *tmp, *p1, *pm1, *p2, *q1, *qm1, *q2;
    limb_t *vm1, *v2, *scratch_out;
    limb_t *v0, *v1, *vinf;
    int sgn;

    l    = n >= 2 * m ? (n + 3) >> 2 : (m + 1) >> 1;
    ha   = n - 3 * l;
    hb   = m - l;
    twor = ha + hb;

    /* ws 布局：
     * tmp(l+1) p1(l+1) pm1(l+1) p2(l+1) q1(l+1) qm1(l) q2(l+1)
     * vm1(2l+1) v2(2l+2) scratch_out
     */
    tmp = ws;
    p1  = tmp + (l + 1);
    pm1 = p1 + (l + 1);
    p2  = pm1 + (l + 1);
    q1  = p2 + (l + 1);
    qm1 = q1 + (l + 1);
    q2  = qm1 + l;
    vm1 = q2 + (l + 1);
    v2  = vm1 + (2 * l + 1);
    scratch_out = v2 + (2 * l + 2);

    /* c 布局：[v0 (2l)][v1 (2l+1)][vinf (twor)] */
    v0   = c;
    v1   = c + 2 * l;
    vinf = c + 4 * l;

    /* 输入变换 */
    tmp[l] = lmpn_add(tmp, a + l, l, a + 3 * l, ha);
    pm1[l] = lmpn_add_n(pm1, a, a + 2 * l, l);
    lmpn_add(p1, pm1, l + 1, tmp, l + 1);
    sgn = lmpn_sub(pm1, pm1, l + 1, tmp, l + 1);
    if (sgn) lmpn_neg(pm1, pm1, l + 1);

    p2[l] = lmpn_addlsh1_n(p2, a, a + l, l);
    p2[l] += lmpn_addlsh2_n(p2, p2, a + 2 * l, l);
    lmpn_addlsh(p2, p2, l + 1, a + 3 * l, ha, 3);

    q1[l] = lmpn_add(q1, b, l, b + l, hb);
    if (lmpn_sub(qm1, b, l, b + l, hb)) {
        lmpn_neg(qm1, qm1, l);
        sgn ^= 1;
    }

    q2[l] = lmpn_addlsh1(q2, b, l, b + l, hb);

    /* 递归：v0, vm1, v2, vinf, v1 最后（会覆盖 vinf[0..1]） */
    lmpn_mul_ws(v0, a, l, b, l, scratch_out);
    lmpn_mul_ws(vm1, pm1, l + 1, qm1, l, scratch_out);
    lmpn_mul_ws(v2, p2, l + 1, q2, l + 1, scratch_out);
    lmpn_mul_ws(vinf, a + 3 * l, ha, b + l, hb, scratch_out);

    {
        limb_t vinf0 = vinf[0], vinf1 = vinf[1];
        lmpn_mul_ws(v1, p1, l + 1, q1, l + 1, scratch_out);
        vinf[1] = vinf1;
        interpolate_5pts(c, v2, vm1, l, twor, sgn, vinf0);
    }
}

static void ntt(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    size_t l, L;
    int k, i;
    size_t j;
    const lmpn_ntt_prime_t *ps;
    limb_t *A[3];
    limb_t *B;
    limb_t p1, p2, p3;
    limb_t i12, i13, i23, i12s, i13s, i23s;
    limb_t p12[2];
    limb_t tmp[3];

    l = n + m;
    L = 1;
    k = 0;
    while (L < l) {
        L <<= 1;
        ++k;
    }

    assert(k >= LMPN_NTT_START);
    ps = lmpn_ntt_primes[k - LMPN_NTT_START];

    /* ws 布局：[A0 (L)] [A1 (L)] [A2 (L)] [B (L)] */
    A[0] = ws;
    A[1] = ws + L;
    A[2] = ws + 2 * L;
    B    = ws + 3 * L;

    /* 逐个素数：正向 NTT -> 点乘 -> 逆 NTT，B 复用 */
    for (i = 0; i < 3; ++i) {
        limb_t p = ps[i].p;   /* C89: 块开头声明，合法 */

        for (j = 0; j < n; ++j) A[i][j] = a[j] % p;
        memset(A[i] + n, 0, (L - n) * sizeof(limb_t));

        for (j = 0; j < m; ++j) B[j] = b[j] % p;
        memset(B + m, 0, (L - m) * sizeof(limb_t));

        lmpn_ntt_dif(A[i], L, p, ps[i].wk);
        lmpn_ntt_dif(B,    L, p, ps[i].wk);

        for (j = 0; j < L; ++j)
            A[i][j] = limb_mulm(A[i][j], B[j], p);

        lmpn_ntt_dit(A[i], L, p, ps[i].wki);
    }

    /* Garner 合并：c = x1 + x2*p1 + x3*p1*p2 */
    p1 = ps[0].p;
    p2 = ps[1].p;
    p3 = ps[2].p;
    i12  = limb_invm_p(p1, p2);
    i13  = limb_invm_p(p1, p3);
    i23  = limb_invm_p(p2, p3);
    i12s = limb_div(i12, 0, p2);
    i13s = limb_div(i13, 0, p3);
    i23s = limb_div(i23, 0, p3);
    limb_mul(p12 + 1, p12, p1, p2);

    tmp[0] = 0;
    tmp[1] = 0;
    tmp[2] = 0;

    /* C89: 宏展开后的声明在 do { } while(0) 块开头，合法 */
    #define eval_c(cc, a1, a2, a3) do { \
        limb_t a2ma1 = ((a2) < (a1)) ? ((a2) - (a1) + p2) : ((a2) - (a1)); \
        limb_t a3ma1 = ((a3) < (a1)) ? ((a3) - (a1) + p3) : ((a3) - (a1)); \
        limb_t x2 = a2ma1 * i12 - limb_mul_hi(a2ma1, i12s) * p2; \
        limb_t help, x3; \
        if (x2 >= p2) x2 -= p2; \
        help = a3ma1 * i13 - limb_mul_hi(a3ma1, i13s) * p3; \
        if (help >= x2) help -= x2; \
        else help += p3 - x2; \
        x3 = help * i23 - limb_mul_hi(help, i23s) * p3; \
        if (x3 >= p3) x3 -= p3; \
        limb_mul((cc) + 1, (cc), x2, p1); \
        (cc)[2] = lmpn_addmul_1((cc), p12, 2, x3); \
        lmpn_add_1((cc), (cc), 3, a1); \
    } while(0)

    /* j = 0 */
    eval_c(c, A[0][0], A[1][0], A[2][0]);

    /* 1 <= j, j+2 < l */
    for (j = 1; j + 2 < l; ++j) {
        eval_c(tmp, A[0][j], A[1][j], A[2][j]);
        c[j+2] = tmp[2] + lmpn_add_n(c + j, c + j, tmp, 2);
    }

    /* j = l-2 */
    eval_c(tmp, A[0][l-2], A[1][l-2], A[2][l-2]);
    assert(tmp[2] == 0);
    lmpn_add_n(c + l - 2, c + l - 2, tmp, 2);

    /* j = l-1 */
    eval_c(tmp, A[0][l-1], A[1][l-1], A[2][l-1]);
    assert(tmp[1] == 0 && tmp[2] == 0);
    c[l-1] += tmp[0];

    #undef eval_c
}

/* -------- Square -------- */

static void sqr_basecase(limb_t *c, const limb_t *a, size_t n) {
    basecase(c, a, n, a, n);
}

static size_t sqr_toom22_ws_size(size_t n) {
    size_t l, inner;
    if (n < SQR_TOOM22_THRESHOLD) return 0;
    l = n - (n >> 1);
    inner = sqr_toom22_ws_size(l + 1);
    inner = max_size(inner, sqr_toom22_ws_size(l));
    inner = max_size(inner, sqr_toom22_ws_size(n - l));
    return 4 * l + 4 + inner;
}

static size_t sqr_toom33_ws_size(size_t n) {
    size_t l, ha, inner;
    if (n < SQR_TOOM33_THRESHOLD) return sqr_toom22_ws_size(n);
    l = (n + 2) / 3;
    ha = n - 2 * l;
    inner = sqr_toom33_ws_size(l + 1);
    inner = max_size(inner, sqr_toom33_ws_size(l));
    inner = max_size(inner, sqr_toom33_ws_size(ha));
    return 7 * l + 6 + inner;
}

static size_t sqr_toom44_ws_size(size_t n) {
    size_t l, ha, inner;
    if (n < SQR_TOOM44_THRESHOLD) return sqr_toom33_ws_size(n);
    l = (n + 3) >> 2;
    ha = n - 3 * l;
    inner = sqr_toom44_ws_size(l + 1);
    inner = max_size(inner, sqr_toom44_ws_size(l));
    inner = max_size(inner, sqr_toom44_ws_size(ha));
    return 10 * l + 6 + inner;
}

static size_t sqr_ntt_ws_size(size_t n) {
    size_t L = 1;
    while (L < 2 * n) L <<= 1;
    return 3 * L;
}

size_t lmpn_sqr_ws_size(size_t n) {
    if (n < SQR_TOOM22_THRESHOLD) return 0;
    if (n < SQR_TOOM33_THRESHOLD) return sqr_toom22_ws_size(n);
    if (n < SQR_TOOM44_THRESHOLD) return sqr_toom33_ws_size(n);
    if (n < SQR_NTT_THRESHOLD) return sqr_toom44_ws_size(n);
    return sqr_ntt_ws_size(n);
}

static void sqr_toom22(limb_t *c, const limb_t *a, size_t n, limb_t *ws) {
    size_t l, ha, cn, pn;
    limb_t *a0pa1, *pmul, *scratch;

    if (n < SQR_TOOM22_THRESHOLD) {
        sqr_basecase(c, a, n);
        return;
    }

    l = n - (n >> 1);
    ha = n - l;
    a0pa1 = ws;
    pmul = ws + 2 * (l + 1);
    scratch = ws + 4 * l + 4;

    a0pa1[l] = lmpn_add(a0pa1, a, l, a + l, ha);
    sqr_toom22(pmul, a0pa1, l + 1, scratch);
    sqr_toom22(c, a, l, scratch);
    sqr_toom22(c + 2 * l, a + l, ha, scratch);

    lmpn_sub(pmul, pmul, 2 * l + 2, c, 2 * l);
    lmpn_sub(pmul, pmul, 2 * l + 2, c + 2 * l, 2 * ha);

    cn = n + n - l;
    pn = 2 * l + 2;
    if (cn < pn) {
        for (size_t i = cn; i < pn; ++i) assert(pmul[i] == 0);
        pn = cn;
    }
    lmpn_add(c + l, c + l, cn, pmul, pn);
}

static void sqr_toom33(limb_t *c, const limb_t *a, size_t n, limb_t *ws) {
    size_t l, ha, twor;
    limb_t *p1, *pm1, *p2, *vm1, *v2, *scratch;
    limb_t vinf0, vinf1;

    if (n < SQR_TOOM33_THRESHOLD) {
        sqr_toom22(c, a, n, ws);
        return;
    }

    l = (n + 2) / 3;
    ha = n - 2 * l;
    twor = 2 * ha;

    limb_t *vinf = c + 4 * l;

    p1 = ws;
    pm1 = p1 + (l + 1);
    p2 = pm1 + (l + 1);
    vm1 = p2 + (l + 1);
    v2 = vm1 + (2 * l + 1);
    scratch = v2 + (2 * l + 2);

    pm1[l] = lmpn_add(pm1, a, l, a + 2 * l, ha);
    lmpn_add(p1, pm1, l + 1, a + l, l);
    if (lmpn_sub(pm1, pm1, l + 1, a + l, l))
        lmpn_neg(pm1, pm1, l + 1);

    p2[l] = lmpn_addlsh1_n(p2, a, a + l, l);
    lmpn_addlsh2(p2, p2, l + 1, a + 2 * l, ha);

    sqr_toom33(c, a, l, scratch);
    sqr_toom33(vm1, pm1, l + 1, scratch);
    sqr_toom33(v2, p2, l + 1, scratch);
    sqr_toom33(vinf, a + 2 * l, ha, scratch);

    vinf0 = vinf[0];
    vinf1 = vinf[1];
    sqr_toom33(c + 2 * l, p1, l + 1, scratch);
    vinf[1] = vinf1;
    interpolate_5pts(c, v2, vm1, l, twor, 0, vinf0);
}

static void sqr_toom44(limb_t *c, const limb_t *a, size_t n, limb_t *ws) {
    size_t l, ha, twor;
    limb_t *v0, *v1, *vinf;
    limb_t *v2, *vm2, *vh, *vm1, *tp, *scratch;
    limb_t *apx, *amx;

    if (n < SQR_TOOM44_THRESHOLD) {
        sqr_toom33(c, a, n, ws);
        return;
    }

    l = (n + 3) >> 2;
    ha = n - 3 * l;
    twor = 2 * ha;

    v0 = c;
    v1 = c + 2 * l;
    vinf = c + 6 * l;

    v2 = ws;
    vm2 = v2 + (2 * l + 1);
    vh = vm2 + (2 * l + 1);
    vm1 = vh + (2 * l + 1);
    tp = vm1 + (2 * l + 1);
    scratch = tp + (2 * l + 2);

    apx = c;
    amx = c + l + 1;

    toom_eval_dgr3_pm2(apx, amx, a, l, ha, tp);
    sqr_toom44(v2, apx, l + 1, scratch);
    sqr_toom44(vm2, amx, l + 1, scratch);

    {
        limb_t cy = lmpn_addlsh1_n(apx, a + l, a, l);
        cy = 2 * cy + lmpn_addlsh1_n(apx, a + 2 * l, apx, l);
        if (ha < l) {
            limb_t cy2 = lmpn_addlsh1_n(apx, a + 3 * l, apx, ha);
            apx[l] = 2 * cy + lmpn_lshift(apx + ha, apx + ha, l - ha, 1);
            lmpn_add_1(apx + ha, apx + ha, l + 1 - ha, cy2);
        } else {
            apx[l] = 2 * cy + lmpn_addlsh1_n(apx, a + 3 * l, apx, l);
        }
    }
    sqr_toom44(vh, apx, l + 1, scratch);

    toom_eval_dgr3_pm1(apx, amx, a, l, ha, tp);
    vm1[2 * l] = 0;
    sqr_toom44(vm1, amx, l + 1, scratch);
    sqr_toom44(v1, apx, l + 1, scratch);

    sqr_toom44(v0, a, l, scratch);
    sqr_toom44(vinf, a + 3 * l, ha, scratch);
    interpolate_7pts(c, l, 0, vm2, vm1, v2, vh, twor, tp);
}

static void sqr_ntt(limb_t *c, const limb_t *a, size_t n, limb_t *ws) {
    size_t l = 2 * n, L = 1, j;
    int k = 0;
    const lmpn_ntt_prime_t *ps;
    limb_t *A[3];
    limb_t p1, p2, p3, i12, i13, i23, i12s, i13s, i23s;
    limb_t p12[2], tmp[3];

    while (L < l) {
        L <<= 1;
        ++k;
    }
    assert(k >= LMPN_NTT_START);
    ps = lmpn_ntt_primes[k - LMPN_NTT_START];
    A[0] = ws;
    A[1] = ws + L;
    A[2] = ws + 2 * L;

    for (int i = 0; i < 3; ++i) {
        limb_t p = ps[i].p;
        for (j = 0; j < n; ++j) A[i][j] = a[j] % p;
        memset(A[i] + n, 0, (L - n) * sizeof(limb_t));
        lmpn_ntt_dif(A[i], L, p, ps[i].wk);
        for (j = 0; j < L; ++j) A[i][j] = limb_mulm(A[i][j], A[i][j], p);
        lmpn_ntt_dit(A[i], L, p, ps[i].wki);
    }

    p1 = ps[0].p;
    p2 = ps[1].p;
    p3 = ps[2].p;
    i12 = limb_invm_p(p1, p2);
    i13 = limb_invm_p(p1, p3);
    i23 = limb_invm_p(p2, p3);
    i12s = limb_div(i12, 0, p2);
    i13s = limb_div(i13, 0, p3);
    i23s = limb_div(i23, 0, p3);
    limb_mul(p12 + 1, p12, p1, p2);
    tmp[0] = tmp[1] = tmp[2] = 0;

    #define eval_sqr_c(cc, a1, a2, a3) do { \
        limb_t a2ma1 = ((a2) < (a1)) ? ((a2) - (a1) + p2) : ((a2) - (a1)); \
        limb_t a3ma1 = ((a3) < (a1)) ? ((a3) - (a1) + p3) : ((a3) - (a1)); \
        limb_t x2 = a2ma1 * i12 - limb_mul_hi(a2ma1, i12s) * p2; \
        limb_t help, x3; \
        if (x2 >= p2) x2 -= p2; \
        help = a3ma1 * i13 - limb_mul_hi(a3ma1, i13s) * p3; \
        if (help >= x2) help -= x2; \
        else help += p3 - x2; \
        x3 = help * i23 - limb_mul_hi(help, i23s) * p3; \
        if (x3 >= p3) x3 -= p3; \
        limb_mul((cc) + 1, (cc), x2, p1); \
        (cc)[2] = lmpn_addmul_1((cc), p12, 2, x3); \
        lmpn_add_1((cc), (cc), 3, a1); \
    } while (0)

    eval_sqr_c(c, A[0][0], A[1][0], A[2][0]);
    for (j = 1; j + 2 < l; ++j) {
        eval_sqr_c(tmp, A[0][j], A[1][j], A[2][j]);
        c[j + 2] = tmp[2] + lmpn_add_n(c + j, c + j, tmp, 2);
    }
    eval_sqr_c(tmp, A[0][l - 2], A[1][l - 2], A[2][l - 2]);
    assert(tmp[2] == 0);
    lmpn_add_n(c + l - 2, c + l - 2, tmp, 2);
    eval_sqr_c(tmp, A[0][l - 1], A[1][l - 1], A[2][l - 1]);
    assert(tmp[1] == 0 && tmp[2] == 0);
    c[l - 1] += tmp[0];

    #undef eval_sqr_c
}

/* --------- API ---------- */

void lmpn_mul_n_ws(limb_t *c, const limb_t *a, const limb_t *b, size_t n, limb_t *ws) {
    if (n < MUL_NTT_THRESHOLD) toom44(c, a, n, b, n, ws);
    else ntt(c, a, n, b, n, ws);
}

void lmpn_mul_ws(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {
    if (n < m) {
        const limb_t *t = a; a = b; b = t;
        size_t tm = n; n = m; m = tm;
    }

    if (n < MUL_TOOM22_THRESHOLD) {
        basecase(c, a, n, b, m);
        return;
    }

    if (n == m) {
        if (n < MUL_NTT_THRESHOLD) toom44(c, a, n, b, n, ws);
        else                       ntt(c, a, n, b, n, ws);
        return;
    }

    /* ---- 情况 1：m 很小，basecase 分块 ---- */
    if (m < MUL_TOOM22_THRESHOLD) {
        size_t chunk = MUL_BASECASE_MAX_UN;
        limb_t *tp = ws;   /* inner_ws = 0 */
        limb_t cy;

        if (n <= chunk) {
            basecase(c, a, n, b, m);
            return;
        }

        basecase(c, a, chunk, b, m);
        memcpy(tp, c + chunk, m * sizeof(limb_t));
        a += chunk; n -= chunk; c += chunk;

        while (n > chunk) {
            basecase(c, a, chunk, b, m);
            cy = lmpn_add_n(c, c, tp, m);
            lmpn_add_1(c + m, c + m, chunk, cy);
            memcpy(tp, c + chunk, m * sizeof(limb_t));
            a += chunk; n -= chunk; c += chunk;
        }

        basecase(c, a, n, b, m);
        cy = lmpn_add_n(c, c, tp, m);
        lmpn_add_1(c + m, c + m, n, cy);
        return;
    }

    /* ---- 情况 2：NTT 分块 ---- */
    if (n >= 8 * m && m >= MUL_NTT_THRESHOLD) {
        size_t chunk = 3 * m;
        size_t inner_ws = ntt_ws_size(chunk, m);
        limb_t *tp = ws + inner_ws;
        limb_t cy;

        ntt(c, a, chunk, b, m, ws);
        memcpy(tp, c + chunk, m * sizeof(limb_t));
        a += chunk; n -= chunk; c += chunk;

        while (2 * n >= 7 * m) {   /* n >= 3.5m */
            ntt(c, a, chunk, b, m, ws);
            cy = lmpn_add_n(c, c, tp, m);
            lmpn_add_1(c + m, c + m, chunk, cy);
            memcpy(tp, c + chunk, m * sizeof(limb_t));
            a += chunk; n -= chunk; c += chunk;
        }

        if (n > 0) {
            limb_t *tail_ws = ws + inner_ws + m;
            if (n > m) lmpn_mul_ws(c, a, n, b, m, tail_ws);
            else       lmpn_mul_ws(c, b, m, a, n, tail_ws);
            cy = lmpn_add_n(c, c, tp, m);
            lmpn_add_1(c + m, c + m, n, cy);
        }
        return;
    }

    /* ---- 情况 3：用 2:1 Toom32 分块处理极不平衡输入 ---- */
    if (n >= 4 * m - 15) {
        size_t chunk = 2 * m;
        size_t inner_ws = toom32_ws_size(chunk, m);
        limb_t *tp = ws + inner_ws;
        limb_t cy;

        toom32(c, a, chunk, b, m, ws);
        memcpy(tp, c + chunk, m * sizeof(limb_t));
        a += chunk; n -= chunk; c += chunk;

        while (n >= 3 * m - 8) {
            toom32(c, a, chunk, b, m, ws);
            cy = lmpn_add_n(c, c, tp, m);
            lmpn_add_1(c + m, c + m, chunk, cy);
            memcpy(tp, c + chunk, m * sizeof(limb_t));
            a += chunk; n -= chunk; c += chunk;
        }

        if (n > 0) {
            limb_t *tail_ws = ws + inner_ws + m;
            if (n > m) lmpn_mul_ws(c, a, n, b, m, tail_ws);
            else       lmpn_mul_ws(c, b, m, a, n, tail_ws);
            cy = lmpn_add_n(c, c, tp, m);
            lmpn_add_1(c + m, c + m, n, cy);
        }
        return;
    }

    /* ---- 情况 4：正常分派（m <= n < 4m） ---- */
    if (m < MUL_TOOM33_THRESHOLD) {
        if (4 * n < 5 * m)                            toom22(c, a, n, b, m, ws);
        else if (4 * n < 7 * m)                       toom32(c, a, n, b, m, ws);
        else if (n * 2 > 3 * m + 5 && n < 4 * m - 15) toom42(c, a, n, b, m, ws);
        else                                          toom42(c, a, n, b, m, ws);
    } else if (m < MUL_TOOM44_THRESHOLD) {
        if (6 * n < 7 * m)                            toom33(c, a, n, b, m, ws);
        else if (2 * n < 3 * m)                       toom32(c, a, n, b, m, ws);
        else if (4 * n < 7 * m)                       toom32(c, a, n, b, m, ws);
        else if (n * 2 > 3 * m + 5 && n < 4 * m - 15) toom42(c, a, n, b, m, ws);
        else                                          toom42(c, a, n, b, m, ws);
    } else {
        if (3 * n <= 4 * m - 12)                      toom44(c, a, n, b, m, ws);
        else if (2 * n < 3 * m)                       toom32(c, a, n, b, m, ws);
        else if (4 * n < 7 * m)                       toom32(c, a, n, b, m, ws);
        else if (n * 2 > 3 * m + 5 && n < 4 * m - 15) toom42(c, a, n, b, m, ws);
        else                                          toom42(c, a, n, b, m, ws);
    }
}

void lmpn_sqr_ws(limb_t *c, const limb_t *a, size_t n, limb_t *ws) {
    if (n < SQR_NTT_THRESHOLD) {
        sqr_toom44(c, a, n, ws);
    } else {
        sqr_ntt(c, a, n, ws);
    }
}

int lmpn_mul_n(limb_t *c, const limb_t *a, const limb_t *b, size_t n) {
    size_t sz = lmpn_mul_n_ws_size(n);
    const limb_t *aa = a, *bb = b;
    limb_t *tmp = NULL, *ws = NULL;
    if (unlikely(c == a || c == b)) {
        tmp = lmpn_alloc(n);
        if (unlikely(!tmp)) return 1;
        memcpy(tmp, c, n * sizeof(limb_t));
        if (c == a) aa = tmp;
        if (c == b) bb = tmp;
    }
    if (sz) {
        ws = lmpn_alloc(sz);
        if (unlikely(!ws)) { free(tmp); return 1; }
    }
    lmpn_mul_n_ws(c, aa, bb, n, ws);
    free(ws);
    free(tmp);
    return 0;
}


int lmpn_mul(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m) {
    size_t sz = lmpn_mul_ws_size(n, m);
    const limb_t *aa = a, *bb = b;
    limb_t *tmp = NULL, *ws = NULL;
    if (unlikely(c == a || c == b)) {
        size_t copy = c == a ? n : m;
        if (c == a && c == b && m > copy) copy = m;
        tmp = lmpn_alloc(copy);
        if (unlikely(!tmp)) return 1;
        memcpy(tmp, c, copy * sizeof(limb_t));
        if (c == a) aa = tmp;
        if (c == b) bb = tmp;
    }
    if (sz) {
        ws = lmpn_alloc(sz);
        if (unlikely(!ws)) { free(tmp); return 1; }
    }
    lmpn_mul_ws(c, aa, n, bb, m, ws);
    free(ws);
    free(tmp);
    return 0;
}

int lmpn_sqr(limb_t *c, const limb_t *a, size_t n) {
    size_t sz = lmpn_sqr_ws_size(n);
    limb_t *ws = sz ? lmpn_alloc(sz) : NULL;
    if (unlikely(sz && !ws)) return 1;
    const limb_t *aa = a;
    limb_t *tmp = NULL;
    if (unlikely(c == a)) {
        tmp = lmpn_alloc(n);
        if (unlikely(!tmp)) { free(ws); return 1; }
        memcpy(tmp, a, n * sizeof(limb_t));
        aa = tmp;
    }
    lmpn_sqr_ws(c, aa, n, ws);
    free(ws);
    free(tmp);
    return 0;
}