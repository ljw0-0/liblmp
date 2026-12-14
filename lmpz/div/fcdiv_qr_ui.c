#include "lmp.h"
#include "impl.h"

static limb_t lmpz_fcdiv_qr_ui(lmpz_t q, const lmpz_t a, limb_t b, size_t sign_bit, const pctx_t *pctx) {
    if (unlikely(!b)) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return (limb_t)(-1);
    }
    if (lmpz_is_zero(a)) {
        lmpz_zero(q);
        return 0;
    }
    if (a->size == (1 ^ sign_bit)) {
        limb_t ui = lmpz_get_ui(a);
        lmpz_set_signed_ui(q, ui/b, lmpz_sign_bit(a));
        return ui%b;
    }
    if (lmpz_size(a) == 1) {
        limb_t ui = lmpz_get_ui(a), r = ui%b;
        lmpz_set_signed_ui(q, (ui-1)/b+1, lmpz_sign_bit(a));
        return r ? b-r : 0;
    }
    lmpz_reserve(q, lmpz_size(a), pctx);
    limb_t r = lmpn_div_qr_1(lmpz_getptr(q), lmpz_getptr(a), lmpz_size(a), b);
    if ((lmpz_sign_bit(a) ^ sign_bit) && r) {
        lmpn_add_1(lmpz_getptr(q), lmpz_getptr(q), lmpz_size(a), 1);
        r = b-r;
    }
    q->size = lmpz_gen_size(lmpz_size(a) - !lmpz_at(q, lmpz_size(a)-1), lmpz_sign_bit(a));
    return r;
}

limb_t lmpz_fdiv_qr_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx) {return lmpz_fcdiv_qr_ui(q, a, b, 0, pctx);}
limb_t lmpz_cdiv_qr_ui(lmpz_t q, const lmpz_t a, limb_t b, const pctx_t *pctx) {return lmpz_fcdiv_qr_ui(q, a, b, LMPZ_SIGN_BIT, pctx);}