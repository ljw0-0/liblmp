#include "lmp-impl.h"

void lmpq_sqr(lmpq_t r, const lmpq_t a) {
    lmpz_sqr(lmpq_numref(r), lmpq_numref(a));
    lmpz_sqr(lmpq_denref(r), lmpq_denref(a));
}