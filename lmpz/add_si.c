#include "lmp-impl.h"

void lmpz_add_si(lmpz_t z, const lmpz_t a, slimb_t b) {
    if (b >= 0) lmpz_add_ui(z, a, b);
    else lmpz_sub_ui(z, a, -(limb_t)b);
}