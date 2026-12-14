#include "lmp.h"
#include "impl.h"
#include <string.h>

char *_lmpq_get_str(char *str, int base, const lmpz_t p, const lmpz_t q, const pctx_t *pctx) {
    int is_alloc;
    char *tmp;
    if (!str) {
        str = pctx->alloc(lmpz_sizeinbase(p, base) + lmpz_sizeinbase(q, base) + 3);
        is_alloc = 1;
    } else is_alloc = 0;
    if (unlikely(!lmpz_get_str(str, base, p, pctx))) {
        cleanup:
        if (is_alloc) pctx->free(str);
        return NULL;
    }
    tmp = str + strlen(str);
    *tmp = '/';
    if (unlikely(!lmpz_get_str(tmp+1, base, q, pctx))) goto cleanup;
    return str;
}