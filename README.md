# Citu Compiler

A **Compiler Construction** course project: we designed a small language (**Citu**) and built a full compiler for it — from source text all the way to a Windows `.exe`.

If you are new here, read this top to bottom. It is meant to teach you what we built and how the pieces fit.

---

## What is Citu?

Citu is basically **C with Urdu-style keywords**. Same ideas (variables, if, loops, print, input), different words.

| Citu | Meaning |
|------|---------|
| `agar` / `warna` | if / else |
| `jabtak` | while |
| `dohrao` | for |
| `dikhao` | print |
| `poocho` | input |
| `medalo` | assignment (`=`) |
| `shro` / `khatam` | block start / end (`{` / `}`) |
| `khali asal()` | like `void main()` |
| `nikal` / `jari` / `wapis` | break / continue / return |
| `dhancha` | struct |

### Example

```citu
khali asal() shro
    int qeemat1;
    int qeemat2;
    int jama;

    dikhao("Enter first number: ");
    poocho(qeemat1);

    dikhao("Enter second number: ");
    poocho(qeemat2);

    jama medalo qeemat1 + qeemat2;
    dikhao("Total sum is: ", jama);
khatam
```

This asks for two numbers, adds them, and prints the sum. More demos live in `samples/sample_codes.txt`.

---

## Folder layout (how the repo is organized)

```
Project/
  src/          compiler source code (one .cpp per phase + menu driver)
  samples/      .citu programs you compile
  build/        generated tools, IR files, assembly, program.exe
  Documents/    report / slides (course docs)
  ui.py         optional GUI
  run_citu.bat  open the terminal menu
  run_ui.bat    open the GUI
  README.md     this file
```

Think of it like a normal app: **code in `src/`**, **inputs in `samples/`**, **outputs in `build/`**.

---

## How a compiler works (our pipeline)

A compiler does not do everything in one step. Ours is a **pipeline**: each phase reads the previous phase’s file and writes the next.

```
samples/*.citu
    → 1. Lexer      →  build/tokens.txt
    → 2. Parser     →  build/tree.json
    → 3. Semantic   →  build/symbols.txt (+ errors/report)
    → 4. CodeGen    →  build/ir.txt          (three-address IR)
    → 5. Optimize   →  build/ir_opt.txt
    → 6. Exe Gen    →  build/out.s           (x86-64 assembly)
                    →  build/program.exe     (runnable)
```

**Important idea:** we generate **assembly** ourselves from optimized IR (native-style backend). We do **not** transpile the program to C. `gcc` only assembles and links `out.s`. (I/O still uses `printf` / `scanf` from the C library.)

---

## What each phase does

### 1. Lexer — `src/lexer.cpp`
Reads characters from `samples/sample_input.citu` and cuts them into **tokens** (keywords, names, numbers, operators).

Output: `build/tokens.txt`  
Example line: `<2, KEYWORD_INT, int>`

### 2. Parser — `src/parser.cpp`
Checks that tokens follow our **grammar**. Builds an **AST** (tree of the program) using **recursive descent** (one function ≈ one grammar rule).

Output: `build/tree.json`

### 3. Semantic — `src/semantic.cpp`
Checks **meaning**: declared? declared twice? wrong types? Builds a **symbol table**.

Outputs: `build/symbols.txt`, `build/semantic_errors.txt`, `build/semantic_report.txt`

### 4. Code generation — `src/codegen.cpp`
Turns the program into **three-address code (TAC / quads)** — simple IR like `(+, a, b, t1)`. Not CPU assembly yet.

Output: `build/ir.txt`

### 5. Optimizer — `src/optimize.cpp`
Cleans IR without changing meaning:
- constant folding (`2+3` → `5`)
- algebraic simplify (`x+0` → `x`)
- copy peephole
- dead temp removal

Output: `build/ir_opt.txt`

### 6. Exe gen — `src/exe_gen.cpp`
Lowers IR to **x86-64 assembly** (`build/out.s`), then runs `gcc` to assemble + link → `build/program.exe`.

### Driver — `src/citu.cpp`
Not a language phase. It is the **menu**: build tools, run the pipeline, run the program. What you see when you open `run_citu.bat`.

---

## What you need installed

- Windows  
- `g++` / `gcc` (MinGW or WinLibs)  
- Python 3 — only if you want the GUI  

If `g++` is missing, install WinLibs/MinGW and put its `bin` folder on PATH.

---

## How to build (first time)

From the project root:

