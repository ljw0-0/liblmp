#include "lmp.h"
#include "impl.h"
#include <stdlib.h>

void lmpz_reserve(lmpz_t z, size_t n, const pctx_t *pctx) {
    if (unlikely(n > LMPN_MAX_LEN)) {
        pctx->throw(LMP_EOVERFLOW, "integer limb allocation overflow");
        return;
    }
    if (unlikely(lmpz_cap(z) < n)) {
        void *p = lmpz_cap(z) ? lmpn_realloc(lmpz_getptr(z), n) : lmpn_alloc(n);
        z->limb = (uintptr_t)p;
        z->alloc = n;
    }
}