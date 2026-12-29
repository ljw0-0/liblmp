#include "lmp-impl.h"

void lmpq_div_ui(lmpq_t r, const lmpq_t a, limb_t b) {
    if (!b) {
        light_throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    _lmpq_div_ui(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), b);
}