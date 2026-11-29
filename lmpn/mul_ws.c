#include "lmp.h"
#include <string.h>

#define MUL_TOOM22_THRESHOLD 20
#define MUL_TOOM33_THRESHOLD 41
#define MUL_TOOM44_THRESHOLD 58

/* -------- helper -------- */

/* 求值：xp = x0 + x1 + x2 + x3, xm = |x0 - x1 + x2 - x3|
 * 输入: x0 (n), x1 (n), x2 (n), x3 (s, s<=n)
 * 输出: xp (n+1), xm (n+1, 绝对值)
 * tp: 临时, n+1 limb
 * 返回: 1 表示 xm 实际为负（取绝对值之前）
 */
static int toom_eval_dgr3_pm1(limb_t *xp, limb_t *xm,
                              const limb_t *x0, size_t n,
                              size_t s, limb_t *tp) {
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
static int toom_eval_dgr3_pm2(limb_t *xp, limb_t *xm,
                              const limb_t *x0, size_t n,
                              size_t s, limb_t *tp) {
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
static void interpolate_7pts(limb_t *rp, size_t n, int flags,
                             limb_t *w1, limb_t *w3, limb_t *w4, limb_t *w5,
                             size_t w6n, limb_t *tp) {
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
    memset(c, 0, sizeof(limb_t)*m);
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
    lmpn_add(c + l, c + l, n + m - l, pmul, 2 * l + 2);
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
    if (ha >= hb) toom44(vinf, a + 3 * l, ha, b + 3 * l, hb, scratch_out);
    else          toom44(vinf, b + 3 * l, hb, a + 3 * l, ha, scratch_out);

    /* --- 插值 --- */
    flags = 0;
    if (neg_a1 ^ neg_b1) flags |= 1;   /* toom7_w1_neg: vm2 为负 */
    if (neg_a3 ^ neg_b3) flags |= 2;   /* toom7_w3_neg: vm1 为负 */

    interpolate_7pts(c, l, flags, vm2, vm1, v2, vh, twor, tp);
}

/* -------- Square -------- */

/* --------- API ---------- */

void lmpn_mul_n_ws(limb_t *c, const limb_t *a, const limb_t *b, size_t n, limb_t *ws) {
    toom44(c, a, n, b, n, ws);
}

void lmpn_mul_ws(limb_t *c, const limb_t *a, size_t n, const limb_t *b, size_t m, limb_t *ws) {}