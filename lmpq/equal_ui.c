#include "lmp.h"

int lmpq_equal_ui(const lmpq_t a, limb_t b) {
    return lmpz_equal_ui(lmpq_get_num(a), b) && lmpz_is_one(lmpq_get_den(a));
}