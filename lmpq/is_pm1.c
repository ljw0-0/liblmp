#include "lmp-impl.h"

int lmpq_is_pm1(const lmpq_t q) {
    return lmpz_is_pm1(lmpq_numref(q)) && lmpz_is_one(lmpq_denref(q));
}