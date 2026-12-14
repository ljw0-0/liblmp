#include "lmp.h"
#include "impl.h"
#include <string.h>

void lmpz_init_neg(lmpz_t z, const lmpz_t a, const pctx_t *pctx) {
    if (lmpz_cap(a)) {
        lmpz_init_reserve(z, lmpz_size(a), pctx);
        memcpy(lmpz_getptr(z), lmpz_getptr(a), lmpz_size(a)*sizeof(limb_t));
    } else z->limb = a->limb;
    z->size = lmpz_neg_size(a->size);
}