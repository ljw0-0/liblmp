#include "lmp.h"
#include "impl.h"
#include <stdlib.h>

void lmpz_shrink(lmpz_t z, const pctx_t *pctx) {
    if (likely(lmpz_size(z) < lmpz_cap(z))) {
        if (lmpz_size(z) <= 1) {
            limb_t val = lmpz_at(z, 0);
            pctx->free(lmpz_getptr(z));
            z->alloc = 0;
            z->limb = val;
        } else {
            limb_t *p = lmpn_realloc(lmpz_getptr(z), lmpz_size(z));
            z->alloc = lmpz_size(z);
            z->limb = (uintptr_t)p;
        }
    }
}