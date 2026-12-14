#include "lmp.h"

void lmpq_div(lmpq_t r, const lmpq_t a, const lmpq_t b, const pctx_t *pctx) {
    if (lmpz_is_zero(lmpq_numref(b))) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    _lmpq_div(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), lmpq_numref(b), lmpq_denref(b), pctx);
}