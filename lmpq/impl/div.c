#include "lmp.h"
#include "impl.h"

int _lmpq_div(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t bp, const lmpz_t bq) {
    int err = _lmpq_mul(rp, rq, ap, aq, bq, bp);
    if (unlikely(err)) return err;
    if (lmpz_is_negative(rq)) {
        rp->size = lmpz_neg_size(rp->size);
        rq->size = lmpz_neg_size(rq->size);
    }
    return 0;
}