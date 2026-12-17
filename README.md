# DXcript (`.dx`)

A zero-dependency, lightweight scripting language implemented in C/C++20 with a CMake build and a synced C ABI lexer header (`incl/dxc.h`).

> **Status:** Early prototype (`v0.4.0`). Currently runs via a tree-walk interpreter with runtime module imports.

## Features (v0.4.0)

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
  * Conditionals: `if (...) [ ... ] else [ ... ]`
* **Functions:** Pass-by-value parameters, recursion, `return expr;`, and bare `return;` for void early exits.
* **Built-ins & String Methods:**
  * `out(x)` — prints `int`, `str`, or `bool` with a trailing newline
  * `str(x)` — converts `int`, `bool`, or `str` to `str`
  * `int(x)` — parses `str` to `int` (or returns `int` as-is) with `line:col` runtime errors on invalid input
  * `.len()` — returns string length as `int`
  * `.contains(str)` — returns `bool`
  * `.strip(str)` — returns a new string with all occurrences removed (non-mutating)
* **Comments:** Single-line comments start with `@`

## Quick Example

```dx
@ DXcript v0.4.0 sample
util [ math_utils ]

func log_until_limit(int limit) [
    int i = 0;
    while (i < limit) [
        i = i + 1;
        if (i == 4) [
            return;
        ]
        out("square(" + str(i) + ") = " + str(square(i)));
    ]
]

log_until_limit(10);
out("DXcript".len());
```

## Build from Source

Requires CMake and a C++20 compiler (tested on Windows with MSVC).

```powershell
cmake -B build -S .
cmake --build build --config Release
```

## Usage

Run any `.dx` script with `dxc`:

```powershell
.\build\Release\dxc.exe tests\v04_features.dx
```

## Testing

```powershell
.\build\Release\dxc.exe tests\v02_check.dx
.\build\Release\dxc.exe tests\stress.dx
.\build\Release\dxc.exe tests\v03_check.dx
.\build\Release\dxc.exe tests\v03_features.dx
.\build\Release\dxc.exe tests\v04_features.dx
```

## Roadmap

* Interactive I/O & RNG built-ins (`in()`, `rand(min, max)`)
* Arrays / lists and string indexing
* Embeddable C/C++20 eval API in `incl/dxc.h`
