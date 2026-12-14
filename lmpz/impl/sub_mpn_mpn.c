#include "lmp.h"
#include "impl.h"

void _lmpz_sub_mpn_mpn(lmpz_t z, size_t sign_bit, const limb_t *ap, size_t an, const limb_t *bp, size_t bn, const pctx_t *pctx) {
    lmpz_reserve(z, an, pctx);
    lmpn_sub(lmpz_getptr(z), ap, an, bp, bn);
    z->size = lmpn_norm(lmpz_getptr(z), an) | sign_bit;
}