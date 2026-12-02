#include "lmp.h"

int lmpz_add_si(lmpz_t z, const lmpz_t a, slimb_t b) {
    return b >= 0 ? lmpz_add_ui(z, a, b) : lmpz_sub_ui(z, a, -(limb_t)b);
}