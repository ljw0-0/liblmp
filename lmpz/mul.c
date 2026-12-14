#include "lmp.h"

void lmpz_mul(lmpz_t z, const lmpz_t a, const lmpz_t b, const pctx_t *pctx) {
    if (lmpz_size(b) > 1) _lmpz_mul_mpn(z, a, lmpz_getptr(b), lmpz_size(b), lmpz_sign_bit(b), pctx);
    else _lmpz_mul_ui(z, a, lmpz_get_ui(b), lmpz_sign_bit(b), pctx);
}