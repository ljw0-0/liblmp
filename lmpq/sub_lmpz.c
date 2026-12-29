#include "lmp-impl.h"

void lmpq_sub_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b) {
    lmpz_t product;
    if (lmpz_is_zero(lmpq_denref(a))) {
        light_throw(LMP_EDIVZERO, "rational denominator is zero");
        return;
    }
    if (r == a) return lmpz_submul(lmpq_numref(r), lmpq_denref(a), b);
    lmpz_init(product);
    lmpz_mul(product, lmpq_denref(a), b);
    lmpz_sub(lmpq_numref(r), lmpq_numref(a), product);
    lmpz_set(lmpq_denref(r), lmpq_denref(a));
    lmpz_clear(product);
}
