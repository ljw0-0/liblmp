#include "lmp.h"

int lmpq_equal_lmpz(const lmpq_t a, const lmpz_t b) {
    return lmpz_equal(lmpq_get_num(a), b) && lmpz_is_one(lmpq_get_den(a));
}