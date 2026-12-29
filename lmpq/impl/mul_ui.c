#include "lmp.h"
#include "impl.h"

void _lmpq_mul_ui(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, limb_t b) {
    limb_t d;
    if (!b) {
        lmpz_zero(rp);
        lmpz_one(rq);
        return;
    }
    d = lmpz_gcd_ui(aq, b);
    lmpz_divexact_ui(rq, aq, d);
    lmpz_mul_si(rp, ap, b/d);
}