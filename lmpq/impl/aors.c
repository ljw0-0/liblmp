#include "lmp.h"

static int lmpq_finish_aors(lmpq_t r, const lmpq_t a, const lmpz_t product, size_t sign_bit) {
    int err;
    lmpz_t num;
    lmpz_init(num);
    if (lmpz_is_zero(product)) {
        err = lmpz_set(num, lmpq_numref(a));
    } else {
        limb_t product_limb = lmpz_get_ui(product);
        const limb_t *product_ptr = lmpz_cap(product) ? lmpz_limbs(product) : &product_limb;
        err = _lmpz_aors_mpn(num, lmpq_numref(a), product_ptr, lmpz_size(product), lmpz_sign_bit(product) ^ sign_bit);
    }
    if (!err) err = lmpz_set(lmpq_numref(r), num);
    if (!err) err = lmpz_set(lmpq_denref(r), lmpq_denref(a));
    lmpz_clear(num);
    return err;
}

int _lmpq_aors_ui(lmpq_t r, const lmpq_t a, limb_t b, size_t sign_bit) {
    int err;
    lmpz_t product;
    if (LMP_UNLIKELY(lmpz_is_zero(lmpq_denref(a)))) return LMP_EDIVZERO;
    lmpz_init(product);
    err = lmpz_mul_ui(product, lmpq_denref(a), b);
    if (!err) err = lmpq_finish_aors(r, a, product, sign_bit);
    lmpz_clear(product);
    return err;
}

int _lmpq_aors_lmpz(lmpq_t r, const lmpq_t a, const lmpz_t b, size_t sign_bit) {
    int err;
    lmpz_t product;
    if (LMP_UNLIKELY(lmpz_is_zero(lmpq_denref(a)))) return LMP_EDIVZERO;
    lmpz_init(product);
    err = lmpz_mul(product, lmpq_denref(a), b);
    if (!err) err = lmpq_finish_aors(r, a, product, sign_bit);
    lmpz_clear(product);
    return err;
}
