#include "lmp.h"

int lmpq_equal(const lmpq_t a, const lmpq_t b) {
    return lmpz_equal(lmpq_get_num(a), lmpq_get_num(b)) && lmpz_equal(lmpq_get_den(a), lmpq_get_den(b));
}