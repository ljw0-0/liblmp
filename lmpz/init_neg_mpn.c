#include "lmp.h"
#include "impl.h"
#include "string.h"

void lmpz_init_neg_mpn(lmpz_t z, const limb_t *ap, size_t an, const pctx_t *pctx) {
    lmpz_init_reserve(z, an, pctx);
    memcpy(lmpz_getptr(z), ap, an*sizeof(limb_t));
    z->size = lmpz_neg_size(lmpn_norm(ap, an));
}