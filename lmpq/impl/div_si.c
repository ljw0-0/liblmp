#include "lmp.h"
#include "impl.h"

void _lmpq_div_si(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, slimb_t b, const pctx_t *pctx) {
    _lmpq_mul_ui(rq, rp, aq, ap, limb_abs(b), pctx);
    if (b < 0) rp->size = lmpz_neg_size(rp->size);
}