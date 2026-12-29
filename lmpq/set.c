#include "lmp-impl.h"

void lmpq_set(lmpq_t q, const lmpq_t a) {
    lmpz_set(lmpq_numref(q), lmpq_numref(a));
    lmpz_set(lmpq_denref(q), lmpq_denref(a));
}