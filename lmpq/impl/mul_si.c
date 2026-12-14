#include "lmp.h"
#include "impl.h"

void _lmpq_mul_si(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, slimb_t b, const pctx_t *pctx) {
    limb_t d;
    if (!b) {
        lmpz_zero(rp);
        lmpz_one(rq);
        return;
    }
    d = lmpz_gcd_ui(aq, limb_abs(b));
    lmpz_divexact_ui(rq, aq, d, pctx);
    lmpz_mul_si(rp, ap, b/d, pctx);
}