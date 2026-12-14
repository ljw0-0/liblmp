#include "lmp.h"
#include "impl.h"
#include <assert.h>

static void lmpz_fcdiv_r(lmpz_t r, const lmpz_t a, const lmpz_t b, size_t sign_bit, const pctx_t *pctx) {
    if (unlikely(lmpz_is_zero(b))) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    size_t sa = lmpz_size(a), sb = lmpz_size(b);
    size_t sign_a = lmpz_sign_bit(a), sign_b = lmpz_sign_bit(b);
    int cdiv = ((sign_a ^ sign_b ^ sign_bit) & LMPZ_SIGN_BIT) != 0;

    if (lmpz_is_zero(a)) {
        lmpz_zero(r);
    } else if (sa < sb) {
        if (!cdiv) {
            lmpz_set(r, a, pctx);
        } else {
            lmpz_reserve(r, sb, pctx);
            #ifdef NDEBUG
            lmpn_sub(lmpz_getptr(r), lmpz_get_mpn(b), sb, lmpz_get_mpn(a), sa);
            #else
            int borrow = lmpn_sub(lmpz_getptr(r), lmpz_get_mpn(b), sb, lmpz_get_mpn(a), sa);
            assert(!borrow);
            #endif
            r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), sign_b ^ sign_bit);
        }
    } else if (sa == 1) {
        limb_t au = lmpz_get_ui(a), bu = lmpz_get_ui(b);
        limb_t rem = au % bu;
        if (cdiv && rem) rem = bu - rem;
        lmpz_set_signed_ui(r, rem, rem ? (cdiv ? sign_b ^ sign_bit : sign_a) : 0);
    } else if (sb == 1) {
        limb_t bu = lmpz_get_ui(b);
        limb_t rem = lmpn_div_r_1(lmpz_getptr(a), sa, bu);
        if (cdiv && rem) rem = bu - rem;
        lmpz_set_signed_ui(r, rem, rem ? (cdiv ? sign_b ^ sign_bit : sign_a) : 0);
    } else {
        lmpz_reserve(r, sb, pctx);
        if (cdiv) {
            lmpn_cdiv_r(lmpz_getptr(r), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
            r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), sign_b ^ sign_bit);
        } else {
            lmpn_div_r(lmpz_getptr(r), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
            r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), sign_a);
        }
    }
}

void lmpz_fdiv_r(lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {lmpz_fcdiv_r(r, a, b, 0, pctx);}
void lmpz_cdiv_r(lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {lmpz_fcdiv_r(r, a, b, LMPZ_SIGN_BIT, pctx);}