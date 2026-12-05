#include "lmp.h"

int lmpq_add_ui(lmpq_t r, const lmpq_t a, limb_t b) {
    return _lmpq_aors_ui(r, a, b, 0);
}
