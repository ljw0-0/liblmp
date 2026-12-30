# liblmp
Multi‑Precision Computing

## Getting started

Include `lmp.h`. `liblmp` does not define the four global function pointers
`light_malloc`, `light_realloc`, `light_free`, and `light_throw`; the host
program must define them before using any allocation-using API. The allocation
callbacks must not return `NULL` on failure; their failure behavior is up to the
implementation (`abort`, `longjmp`, `exit`, etc.). Library-detected errors are
reported through `light_throw`.

```c
#include <lmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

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

int main(void) {
    light_malloc = my_malloc;
    light_realloc = my_realloc;
    light_free = my_free;
    light_throw = my_throw;

    lmpz_t value;
    lmpz_init_set_ui(value, 123);

    char *text = lmpz_get_str(NULL, 10, value);
    puts(text);
    light_free(text);
    lmpz_clear(value);
    return EXIT_SUCCESS;
}
```

This prints `123`. Allocation goes through `light_malloc`,
`light_realloc`, and `light_free`. A string returned by
`lmpz_get_str(NULL, ...)` is allocated by `light_malloc` and must be released
with `light_free`. Clear each initialized value with `lmpz_clear`.

For a shared build, the executable must export the four symbols (for example
with `-rdynamic` on Linux) or the loader will report undefined symbols. A
static build resolves them at link time.

## Install

Choose a library kind, build it, then install the library, public header, and
import metadata to a prefix of your choice:

```sh
xmake f -m release -k static
xmake
xmake install -o /path/to/lmp-prefix
```

Use `-k shared` instead to build a shared library. The prefix can be anywhere;
pass its actual path to each consuming project.

For an independent xmake project, set `LMP_PREFIX` to that prefix and add the
library to the application target:

```lua
local lmp_prefix = os.getenv("LMP_PREFIX")
assert(lmp_prefix, "Set LMP_PREFIX to the liblmp install prefix")

target("app")
    set_kind("binary")
    add_files("src/*.c")
    add_includedirs(path.join(lmp_prefix, "include"))
    add_linkdirs(path.join(lmp_prefix, "lib"))
    add_links("lmp")
    if not is_plat("windows") then
        add_syslinks("m")
    end
```

Build with `LMP_PREFIX=/path/to/lmp-prefix xmake`. Installation also generates
CMake and pkg-config import metadata. With a shared build, ensure the runtime
loader can find the installed library (for example, set `LD_LIBRARY_PATH` on
Linux).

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