#include "lmp.h"
#include "impl.h"

void lmpz_init_set_signed_uiui(lmpz_t z, limb_t hi, limb_t lo, size_t sign_bit, const pctx_t *pctx) {
    if (hi == 0) lmpz_init_set_signed_ui(z, lo, sign_bit);
    else {
        lmpz_init_reserve(z, 2, pctx);
        lmpz_at(z, 0) = lo;
        lmpz_at(z, 1) = hi;
        z->size = 2 ^ sign_bit;
    }
}