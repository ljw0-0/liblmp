#include "lmp.h"

void lmpq_div_si(lmpq_t r, const lmpq_t a, slimb_t b, const pctx_t *pctx) {
    if (!b) {
        pctx->throw(LMP_EDIVZERO, "division by zero");
        return;
    }
    _lmpq_div_si(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), b, pctx);
}