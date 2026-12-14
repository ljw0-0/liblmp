#include "lmp.h"

void lmpz_add_si(lmpz_t z, const lmpz_t a, slimb_t b, const pctx_t *pctx) {
    if (b >= 0) lmpz_add_ui(z, a, b, pctx);
    else lmpz_sub_ui(z, a, -(limb_t)b, pctx);
}