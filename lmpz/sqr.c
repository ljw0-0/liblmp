#include "lmp.h"

void lmpz_sqr(lmpz_t z, const lmpz_t a, const pctx_t *pctx) {
    size_t sz;
    if (lmpz_is_zero(a)) {
        lmpz_zero(z);
        return;
    }
    sz = lmpz_size(a);
    if (sz == 1) {
        limb_t u = lmpz_get_ui(a);
        limb_t hi, lo;
        limb_mul(&hi, &lo, u, u);
        lmpz_set_uiui(z, hi, lo, pctx);
        return;
    }
    lmpz_reserve(z, sz<<1, pctx);
    lmpn_sqr(lmpz_limbs(z), lmpz_limbs(a), sz, pctx);
    z->size = (sz<<1) - !lmpz_at(z, (sz<<1)-1);
}