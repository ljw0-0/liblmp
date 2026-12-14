#include "lmp.h"
#include "impl.h"
#include <assert.h>

static void lmpz_fcdiv_q(lmpz_t q, const lmpz_t a, const lmpz_t b, size_t sign_bit, const pctx_t *pctx) {
    if (unlikely(lmpz_is_zero(b))) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    size_t sa = lmpz_size(a), sb = lmpz_size(b);
    size_t sign_a = lmpz_sign_bit(a), sign_b = lmpz_sign_bit(b);
    int cdiv = ((sign_a ^ sign_b ^ sign_bit) & LMPZ_SIGN_BIT) != 0;

    if (lmpz_is_zero(a)) {
        lmpz_zero(q);
    } else if (sa < sb) {
        if (!cdiv) lmpz_zero(q);
        else lmpz_set_signed_ui(q, 1, sign_a ^ sign_b);
    } else if (sa == 1) {
        limb_t au = lmpz_get_ui(a), bu = lmpz_get_ui(b);
        lmpz_set_signed_ui(q, au / bu + (cdiv && au % bu), sign_a ^ sign_b);
    } else if (sb == 1) {
        lmpz_reserve(q, sa, pctx);
        if (lmpn_div_qr_1(lmpz_getptr(q), lmpz_getptr(a), sa, lmpz_get_ui(b)) && cdiv) {
            #ifdef NDEBUG
            lmpn_add_1(lmpz_getptr(q), lmpz_getptr(q), sa, 1);
            #else
            limb_t carry = lmpn_add_1(lmpz_getptr(q), lmpz_getptr(q), sa, 1);
            assert(!carry);
            #endif
        }
        q->size = lmpz_gen_size(sa - !lmpz_at(q, sa-1), sign_a ^ sign_b);
    } else {
        size_t qn = sa - sb + 1;
        lmpz_reserve(q, qn, pctx);
        if (cdiv) lmpn_cdiv_q(lmpz_getptr(q), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
        else lmpn_div_q(lmpz_getptr(q), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
        q->size = lmpz_gen_size(qn - !lmpz_at(q, qn-1), sign_a ^ sign_b);
    }
}

void lmpz_fdiv_q(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {lmpz_fcdiv_q(q, a, b, 0, pctx);}
void lmpz_cdiv_q(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {lmpz_fcdiv_q(q, a, b, LMPZ_SIGN_BIT, pctx);}