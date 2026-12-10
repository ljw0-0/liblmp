#include "lmp.h"
#include "impl.h"

int lmpq_is_zero(const lmpq_t q) {
    return lmpz_is_zero(lmpq_numref(q)) && likely(!lmpz_is_zero(lmpq_denref(q)));
}