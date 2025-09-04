# TinyC (toy compiler in C)

A tiny educational compiler written in C. It **parses a small language** and **emits bytecode** for a simple stack-based VM implemented in C.

## Language features
- `let` declarations and assignments: `let x = 3; x = x + 2;`
- integer expressions with `+ - * / %` and parentheses
- comparisons: `== != < <= > >=` (truthy = 1, falsy = 0)
- unary operators: `-` and `!`
- `print(expr);`
- `if (cond) { ... } else { ... }`
- `while (cond) { ... }`

## Example
```tiny
let n = 10;
let a = 0;
let b = 1;
let i = 0;
while (i < n) {
  print(a);
  let t = a + b;
  a = b;
  b = t;
  i = i + 1;
}
```

## Build
Requirements: a C compiler (clang or gcc) and `make`.

```bash
make
# binary at ./bin/tinyc
```

If you don't have `make`, you can do:
```bash
cc -std=c11 -O2 -Wall -Wextra -Isrc   src/main.c src/lexer.c src/parser.c src/vm.c src/util.c -o bin/tinyc
```

## Usage
Compile+run from source:
```bash
./bin/tinyc run examples/hello.tiny
```

Emit bytecode:
```bash
./bin/tinyc build examples/hello.tiny -o hello.tbc
```

Execute bytecode:
```bash
./bin/tinyc exec hello.tbc
```

## Project layout
```
tinyc-compiler/
  src/           # C sources
  examples/      # sample programs
  bin/           # binaries (gitignored)
  build/         # objects (gitignored)
  LICENSE
  Makefile
  .gitignore
  README.md
```

## Git quick start
```bash
cd tinyc-compiler
git init
git add .
git commit -m "Initial commit: TinyC toy compiler"
# then create a repo on GitHub and run:
git remote add origin https://github.com/<you>/tinyc-compiler.git
git branch -M main
git push -u origin main
```

---

**Educational license:** MIT. Not intended for production use.
