#include "lmp.h"
#include "impl.h"
#include <assert.h>

void lmpz_tdiv_qr(lmpz_t q, lmpz_t r, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {
    if (unlikely(lmpz_is_zero(b))) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    if (lmpz_is_zero(a)) {
        lmpz_zero(q);
        lmpz_zero(r);
    } else if (lmpz_size(a) < lmpz_size(b)) {
        lmpz_set(r, a, pctx);
        lmpz_zero(q);
    } else if (lmpz_size(a) == 1) {
        limb_t au = lmpz_get_ui(a), bu = lmpz_get_ui(b);
        assert(lmpz_size(b) == 1);
        lmpz_set_signed_ui(r, au % bu, a->size ^ 1);
        lmpz_set_signed_ui(q, au / bu, (a->size ^ b->size));
    } else if (lmpz_size(b) == 1) {
        size_t sa = lmpz_size(a);
        lmpz_reserve(q, sa, pctx);
        lmpz_set_signed_ui(r, lmpn_div_qr_1(lmpz_getptr(q), lmpz_getptr(a), sa, lmpz_get_ui(b)), lmpz_sign_bit(a));
        q->size = lmpz_gen_size(sa - !lmpz_at(q, sa-1), lmpz_sign_bit(a));
    } else {
        size_t sa = lmpz_size(a), sb = lmpz_size(b);
        lmpz_reserve(q, sa-sb+1, pctx);
        lmpz_reserve(r, sb, pctx);
        lmpn_div_qr(lmpz_getptr(q), lmpz_getptr(r), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
        q->size = lmpz_gen_size(sa-sb+!!lmpz_at(q, sa-sb), (a->size ^ b->size) & LMPZ_SIGN_BIT);
        r->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(r), sb), lmpz_sign_bit(a));
    }
}