#include "lmp.h"
#include "impl.h"
#include <stdlib.h>

void lmpz_init_reserve(lmpz_t z, size_t n, const pctx_t *pctx) {
    if (unlikely(n > LMPN_MAX_LEN)) {
        pctx->throw(LMP_EOVERFLOW, "integer limb allocation overflow");
        return;
    }
    if (likely(n)) {
        void *p = lmpn_alloc(n);
        z->alloc = n;
        z->limb = (uintptr_t)p;
    } else lmpz_init(z);
}