#include "lmp.h"

void lmpq_add(lmpq_t r, const lmpq_t a, const lmpq_t b, const pctx_t *pctx) {
    _lmpq_add(lmpq_numref(r), lmpq_denref(r),
              lmpq_numref(a), lmpq_denref(a),
              lmpq_numref(b), lmpq_denref(b), pctx);
}
