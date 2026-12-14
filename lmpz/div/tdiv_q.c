#include "lmp.h"
#include "impl.h"

void lmpz_tdiv_q(lmpz_t q, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {
    if (unlikely(lmpz_is_zero(b))) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    if (lmpz_size(a) < lmpz_size(b)) lmpz_zero(q);
    else if (lmpz_size(a) == 1) lmpz_set_signed_ui(q, lmpz_get_ui(a) / lmpz_get_ui(b), (a->size ^ b->size));
    else if (lmpz_size(b) == 1) {
        size_t sa = lmpz_size(a);
        lmpz_reserve(q, sa, pctx);
        lmpn_div_qr_1(lmpz_getptr(q), lmpz_getptr(a), sa, lmpz_get_ui(b));
        q->size = lmpz_gen_size(sa - !lmpz_at(q, sa-1), lmpz_sign_bit(a));
    } else {
        size_t sa = lmpz_size(a), sb = lmpz_size(b);
        lmpz_reserve(q, sa-sb+1, pctx);
        lmpn_div_q(lmpz_getptr(q), lmpz_getptr(a), sa, lmpz_getptr(b), sb, pctx);
        q->size = lmpz_gen_size(sa-sb+!!lmpz_at(q, sa-sb), (a->size ^ b->size) & LMPZ_SIGN_BIT);
    }
}