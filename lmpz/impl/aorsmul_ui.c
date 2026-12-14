#include "lmp.h"
#include "impl.h"

void _lmpz_aorsmul_ui(lmpz_t z, const limb_t *ap, size_t an, limb_t b, size_t sign_bit, const pctx_t *pctx) {
    if (!an || !b) return;
    an = lmpn_norm(ap, an);
    if (!an) return;
    if (an >= LMPN_MAX_LEN) {
        pctx->throw(LMP_EOVERFLOW, "integer multiplication size overflow");
        return;
    }

    size_t zn = lmpz_size(z);
    size_t zsign = lmpz_sign_bit(z);
    limb_t zvalue = zn <= 1 ? lmpz_get_ui(z) : 0;
    int ap_is_z = lmpz_cap(z) && ap == lmpz_limbs(z);
    limb_t ap_value = ap_is_z ? ap[0] : 0;

    if (zn <= 1) {
        lmpz_reserve(z, an + 1, pctx);

        limb_t *zp = lmpz_getptr(z);
        if (ap_is_z && zn == 1) ap = &ap_value;
        zp[an] = lmpn_mul_1(zp, ap, an, b);
        size_t pn = lmpn_norm(zp, an + 1);

        if (!zn) {
            z->size = lmpz_gen_size(pn, sign_bit);
        } else if (zsign == sign_bit) {
            limb_t carry = lmpn_add_1(zp, zp, pn, zvalue);
            z->size = lmpz_gen_size(pn + carry, zsign);
        } else if (pn > 1 || zp[0] > zvalue) {
            lmpn_sub_1(zp, zp, pn, zvalue);
            z->size = lmpz_gen_size(lmpn_norm(zp, pn), sign_bit);
        } else if (zp[0] < zvalue) {
            lmpz_set_signed_ui(z, zvalue - zp[0], zsign);
        } else {
            z->size = 0;
        }
        return;
    }

    if (zsign == sign_bit) {
        size_t n = zn > an ? zn : an;
        if (n >= LMPN_MAX_LEN) {
            pctx->throw(LMP_EOVERFLOW, "integer multiplication size overflow");
            return;
        }
        lmpz_reserve(z, n + 1, pctx);

        limb_t *zp = lmpz_getptr(z);
        if (ap_is_z) ap = zp;
        limb_t carry;
        if (zn >= an) {
            carry = lmpn_addmul_1(zp, ap, an, b);
            if (carry && zn > an) {
                carry = lmpn_add_1(zp + an, zp + an, zn - an, carry);
            }
            if (carry) zp[zn] = carry;
            z->size = lmpz_gen_size(zn + !!carry, zsign);
        } else {
            // Preserve z in the low limbs and avoid zeroing the product range.
            carry = lmpn_addmul_1(zp, ap, zn, b);
            limb_t top = lmpn_mul_1(zp + zn, ap + zn, an - zn, b);
            carry = lmpn_add_1(zp + zn, zp + zn, an - zn, carry);
            zp[an] = top + carry;
            z->size = lmpz_gen_size(an + !!zp[an], zsign);
        }
        return;
    }

    size_t n = zn > an + 1 ? zn : an + 1;
    lmpz_reserve(z, n, pctx);

    limb_t *zp = lmpz_getptr(z);
    if (ap_is_z) ap = zp;
    for (size_t i = zn; i < n; ++i) zp[i] = 0;
    limb_t borrow = lmpn_submul_1(zp, ap, an, b);
    int underflow = lmpn_sub_1(zp + an, zp + an, n - an, borrow);
    size_t result_sign = underflow ? sign_bit : zsign;
    if (underflow) lmpn_neg(zp, zp, n);
    z->size = lmpz_gen_size(lmpn_norm(zp, n), result_sign);
}
