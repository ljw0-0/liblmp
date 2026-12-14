#include "lmp.h"
#include "impl.h"

static void lmpz_fcdiv_q_ui(lmpz_t q, const lmpz_t a, limb_t b, size_t sign_bit, const pctx_t *pctx) {
    if (unlikely(!b)) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    if (lmpz_is_zero(a)) lmpz_zero(q);
    else if (a->size == (1 ^ sign_bit)) lmpz_set_signed_ui(q, lmpz_get_ui(a)/b, lmpz_sign_bit(a));
    else if (lmpz_size(a) == 1) lmpz_set_signed_ui(q, (lmpz_get_ui(a)-1)/b+1, lmpz_sign_bit(a));
    else {
        lmpz_reserve(q, lmpz_size(a), pctx);
        if (lmpn_div_qr_1(lmpz_getptr(q), lmpz_getptr(a), lmpz_size(a), b) && (lmpz_sign_bit(a) ^ sign_bit)) lmpn_add_1(lmpz_getptr(q), lmpz_getptr(q), lmpz_size(a), 1);
        q->size = lmpz_gen_size(lmpz_size(a) - !lmpz_at(q, lmpz_size(a)-1), lmpz_sign_bit(a));
    }
}

void lmpz_fdiv_q_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx) {lmpz_fcdiv_q_ui(q, a, b, 0, pctx);}
void lmpz_cdiv_q_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx) {lmpz_fcdiv_q_ui(q, a, b, LMPZ_SIGN_BIT, pctx);}