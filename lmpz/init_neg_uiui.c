#include "lmp.h"
#include "impl.h"

void lmpz_init_neg_uiui(lmpz_t z, limb_t hi, limb_t lo, const pctx_t *pctx) {
    if (hi == 0) lmpz_init_neg_ui(z, lo);
    else {
        lmpz_init_reserve(z, 2, pctx);
        lmpz_at(z, 0) = lo;
        lmpz_at(z, 1) = hi;
        z->size = 2 ^ LMPZ_SIGN_BIT;
    }
}