#include "lmp.h"
#include "impl.h"

void _lmpq_div(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq, const pctx_t *pctx) {
    _lmpq_mul(rp, rq, ap, aq, bq, bp, pctx);
    if (lmpz_is_negative(rq)) {
        rp->size = lmpz_neg_size(rp->size);
        rq->size = lmpz_neg_size(rq->size);
    }
}