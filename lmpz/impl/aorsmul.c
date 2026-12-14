#include "lmp.h"

void _lmpz_aorsmul(lmpz_t z, const lmpz_t a, const lmpz_t b, size_t sign_bit, const pctx_t *pctx) {
    lmpz_t tmp;

    lmpz_init(tmp);
    lmpz_mul(tmp, a, b, pctx);
    _lmpz_aors(z, z, tmp, sign_bit, pctx);
    lmpz_clear(tmp, pctx);
}