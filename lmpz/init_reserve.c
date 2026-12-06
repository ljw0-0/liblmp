#include "lmp.h"
#include "impl.h"
#include <stdlib.h>

int lmpz_init_reserve(lmpz_t z, size_t n) {
    if (unlikely(n > LMPN_MAX_LEN)) return LMP_EOVERFLOW;
    if (likely(n)) {
        void *p = lmpn_alloc(n);
        if (unlikely(!p)) return LMP_ENOMEM;
        z->alloc = n;
        z->limb = (uintptr_t)p;
    } else lmpz_init(z);
    return 0;
}