#include "lmp.h"

void lmpq_mul_ui(lmpq_t r, const lmpq_t a, limb_t b, const pctx_t *pctx) {
    _lmpq_mul_ui(lmpq_numref(r), lmpq_denref(r), lmpq_numref(a), lmpq_denref(a), b, pctx);
}