```bat
mkdir build
g++ -o build\lexer.exe    src\lexer.cpp
g++ -o build\parser.exe   src\parser.cpp
g++ -o build\semantic.exe src\semantic.cpp
g++ -o build\codegen.exe  src\codegen.cpp
g++ -o build\optimize.exe src\optimize.cpp
g++ -o build\exe_gen.exe  src\exe_gen.cpp
g++ -o build\citu.exe     src\citu.cpp
```

Or double-click `run_citu.bat` and choose **4) Rebuild all compiler tools**.

Everything under `build/` is gitignored — each person builds on their own PC.

---

## How to run

### Easiest — terminal menu

1. Double-click `run_citu.bat`  
2. Menu options:

| Choice | What it does |
|--------|----------------|
| **1** | Compile `samples/sample_input.citu` (full pipeline) |
| **2** | Compile another `.citu` file (asks for a path) |
| **3** | Run `build/program.exe` |
| **4** | Rebuild all compiler tools from `src/` |
| **5** | Show the current sample source |
| **0** | Exit |

Normal demo: **1** → wait → **3** → type `10` then `20` → see the sum.

### Manual — one phase at a time (good for viva)

```bat
build\lexer.exe
build\parser.exe
build\semantic.exe
build\codegen.exe
build\optimize.exe
build\exe_gen.exe
build\program.exe
```

After each step, open the matching file in `build/` and show what that phase produced.

### GUI

```bat
python ui.py
```

or `run_ui.bat` → paste code → put `poocho` inputs (one per line) → **Run**.

---

## Project files cheat-sheet

### Source (`src/`)

| File | Role |
|------|------|
| `lexer.cpp` | characters → tokens |
| `parser.cpp` | tokens → AST (`tree.json`) |
| `semantic.cpp` | symbol table + checks |
| `codegen.cpp` | tokens → TAC IR |
| `optimize.cpp` | IR → cleaner IR |
| `exe_gen.cpp` | IR → assembly → `.exe` |
| `citu.cpp` | menu / pipeline driver |

### Samples (`samples/`)

| File | Role |
|------|------|
| `sample_input.citu` | default program the lexer reads |
| `sample_codes.txt` | extra programs for demos |

### Generated (`build/`) — do not hand-edit

| File | Produced by |
|------|-------------|
| `tokens.txt` | lexer |
| `tree.json` | parser |
| `symbols.txt` (+ error/report) | semantic |
| `ir.txt` | codegen |
| `ir_opt.txt` | optimize |
| `out.s` | exe_gen (assembly) |
| `program.exe` | final runnable program |
| `*.exe` tools | compiled from `src/` |

---

## Good viva / class demo

1. Open `samples/sample_codes.txt`, copy a simple program into `samples/sample_input.citu` (or use the UI).  
2. Run `run_citu.bat` → option **1**.  
3. Show:
   - `build/tokens.txt` — lexer worked  
   - `build/tree.json` — parser worked  
   - `build/ir.txt` — codegen worked  
   - `build/ir_opt.txt` — optimizer worked  
   - `build/out.s` — we emit assembly ourselves  
4. Run option **3** (or `build\program.exe`) with inputs `10` and `20`.  
5. Expect something like: **Total sum is: 30**

**If asked “what is optimization?”**  
We improve IR (smaller / cheaper instructions) but the program still does the same thing.

**If asked “why assembly not C?”**  
A native-style compiler lowers IR to assembly. We own that step; `gcc` only assembles and links.

---

## Common problems

| Problem | Fix |
|---------|-----|
| `g++` not found | Install MinGW/WinLibs, fix PATH, rebuild (menu option 4) |
| `build/program.exe` missing | Finish the pipeline (menu option 1) first |
| Semantic errors | Fix undeclared vars / bad types in the `.citu` source |
| `'build' is not recognized` | Use an up-to-date `build\citu.exe` (rebuild with option 4); paths must use `\` under Windows `cmd` |
| UI runs but empty output | Click **Run**; tools must exist under `build/` |

---

## Design choices (short)

- **One `.cpp` per phase** — easy to explain in viva  
- **Files between phases** — you can open each output and show progress  
- **Recursive-descent parser** — hand-written, one function per rule  
- **TAC IR** — simple quads before assembly  
- **Student-scale** — not an industrial compiler, but end-to-end and real  

That’s the whole project in one place. Start at `samples/`, follow the pipeline into `build/`, and open `src/` when you want to see how each phase is implemented.
