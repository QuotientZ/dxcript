# DXcript (`.dx`)

A zero-dependency, lightweight scripting language implemented in C/C++20 with a CMake build, static library (`dxc_lib`), and an embeddable C ABI (`incl/dxc.h`).

> **Status:** Early prototype (`v0.5.0`). Runs via a tree-walk interpreter with runtime module imports and a C embedding API.

## Features (v0.5.0)

* **Types & Literals:** `int`, `str`, and `bool` (`true` / `false`). Variable declarations support optional initialization (`int x = 10;`).
* **Modules:** Runtime `util [ mod1 mod2 ]` imports relative to the current script directory, with circular and duplicate import deduplication.
* **Operators:**
  * Arithmetic: `+`, `-`, `*`, `/`, `%`, unary `-`
  * String concatenation: `+`
  * Comparisons: `==`, `!=`, `<`, `<=`, `>`, `>=`
  * Short-circuit logical: `&&`, `||`, `!`
  * Grouping parentheses: `(...)`
* **Control Flow:**
  * Repeat loops: `loop 5 [ ... ]`
  * Inclusive range loops (upward or downward): `loop i: 1 to 10 [ ... ]`
  * Conditional loops: `while (cond) [ ... ]`
  * Loop control: `break;` and `continue;`
  * Conditionals: `if (...) [ ... ] else if (...) [ ... ] else [ ... ]`
* **Functions:** Pass-by-value parameters, recursion, `return expr;`, and bare `return;` for void early exits.
* **Built-ins & String Methods:**
  * `out(a, b, ...)` — prints one or more values separated by spaces with a trailing newline
  * `str(x)` — converts `int`, `bool`, or `str` to `str`
  * `int(x)` — parses `str` to `int` (or returns `int` as-is) with `line:col` runtime errors on invalid input
  * `.len()` — returns string length as `int`
  * `.contains(str)` — returns `bool`
  * `.strip(str)` — returns a new string with all occurrences removed (non-mutating)
  * `.upper()` / `.lower()` — ASCII-safe pure case conversion
* **Embeddable C ABI:** Static library `dxc_lib` and header `incl/dxc.h` exposing `dx_eval`, `dx_run_file`, `dx_register_fn`, `dx_reset`, and `dx_lex_*`.
* **Comments:** Single-line comments start with `@`

## Quick Example

```dx
@ DXcript v0.5.0 sample
util [ math_utils ]

func log_until_limit(int limit) [
    int i = 0;
    while (i < limit) [
        i = i + 1;
        if (i == 4) [
            return;
        ] else if (i == 2) [
            out("two!", str(i));
        ] else [
            out("square:", square(i));
        ]
    ]
]

log_until_limit(10);
out("DXcript".upper(), "DXcript".len());
```

## Build from Source

Requires CMake and a C/C++20 compiler (tested on Windows with MSVC).

```powershell
cmake -B build -S .
cmake --build build --config Release
```

## Usage

Run any `.dx` script with `dxc`:

```powershell
.\build\Release\dxc.exe tests\v05_features.dx
```

## Testing

```powershell
.\build\Release\dxc.exe tests\v02_check.dx
.\build\Release\dxc.exe tests\stress.dx
.\build\Release\dxc.exe tests\v03_check.dx
.\build\Release\dxc.exe tests\v03_features.dx
.\build\Release\dxc.exe tests\v04_features.dx
.\build\Release\dxc.exe tests\v05_features.dx
.\build\Release\dxc_embed_test.exe
```

## Documentation

* [Language Reference](docs/LANGUAGE.md)
* [C/C++ Embedding Guide](docs/EMBEDDING.md)
