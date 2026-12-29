#include "lmp-impl.h"

int lmpq_is_one(const lmpq_t q) {
    return lmpz_is_one(lmpq_numref(q)) && lmpz_is_one(lmpq_denref(q));
}