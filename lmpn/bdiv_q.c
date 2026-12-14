#include "lmp.h"
#include "impl.h"
#include <assert.h>
#include <string.h>

void lmpn_bdiv_q(limb_t *q, const limb_t *a, size_t n, const limb_t *b, size_t m, const pctx_t *pctx) {
    assert(b[0] & 1 && n >= m);
    limb_t *tb = NULL;
    const limb_t *bp = b;
    if (unlikely(q == b)) {
        tb = lmpn_alloc(m);
        memcpy(tb, b, m * sizeof(limb_t));
        bp = tb;
    }

    limb_t *tmp = lmpn_alloc(n);
    memcpy(tmp, a, n*sizeof(limb_t));
    _lmpn_bdiv_q(q, tmp, n, bp, m, pctx);
    pctx->free(tmp);
    if (tb) pctx->free(tb);
}
