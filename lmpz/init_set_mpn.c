#include "lmp.h"
#include "impl.h"
#include "string.h"

void lmpz_init_set_mpn(lmpz_t z, const limb_t *ap, size_t an) {
    lmpz_init_reserve(z, an);
    memcpy(lmpz_getptr(z), ap, an*sizeof(limb_t));
    z->size = lmpn_norm(ap, an);
}