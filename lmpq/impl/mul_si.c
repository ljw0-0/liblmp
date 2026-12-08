#include "lmp.h"
#include "impl.h"

int _lmpq_mul_si(lmpz_t rp, lmpz_t rq, const lmpz_t ap, const lmpz_t aq, slimb_t b) {
    limb_t d;
    if (unlikely(lmpz_is_zero(aq))) return LMP_EDIVZERO;
    if (!b) {
        lmpz_zero(rp);
        lmpz_one(rq);
        return 0;
    }
    d = lmpz_gcd_ui(aq, limb_abs(b));
    return unlikely(lmpz_mul_si(rp, ap, b/d)) || unlikely(lmpz_divexact_ui(rq, aq, d));
}