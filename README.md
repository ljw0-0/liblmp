# liblmp
Multi‑Precision Computing

## Getting started

Include `lmp.h` and initialize an `lmpz_t` before using it:

```c
static void *my_malloc(size_t size) {
    void *ptr = malloc(size);
    if (!ptr) abort();
    return ptr;
}

static void *my_realloc(void *ptr, size_t size) {
    void *resized = realloc(ptr, size);
    if (!resized) abort();
    return resized;
}

static void my_free(void *ptr) {
    free(ptr);
}

static void my_throw(int code, const char *format, ...) {
    va_list args;
    fprintf(stderr, "liblmp error %d: ", code);
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
    abort();
}

/* Memory and error callbacks. The user must define these four symbols.
 * Contract:
 *   - light_malloc/realloc/free: allocation callbacks. They must not return NULL
 *     on failure; on failure they should call light_throw or abort/longjmp.
 *   - light_throw: called on library-detected errors (e.g. LMP_ENOMEM, LMP_EDIVZERO).
 *     It must not return to the caller.
 */

void *(*light_malloc)(size_t) = my_malloc;
void *(*light_realloc)(void *, size_t) = my_realloc;
void (*light_free)(void *) = my_free;
void (*light_throw)(int, const char *, ...) = my_throw;

int main(void) {
    lmpz_t value;
    lmpz_init_set_ui(value, 123);

    char *text = lmpz_get_str(NULL, 10, value);
    puts(text);
    light_free(text);
    lmpz_clear(value);
    return EXIT_SUCCESS;
}
```

This prints `123`. Allocators and error handler can be replaced with custom implementations.


## Install

Choose a library kind, build it, then install the library, public header, and
import metadata to a prefix of your choice:

```sh
xmake f -m release -k static
xmake
xmake install -o /path/to/lmp-prefix
```

Use `-k shared` instead to build a shared library. The prefix can be anywhere;
pass its actual path to each consuming project. The repository's `pctx.h` is
not included in the liblmp installation; keep it synchronized with the
corresponding header in the separate pctx project.

For an independent xmake project, set `LMP_PREFIX` to that prefix and add the
library to the application target:

```lua
local lmp_prefix = os.getenv("LMP_PREFIX")
assert(lmp_prefix, "Set LMP_PREFIX to the liblmp install prefix")

target("app")
    set_kind("binary")
    add_files("src/*.c")
    add_includedirs(path.join(lmp_prefix, "include"))
    add_includedirs("/path/to/pctx/include")
    add_linkdirs(path.join(lmp_prefix, "lib"))
    add_links("lmp")
    if not is_plat("windows") then
        add_syslinks("m")
    end
```

Build with `LMP_PREFIX=/path/to/lmp-prefix xmake`. Provide the include
directory containing a compatible `pctx.h` from the pctx project. Installation
also generates CMake and pkg-config import metadata. With a shared build, ensure
the runtime loader can find the installed library (for example, set
`LD_LIBRARY_PATH` on Linux).

## Create an xmake package

Build and package the library to create a local xmake package repository:

```sh
xmake f -m release -k static
xmake package -o /path/to/lmp-package
```

In the consuming project's `xmake.lua`, add the package output directory as a
repository and declare the dependency:

```lua
add_repositories("lmp-local /path/to/lmp-package")
add_requires("lmp")

target("app")
    set_kind("binary")
    add_files("src/*.c")
    add_packages("lmp")
    if not is_plat("windows") then
        add_syslinks("m")
    end
```

Replace `/path/to/lmp-package` with the directory passed to `xmake package -o`.
The generated package matches the platform, architecture, build mode, and
library kind used to create it; create a matching package for each combination
you need.
