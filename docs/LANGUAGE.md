# DXcript Language Reference (`v0.5.0`)

## Comments

Single-line comments start with `@` and run to the end of the line:

```dx
@ This is a comment
int x = 42; @ Inline comment
```

## Types & Variables

DXcript is statically typed with three primitive types:

| Type | Default Value | Example |
| --- | --- | --- |
| `int` | `0` | `int count = 10;` |
| `str` | `""` | `str name = "DXcript";` |
| `bool` | `false` | `bool ok = true;` |

Initializers are optional:

```dx
int a;
a = 5;
str s = "hello";
bool flag = !false;
```

## Operators

| Precedence (low to high) | Operators | Notes |
| --- | --- | --- |
| Logical OR | `||` | Short-circuit, `bool` operands |
| Logical AND | `&&` | Short-circuit, `bool` operands |
| Equality | `==`, `!=` | Same-type operands |
| Comparison | `<`, `<=`, `>`, `>=` | `int` operands |
| Additive | `+`, `-` | `int` arithmetic; `+` also concatenates `str` |
| Multiplicative | `*`, `/`, `%` | `int` operands |
| Unary | `!`, `-` | `!` requires `bool`, `-` requires `int` |

## Control Flow

### Conditionals

```dx
if (x < 0) [
    out("neg");
] else if (x == 0) [
    out("zero");
] else [
    out("pos");
]
```

### Loops

* **Repeat loop:** `loop 5 [ ... ]`
* **Inclusive range loop** (automatically steps `+1` or `-1`): `loop i: 1 to 10 [ ... ]` and `loop i: 5 to 1 [ ... ]`
* **While loop:** `while (cond) [ ... ]`
* **Loop control:** `break;` exits the innermost loop; `continue;` skips to the next iteration.

## Functions

Parameters are passed by value. Recursion is supported up to the interpreter call-depth limit.

```dx
func add(int a, int b) [
    return a + b;
]

func log_pos(int n) [
    if (n <= 0) [
        return;
    ]
    out(n);
]
```

## Modules (`util`)

Import other `.dx` files relative to the current script's directory:

```dx
util [ math_utils ]
```

Duplicate and circular imports are automatically skipped using canonical path tracking.

## Built-ins & String Methods

* `out(a, b, ...)` — evaluates all arguments first, then prints them space-separated followed by a newline.
* `str(x)` — converts `int`, `bool`, or `str` to `str`.
* `int(x)` — parses `str` to `int`, or returns an `int` unchanged. Reports a `line:col` runtime error on invalid/overflowing input.
* `s.len()` — returns string length as `int`.
* `s.contains(sub)` — returns `bool`.
* `s.strip(sub)` — returns a new `str` with all occurrences of `sub` removed (non-mutating).
* `s.upper()` / `s.lower()` — returns a new ASCII upper/lower-cased `str` (non-mutating).
