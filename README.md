# DXcript (`.dx`)

A zero-dependency, lightweight scripting language implemented in C/C++20 with a CMake build and a synced C ABI lexer header (`incl/dxc.h`).

> **Status:** Early prototype (`v0.3.0`). Currently runs via a tree-walk interpreter. The language surface is actively evolving, and `util [...]` imports are parsed but not yet resolved at runtime.

## Features (v0.3.0)

* **Types & Literals:** `int`, `str`, and `bool` (`true` / `false`). Variable declarations support optional initialization (`int x = 10;`).
* **Operators:**
  * Arithmetic: `+`, `-`, `*`, `/`, `%`, unary `-`
  * String concatenation: `+`
  * Comparisons: `==`, `!=`, `<`, `<=`, `>`, `>=`
  * Short-circuit logical: `&&`, `||`, `!`
  * Grouping parentheses: `(...)`
* **Control Flow:**
  * Repeat loops: `loop 5 [ ... ]`
  * Inclusive range loops (upward or downward): `loop i: 1 to 10 [ ... ]`
  * Loop control: `break;` and `continue;`
  * Conditionals: `if (...) [ ... ] else [ ... ]`
* **Functions:** Pass-by-value parameters, recursion, and `return expr;`
* **Built-ins & String Methods:**
  * `out(x)` — prints `int`, `str`, or `bool` with a trailing newline
  * `str(x)` — converts `int`, `bool`, or `str` to `str`
  * `int(x)` — parses `str` to `int` (or returns `int` as-is) with `line:col` runtime errors on invalid input
  * `.contains(str)` — returns `bool`
  * `.strip(str)` — returns a new string with all occurrences removed (non-mutating)
* **Comments:** Single-line comments start with `@`

## Quick Example

```dx
@ DXcript v0.3.0 sample
func is_even(int n) [
    return n % 2 == 0;
]

loop i: 1 to 6 [
    if (i == 5) [
        break;
    ]
    bool even = is_even(i);
    if (!even) [
        continue;
    ]
    out("even: " + str(i));
]
