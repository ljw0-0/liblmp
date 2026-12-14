#include "lmp.h"
#include "impl.h"

void _lmpq_div_lmpz(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t b, const pctx_t *pctx) {
    _lmpq_mul_lmpz(rq, rp, aq, ap, b, pctx);
    if (lmpz_is_negative(rq)) {
        rp->size = lmpz_neg_size(rp->size);
        rq->size = lmpz_neg_size(rq->size);
    }
}