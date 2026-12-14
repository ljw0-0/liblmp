#include "lmp.h"
#include "impl.h"

void _lmpz_aors_mpn(lmpz_t z, const lmpz_t a, const limb_t *bp, size_t bn, size_t sign_bit, const pctx_t *pctx) {
    if (lmpz_sign_bit(a) ^ sign_bit) {
        if (lmpz_size(a) <= 1) {
            limb_t al = lmpz_get_ui(a);
            if (bn > 1 || bp[0] > al) return _lmpz_sub_mpn_mpn(z, sign_bit, bp, bn, &al, 1, pctx);
            if (bp[0] < al) return _lmpz_sub_mpn_mpn(z, lmpz_sign_bit(a), &al, 1, bp, 1, pctx);
            lmpz_zero(z);
            return;
        }
        if (lmpz_size(a) > bn) return _lmpz_sub_mpn_mpn(z, lmpz_sign_bit(a), lmpz_limbs(a), lmpz_size(a), bp, bn, pctx);
        if (lmpz_size(a) < bn) return _lmpz_sub_mpn_mpn(z, sign_bit, bp, bn, lmpz_limbs(a), lmpz_size(a), pctx);
        lmpz_reserve(z, lmpz_size(a), pctx);
        int borrow = lmpn_sub_n(lmpz_getptr(z), lmpz_getptr(a), bp, bn);
        size_t result_sign = borrow ? sign_bit : lmpz_sign_bit(a);
        if (borrow) lmpn_neg(lmpz_getptr(z), lmpz_getptr(z), bn);
        z->size = lmpz_gen_size(lmpn_norm(lmpz_getptr(z), bn), result_sign);
        return;
    }
    if (lmpz_size(a) <= 1) {
        limb_t al = lmpz_get_ui(a);
        return _lmpz_add_mpn_mpn(z, lmpz_sign_bit(a), bp, bn, &al, 1, pctx);
    }
    if (lmpz_size(a) >= bn)
        _lmpz_add_mpn_mpn(z, lmpz_sign_bit(a), lmpz_limbs(a), lmpz_size(a), bp, bn, pctx);
    else
        _lmpz_add_mpn_mpn(z, lmpz_sign_bit(a), bp, bn, lmpz_limbs(a), lmpz_size(a), pctx);
}