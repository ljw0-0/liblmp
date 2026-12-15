#ifndef LIBPCTX_H
#define LIBPCTX_H
#include <stddef.h>

typedef struct {
    void *(*alloc)(size_t);
    void *(*realloc)(void *, size_t);
    void (*free)(void *);
#ifdef __cplusplus
    void (*throw_)(int, const char *, ...);
#else
    void (*throw)(int, const char *, ...);
#endif
} pctx_t;

#endif /* LIBPCTX_H */
