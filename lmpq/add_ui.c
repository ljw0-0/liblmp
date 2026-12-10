#include "lmp.h"

int lmpq_add_ui(lmpq_t r, const lmpq_t a, limb_t b) {
    int err;
    lmpz_t product;
    if (lmpz_is_zero(lmpq_denref(a))) return LMP_EDIVZERO;
    if (r == a) return lmpz_addmul_ui(lmpq_numref(r), lmpq_denref(a), b);
    lmpz_init(product);
    (err = lmpz_mul_ui(product, lmpq_denref(a), b)) ||
    (err = lmpz_add(lmpq_numref(r), lmpq_numref(a), product));
    if (!err) err = lmpz_set(lmpq_denref(r), lmpq_denref(a));
    lmpz_clear(product);
    return err;
}
