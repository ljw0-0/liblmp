#include "lmp.h"
#include "impl.h"
#include <assert.h>

void _lmpz_mul_mpn_mpn(lmpz_t z, size_t sign_bit, limb_t *ap, size_t an, limb_t *bp, size_t bn, const pctx_t *pctx) {
    assert(ap[an-1]);
    assert(bp[bn-1]);

    lmpz_reserve(z, an+bn, pctx);

    if (an >= bn) lmpn_mul(lmpz_getptr(z), ap, an, bp, bn, pctx);
    else lmpn_mul(lmpz_getptr(z), bp, bn, ap, an, pctx);

    z->size = (an+bn-!lmpz_at(z, an+bn-1))|sign_bit;

}