#include "lmp.h"

int lmpq_equal_si(const lmpq_t a, slimb_t b) {
    return lmpz_equal_si(lmpq_get_num(a), b) && lmpz_is_one(lmpq_get_den(a));
}