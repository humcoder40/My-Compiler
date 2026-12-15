# Citu Compiler

This is our Compiler Construction project. We made a small language called **Citu** (C-like, but with Urdu-style keywords) and built a full compiler for it — from source code all the way to a working `.exe`.

---

## What is Citu?

Citu looks like C, but the keywords are renamed. Examples:

| Citu | Meaning |
|------|---------|
| `khali` | void |
| `asal` | main (function name) |
| `agar` / `warna` | if / else |
| `jabtak` | while |
| `dikhao` / `poocho` | print / input |
| `medalo` | assign (`=`) |
| `shro` / `khatam` | `{` / `}` |
| `dhancha` | struct |
| `nikal` | break |

Tiny example:

```citu
khali asal() shro
    int a;
    int b;
    int jama;
    dikhao("Enter first number: ");
    poocho(a);
    dikhao("Enter second number: ");
    poocho(b);
    jama medalo a + b;
    dikhao("Total sum is: ", jama);
khatam
```

More copy-paste samples are in `sample_codes.txt`.

---

## Compiler pipeline

We split the compiler into phases (each phase is basically one `.cpp` file):

```
sample_input.citu
       |
       v
   lexer.cpp      -->  tokens.txt
       |
       v
   parser.cpp     -->  tree.json
       |
       v
   semantic.cpp   -->  symbols.txt + semantic report
       |
       v
   codegen.cpp    -->  ir.txt          (TAC / quads)
       |
       v
   optimize.cpp   -->  ir_opt.txt      (constant folding, DCE, peeps)
       |
       v
   exe_gen.cpp    -->  out.c  -->  g++  -->  program.exe
```

### What each phase does (short)

1. **Lex** — cut the source into tokens  
2. **Parse** — check structure, build AST  
3. **Semantic** — symbol table + type/scope checks  
4. **Code Gen** — make intermediate code (IR / TAC)  
5. **Optimize** — clean IR (folding, dead temps, small peeps) without changing meaning  
6. **Exe Gen + Linker** — turn IR into C (`out.c`), then link with `g++` into `program.exe`

There is also `citu.cpp` — a small terminal menu that runs the whole pipeline for you.

---

## Requirements

- Windows  
- `g++` (MinGW / WinLibs) on PATH, **or** the WinLibs path we used in `exe_gen.cpp` / `citu.cpp`  
- For the UI only: Python 3 (tkinter is usually included)

---

## How to build the tools

Open a terminal in this project folder and compile each stage (or use option 4 in `citu.exe`):

```bat
g++ -o lexer.exe lexer.cpp
g++ -o parser.exe parser.cpp
g++ -o semantic.exe semantic.cpp
g++ -o codegen.exe codegen.cpp
g++ -o optimize.exe optimize.cpp
g++ -o exe_gen.exe exe_gen.cpp
g++ -o citu.exe citu.cpp
```

`*.exe` files are gitignored — you build them locally.

---

## How to run (easiest ways)

### Option A — Terminal menu (`citu.exe`)

1. Build `citu.exe` (see above), or double-click `run_citu.bat`  
2. Menu:

```
1) Compile sample_input.citu (full pipeline)
2) Compile another .citu file
3) Run program.exe
4) Rebuild all compiler tools
5) Show current sample_input.citu
0) Exit
```

3. Press `1` to compile the current sample  
4. Press `3` to run the generated program (type numbers if it asks)

### Option B — Step by step (manual)

Put your code in `sample_input.citu`, then run in order:

```bat
lexer.exe
parser.exe
semantic.exe
codegen.exe
optimize.exe
exe_gen.exe
program.exe
```

### Option C — GUI (`ui.py`)

```bat
python ui.py
```

or double-click `run_ui.bat`.

- Paste Citu code in the top box  
- Put `poocho` inputs in the input box (one value per line)  
- Hit **Run**  
- Output shows at the bottom  

---

## Important files

### Source (the actual compiler)

| File | Role |
|------|------|
| `lexer.cpp` | Lexical analysis |
| `parser.cpp` | Syntax / AST |
| `semantic.cpp` | Semantic checks |
| `codegen.cpp` | IR generation |
| `optimize.cpp` | IR optimizations |
| `exe_gen.cpp` | Exe gen + link |
| `citu.cpp` | Terminal driver / menu |

### Helpers / demos

| File | Role |
|------|------|
| `sample_input.citu` | Default program the tools read |
| `sample_codes.txt` | Extra sample programs for demos |
| `ui.py` | Simple GUI runner |
| `run_citu.bat` / `run_ui.bat` | Double-click launchers |

### Generated outputs (not important to commit)

`tokens.txt`, `tree.json`, `symbols.txt`, `ir.txt`, `ir_opt.txt`, `out.c`, `program.exe`, etc.  
These get recreated when you run the pipeline. They are in `.gitignore`.

---

## Optimizations we did

In `optimize.cpp` (on IR):

- **Constant folding** — e.g. `10 + 20` becomes `30` at compile time  
- **Dead code / dead temp removal** — drop unused results  
- Small peeps like `x+0`, `x*1`, useless copies  

Viva line: *same program behavior, better / smaller IR*.

---

## Quick demo tip (viva / class)

1. Open `sample_codes.txt`, copy Sample 1 into `sample_input.citu` (or the UI)  
2. Run full pipeline (`citu.exe` → option 1, or UI Run)  
3. Show `tokens.txt` → `ir.txt` → `ir_opt.txt` → `program.exe`  
4. Run with inputs `10` and `20` → should print total `30`

---

## Notes

- `Plan/` is for our internal planning and is gitignored  
- Submission language doc is under `Documents/`  
- This is a student project style codebase (separate `.cpp` tools per phase), not a fancy multi-folder framework  

If something fails with “g++ not found”, install MinGW/WinLibs or fix PATH, then rebuild.
