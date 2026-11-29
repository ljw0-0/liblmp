#include "lmp.h"

int _lmpz_aorsmul_ui(lmpz_t z, const limb_t *ap, size_t an, limb_t b, size_t sign_bit) {
    int r = lmpz_reserve(z, an+1);
    if (LMP_UNLIKELY(r)) return r;
    
}