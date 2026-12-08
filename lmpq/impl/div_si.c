#include "lmp.h"
#include "impl.h"

int _lmpq_div_si(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, slimb_t b) {
    int err = _lmpq_mul_ui(rq, rp, aq, ap, limb_abs(b));
    if (unlikely(err)) return err;
    if (b < 0) rp->size = lmpz_neg_size(rp->size);
    return 0;
}