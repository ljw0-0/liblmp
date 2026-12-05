#include "lmp.h"

int lmpq_sub_si(lmpq_t r, const lmpq_t a, slimb_t b) {
    return b < 0 ? _lmpq_aors_ui(r, a, -(limb_t)b, 0) : _lmpq_aors_ui(r, a, (limb_t)b, LMPZ_SIGN_BIT);
}
