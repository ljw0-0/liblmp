#include "lmp.h"

int lmpz_addmul(lmpz_t z, const lmpz_t a, const lmpz_t b) {
    int err;
    lmpz_t tmp;

    lmpz_init(tmp);
    err = lmpz_mul(tmp, a, b) || lmpz_add(z, z, tmp);
    lmpz_clear(tmp);

    return err;
}