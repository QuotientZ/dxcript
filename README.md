## DXcript

DXcript (`.dx`) is a small, zero-dependency scripting language written in C++20 with a C-compatible public header (`incl/dxc.h`). The goal is a readable, lightweight language that can be embedded directly into C and C++ projects (like game engines or small tools) without pulling in heavy runtimes or external dependencies.

### Current Status: v0.1 (Early Prototype)
Right now, DXcript is an **early proof of concept** that can lex, parse, and execute simple scripts like `hello.dx` using a tree-walk interpreter. It is not production-ready and is missing core language features you'd expect in a mature scripting language (math/comparison expressions, real module loading, arrays, and structs).

### Design Choices
- **Syntax:** Java-style brackets/braces for blocks, `@` for single-line comments, explicit `str`/`int` declarations, `loop N` repeat loops, and inclusive `loop x: start to end` range loops.
- **Semantics:** Pass-by-value arguments across function boundaries.
- **Architecture:** Zero external dependencies, built with a minimal CMake setup.

### Roadmap
- Expressions, arithmetic, and comparison operators
- Real `util` file imports
- Arrays and structs
- Transitioning from the tree-walk interpreter to a compact bytecode VM
