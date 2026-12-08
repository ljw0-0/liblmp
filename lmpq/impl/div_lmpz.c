#include "lmp.h"
#include "impl.h"

int _lmpq_div_lmpz(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, const lmpz_t b) {
    int err = _lmpq_mul_lmpz(rq, rp, aq, ap, b);
    if (unlikely(err)) return err;
    if (lmpz_is_negative(rq)) {
        rp->size = lmpz_neg_size(rp->size);
        rq->size = lmpz_neg_size(rq->size);
    }
    return 0;
}