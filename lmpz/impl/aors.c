#include "lmp.h"

void _lmpz_aors(lmpz_t z, const lmpz_t a, const lmpz_t b, size_t sign_bit, const pctx_t *pctx) {
    if (lmpz_cap(b)) _lmpz_aors_mpn(z, a, lmpz_limbs(b), lmpz_size(b), lmpz_sign_bit(b) ^ sign_bit, pctx);
    else _lmpz_aors_ui(z, a, lmpz_limb(b), lmpz_sign_bit(b) ^ sign_bit, pctx);
}