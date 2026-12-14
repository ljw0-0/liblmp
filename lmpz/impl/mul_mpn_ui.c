#include "lmp.h"
#include "impl.h"
#include <assert.h>

void _lmpz_mul_mpn_ui(lmpz_t z, size_t sign_bit, limb_t *ap, size_t an, limb_t b, const pctx_t *pctx) {
    assert(ap[an-1]);

    lmpz_reserve(z, an+1, pctx);
    lmpz_at(z, an) = lmpn_mul_1(lmpz_getptr(z), ap, an, b);
    z->size = (an + !!lmpz_at(z, an)) | sign_bit;
}