#include "lmp.h"
#include <stdlib.h>

void lmpz_clear(lmpz_t z, const pctx_t *pctx) {
    if (lmpz_cap(z)) pctx->free(lmpz_getptr(z));
}