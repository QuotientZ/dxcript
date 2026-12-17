# DXcript C/C++ Embedding Guide (`v0.5.0`)

DXcript builds a zero-dependency static library target (`dxc_lib`) with a pure C ABI exposed in `incl/dxc.h`.

## Building & Linking with CMake

```cmake
add_subdirectory(dxcript)
target_link_libraries(my_app PRIVATE dxc_lib)
target_include_directories(my_app PRIVATE dxcript/incl)
```

## Core API (`incl/dxc.h`)

* `dx_context* dx_create(void);` — allocates a new interpreter context.
* `void dx_destroy(dx_context* ctx);` — frees the context.
* `void dx_reset(dx_context* ctx);` — clears interpreter state for reuse.
* `int dx_eval(dx_context* ctx, const char* source, size_t length);` — evaluates inline DXcript source (returns `0` on success, non-zero on error). State persists across multiple `dx_eval` calls.
* `int dx_run_file(dx_context* ctx, const char* path);` — loads and runs a `.dx` file, setting its directory as the base path for `util [...]` imports.
* `int dx_has_error(const dx_context* ctx);` / `const char* dx_error(const dx_context* ctx);` — inspect the latest error string.
* `void dx_set_error(dx_context* ctx, const char* message);` — report an error from inside a native C callback.
* `int dx_register_fn(dx_context* ctx, const char* name, dx_native_fn fn, void* user_data);` — registers a native C function callable from DXcript.

## Minimal C Example

```c
#include "dxc.h"
#include <stdio.h>
#include <string.h>

static int host_add(dx_context* ctx, int argc, const dx_value* argv, dx_value* out, void* user_data) {
    (void)user_data;
    if (argc != 2 || argv[0].type != DX_VAL_INT || argv[1].type != DX_VAL_INT) {
        dx_set_error(ctx, "host_add expects two int arguments");
        return 1;
    }
    *out = dx_val_int(argv[0].as.i + argv[1].as.i);
    return 0;
}

int main(void) {
    dx_context* ctx = dx_create();
    dx_register_fn(ctx, "host_add", host_add, NULL);

    const char* src = "out(\"sum:\", host_add(19, 23));";
    if (dx_eval(ctx, src, strlen(src)) != 0) {
        fprintf(stderr, "DXcript error: %s\n", dx_error(ctx));
        dx_destroy(ctx);
        return 1;
    }

    dx_destroy(ctx);
    return 0;
}
```
