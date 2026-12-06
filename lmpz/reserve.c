#include "lmp.h"
#include "impl.h"
#include <stdlib.h>

int lmpz_reserve(lmpz_t z, size_t n) {
    if (unlikely(n > LMPN_MAX_LEN)) return LMP_EOVERFLOW;
    if (unlikely(lmpz_cap(z) < n)) {
        void *p = lmpz_cap(z) ? lmpn_realloc(lmpz_getptr(z), n) : lmpn_alloc(n);
        if (unlikely(!p)) return LMP_ENOMEM;
        z->limb = (uintptr_t)p;
        z->alloc = n;
    }
    return 0;
}