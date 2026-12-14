#include "lmp.h"
#include "impl.h"
#include <string.h>
#include <stdlib.h>

void _lmpq_set_str(lmpz_t p, lmpz_t q, const char *str, int base, const pctx_t *pctx) {
    char *tmp, *pos=strchr(str, '/');
    if (!pos) {
        lmpz_set_str(p, str, base, pctx);
        lmpz_one(q);
        return;
    }
    tmp = pctx->alloc(pos-str+1);
    memcpy(tmp, str, pos-str);
    tmp[pos-str] = '\0';
    lmpz_set_str(p, tmp, base, pctx);
    pctx->free(tmp);
    lmpz_set_str(q, pos+1, base, pctx);
}