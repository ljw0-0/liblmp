#include "lmp.h"

void lmpq_div_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b, const pctx_t *pctx) {
    if (lmpz_is_zero(b)) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    _lmpq_div_lmpz(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), b, pctx);
}