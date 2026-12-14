#include "lmp.h"
#include "impl.h"
#include <assert.h>

static void lmpz_fcdiv_qr(lmpz_t q, lmpz_t r, const lmpz_t a, const lmpz_t b, size_t sign_bit, const pctx_t *pctx) {
    if (unlikely(lmpz_is_zero(b))) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    size_t sa = lmpz_size(a), sb = lmpz_size(b);
    size_t sign_a = lmpz_sign_bit(a), sign_b = lmpz_sign_bit(b);
    int cdiv = ((sign_a ^ sign_b ^ sign_bit) & LMPZ_SIGN_BIT) != 0;

    if (lmpz_is_zero(a)) {
        lmpz_zero(q);
        lmpz_zero(r);
    } else if (sa < sb) {
        if (!cdiv) {
            lmpz_set(r, a, pctx);
            lmpz_zero(q);
        } else {
            lmpz_reserve(r, sb, pctx);
            #ifdef NDEBUG
            lmpn_sub(lmpz_getptr(r), lmpz_get_mpn(b), sb, lmpz_get_mpn(a), sa);
            #else
            int borrow = lmpn_sub(lmpz_getptr(r), lmpz_get_mpn(b), sb, lmpz_get_mpn(a), sa);
            assert(!borrow);
            #endif
            r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), sign_b ^ sign_bit);
            lmpz_set_signed_ui(q, 1, sign_a ^ sign_b);
        }
    } else if (sa == 1) {
        limb_t au = lmpz_get_ui(a), bu = lmpz_get_ui(b);
        limb_t rem = au % bu, quot = au / bu;
        if (cdiv && rem) {
            ++quot;
            rem = bu - rem;
        }
        lmpz_set_signed_ui(q, quot, sign_a ^ sign_b);
        lmpz_set_signed_ui(r, rem, rem ? (cdiv ? sign_b ^ sign_bit : sign_a) : 0);
    } else if (sb == 1) {
        lmpz_reserve(q, sa, pctx);
        limb_t bu = lmpz_get_ui(b);
        limb_t rem = lmpn_div_qr_1(lmpz_getptr(q), lmpz_getptr(a), sa, bu);
        if (cdiv && rem) {
            #ifdef NDEBUG
            lmpn_add_1(lmpz_getptr(q), lmpz_getptr(q), sa, 1);
            #else
            limb_t carry = lmpn_add_1(lmpz_getptr(q), lmpz_getptr(q), sa, 1);
            assert(!carry);
            #endif
            rem = bu - rem;
        }
        q->size = lmpz_gen_size(sa - !lmpz_at(q, sa-1), sign_a ^ sign_b);
        lmpz_set_signed_ui(r, rem, rem ? (cdiv ? sign_b ^ sign_bit : sign_a) : 0);
    } else {
        size_t qn = sa - sb + 1;
        lmpz_reserve(q, qn, pctx);
        lmpz_reserve(r, sb, pctx);
        if (cdiv) {
            lmpn_cdiv_qr(lmpz_getptr(q), lmpz_getptr(r), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
            r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), sign_b ^ sign_bit);
        } else {
            lmpn_div_qr(lmpz_getptr(q), lmpz_getptr(r), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
            r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), sign_a);
        }
        q->size = lmpz_gen_size(qn - !lmpz_at(q, qn-1), sign_a ^ sign_b);
    }
}

void lmpz_fdiv_qr(lmpz_t q, lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {lmpz_fcdiv_qr(q, r, a, b, 0, pctx);}
void lmpz_cdiv_qr(lmpz_t q, lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {lmpz_fcdiv_qr(q, r, a, b, LMPZ_SIGN_BIT, pctx);}