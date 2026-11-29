#include "lmp.h"

int lmpq_neg(lmpq_t q, const lmpq_t a) {
    return lmpz_set(lmpq_denref(q), lmpq_denref(a)) || lmpz_neg(lmpq_numref(q), lmpq_numref(a));
}