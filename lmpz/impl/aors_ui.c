#include "lmp.h"

void _lmpz_aors_ui(lmpz_t z, const lmpz_t a, limb_t b, size_t sign_bit, const pctx_t *pctx) {
    size_t an = lmpz_size(a), asign = lmpz_sign_bit(a);
    if (asign ^ sign_bit) {
        if (an > 1) return _lmpz_sub_mpn_ui(z, asign, lmpz_getptr(a), an, b, pctx);
        limb_t al = lmpz_get_ui(a);
        if (al >= b) lmpz_set_signed_ui(z, al - b, asign);
        else lmpz_set_signed_ui(z, b - al, sign_bit);
        return;
    }

    if (an > 1) return _lmpz_add_mpn_ui(z, asign, lmpz_getptr(a), an, b, pctx);

    limb_t al = lmpz_get_ui(a);
    limb_t sum = al + b;
    lmpz_set_signed_uiui(z, sum < al, sum, asign, pctx);
}