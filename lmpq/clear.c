#include "lmp.h"

void lmpq_clear(lmpq_t q, const pctx_t *pctx) {
    lmpz_clear(lmpq_numref(q), pctx);
    lmpz_clear(lmpq_denref(q), pctx);
}