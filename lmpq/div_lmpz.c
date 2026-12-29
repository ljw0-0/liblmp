#include "lmp-impl.h"

void lmpq_div_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b) {
    if (lmpz_is_zero(b)) {
        light_throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    _lmpq_div_lmpz(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), b);
}