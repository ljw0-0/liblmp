#include "lmp-impl.h"

int lmpz_sizeinbase(const lmpz_t z, int base) {
    if (lmpz_is_zero(z)) return 1;
    return lmpn_sizeinbase(lmpz_get_mpn(z), lmpz_size(z), base);
}