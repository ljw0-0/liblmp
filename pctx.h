#ifndef LIBPCTX_H
#define LIBPCTX_H
#include <stddef.h>

extern void *(*light_alloc)(size_t);
extern void *(*light_realloc)(void *, size_t);
extern void (*light_free)(void *);
extern void (*light_throw)(int, const char *, ...);

#endif /* LIBPCTX_H */
