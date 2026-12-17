# DXcript (`.dx`) — v0.1 Language & Syntax Reference

A lightweight, readable, zero-dependency scripting language designed to be simple to write and easy to embed in C/C++ hosts.

---

## 1. File & Comment Basics

* **File extension:** `.dx`
* **Comments:** Single-line only, starting with `@`. Everything after `@` on a line is ignored.
* **Statements:** End with `;`.
* **Blocks:** Enclosed in square brackets `[ ... ]`.
* **Strings:** Double-quoted `"..."` (supports escapes like `\"`, `\n`, `\\`).

```dx
@ This is a single-line comment.
```

---

## 2. Imports (`util`)

Imports are declared at the top of a file using the `util` block.

```dx
util [
    dxString
    dxIO
]
```

*(Compact single-line form `util [ dxString ]` is also valid.)*

---

## 3. Variables & Types

Current primitive types in v0.1:

* `str` — Text strings
* `int` — Integer numbers
* *(Internal runtime values also include `Bool` and `None`.)*

```dx
str greet;
greet = "Hello World!";

int count;
count = 4;
```

---

## 4. Output

Use the built-in `out(...)` function to print an `Int`, `Str`, or `Bool` followed by a newline.

```dx
out(greet);
out(42);
```

---

## 5. Loops (`loop`)

DXcript uses a single `loop` keyword with two forms in v0.1:

### Repeat N times

Runs the block a fixed number of times with no dummy counter variable.

```dx
loop 4 [
    out(greet);
]
```

### Inclusive Range (`to`)

Counts from `start` to `end` **inclusively**. Direction is automatic:

* If `start <= end`, it counts **up**.
* If `start > end`, it counts **down**.

```dx
loop x: 0 to 4 [
    out(x); @ Prints 0, 1, 2, 3, 4
]
```

---

## 6. Functions & Control Flow

### Functions (`func`)

Declared with `func`, typed parameters, and a `[ ... ]` body. Arguments are **passed by value** (modifying a parameter inside a function does not overwrite the caller's variable).

### Conditionals (`if` / `else`)

* `if` takes a parenthesized condition `( ... )` and a `[ ... ]` block.
* `else` can take either a `[ ... ]` block or a single statement (e.g., `else return a;`).

```dx
func xBob(str a) [
    if (a.contains("Hello ")) [
        a.strip("Hello ");
        return a;
    ] else return a;
]

out(xBob(greet)); @ Prints "World!" while `greet` remains "Hello World!"
```

---

## 7. Built-in String Methods

* `s.contains(sub)` — Returns `Bool` (`true` if `sub` is found in `s`).
* `s.strip(sub)` — Mutates the local string variable `s` in place by removing occurrences of `sub`.

---

## 8. Complete v0.1 Example (`hello.dx`)

```dx
@ Comment. This is a comment
@ Honestly no need for multiline comments, you can just do on new line.
@ Now for a file demonstrating how to say hello world in DXcript.

util [
    dxString
    dxIO
]

str greet;
greet = "Hello World!";

out(greet);

loop 4 [
    out(greet);
]

loop x: 0 to 4 [
    out(x);
]

func xBob(str a) [
    if (a.contains("Hello ")) [
        a.strip("Hello ");
        return a;
    ] else return a;
]

out(xBob(greet));
```

---

## 9. Compiler Architecture (v0.1)

Built in **C++20** with a **C-compatible public header** and **zero external dependencies**:

```text
script/
├── CMakeLists.txt
├── incl/
│   ├── dxc.h       @ Minimal C ABI (dx_create, dx_destroy, lex API)
│   ├── Token.h     @ TokenType enum + zero-copy Token struct
│   ├── Ast.h       @ AST node structs
│   └── Value.h     @ Runtime tagged value (Int, Str, Bool, None)
├── src/
│   ├── Lexer.h / Lexer.cpp
│   ├── Parser.h / Parser.cpp
│   ├── Interpreter.h / Interpreter.cpp
│   └── main.cpp
└── hello.dx
```

### Build & Run (Windows PowerShell)

```powershell
cmake -S . -B build
cmake --build build
.\build\Debug\dxc.exe hello.dx
```

---

## 10. Quick Notes for Future Versions

* **Keywords currently reserved:** `util`, `str`, `int`, `loop`, `to`, `func`, `if`, `else`, `return`
* **Next natural additions:** Function return type syntax, `by` step clause for `loop` ranges, `while`-style `loop condition [ ... ]`, arrays/lists, and replacing the tree-walk interpreter with a register-based bytecode VM.