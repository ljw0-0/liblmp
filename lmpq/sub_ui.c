#include "lmp.h"

int lmpq_sub_ui(lmpq_t r, const lmpq_t a, limb_t b) {
    return _lmpq_aors_ui(r, a, b, LMPZ_SIGN_BIT);
}
