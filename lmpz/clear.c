#include "lmp-impl.h"

void lmpz_clear(lmpz_t z) {
    if (lmpz_cap(z)) light_free(lmpz_getptr(z));
}