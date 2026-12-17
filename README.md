# Citu Compiler

This repo is our **Compiler Construction** project.

We invented a small language called **Citu**, then built a compiler that can:

1. read a Citu program  
2. check it  
3. turn it into intermediate code  
4. optimize that code a bit  
5. finally make a real Windows program (`.exe`) you can run  

So yeah — it’s a full mini compiler, not just a lexer demo.

---

## What is Citu? (super simple)

Citu is basically **C with different keyword names**.

Instead of normal English keywords, we use Urdu-style words:

- `agar` = if  
- `warna` = else  
- `jabtak` = while  
- `dikhao` = print / show something  
- `poocho` = ask for input  
- `medalo` = put value into a variable (`=`)  
- `shro` / `khatam` = start / end of a block (`{` / `}`)  
- `khali asal()` = like `void main()`  

### Example program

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

What this does:

- asks for two numbers  
- adds them  
- prints the sum  

If you want more examples to copy-paste for demos, open `samples/sample_codes.txt`.

---

## Folder layout

```
Project/
  src/          ← all compiler source (.cpp)
  samples/      ← .citu programs + sample_codes.txt
  build/        ← tools (.exe), program.exe, phase outputs
  Documents/    ← report / slides helpers
  ui.py
  run_citu.bat
  run_ui.bat
  README.md
```

---

## How the compiler works (big picture)

A compiler doesn’t do everything in one giant step.  
We broke ours into **phases**. Each phase has its own `.cpp` file under `src/`.

Think of it like a factory line:

```
Your Citu code (.citu)
        |
        |  1) Lexer     -> breaks code into tokens
        |  2) Parser    -> checks structure, makes a tree
        |  3) Semantic  -> checks meaning (types, declarations)
        |  4) CodeGen   -> makes intermediate code (IR)
        |  5) Optimize  -> cleans IR (faster/smaller, same meaning)
        |  6) Exe Gen   -> IR to assembly (.s), then assemble+link to .exe
        v
   build/program.exe  (you can run this)
```

### What each phase means in plain English

**1. Lexer (`src/lexer.cpp`)**  
Reads the file letter by letter and cuts it into “words” (tokens).  
Example outputs go into `build/tokens.txt`.

**2. Parser (`src/parser.cpp`)**  
Checks if those tokens form valid program structure.  
Builds a tree of the program (`build/tree.json`).

**3. Semantic analyzer (`src/semantic.cpp`)**  
Asks: does this program make sense?  
- Is this variable declared?  
- Did we declare it twice?  
- Are types okay?  
Writes symbol info / errors under `build/`.

**4. Code generator (`src/codegen.cpp`)**  
Turns the program into simple intermediate instructions (TAC / quads).  
This is not final machine code yet. Output: `build/ir.txt`.

**5. Optimizer (`src/optimize.cpp`)**  
Improves that IR a little:  
- constant folding (`10+20` → `30`)  
- remove unused temps  
- small cleanups like `x+0`  
Same program behavior. Output: `build/ir_opt.txt`.

**6. Exe generator (`src/exe_gen.cpp`)**  
Reads optimized IR, writes **x86-64 assembly** (`build/out.s`), then uses `gcc` to assemble + link into `build/program.exe`.  
(I/O still uses `printf`/`scanf` from the C library; the program logic itself is our assembly — not a C transpile.)

We also made:

- `src/citu.cpp` → terminal menu to run everything easily  
- `ui.py` → simple GUI (paste code → Run → see output)

---

## What you need installed

- Windows  
- `g++` (MinGW / WinLibs)  
- Python 3 only if you want the GUI (`ui.py`)

If `g++` is missing, install WinLibs/MinGW and add its `bin` folder to PATH.

---

## How to build (first time)

Open terminal in this project folder and run:

```bat
mkdir build
g++ -o build\lexer.exe src\lexer.cpp
g++ -o build\parser.exe src\parser.cpp
g++ -o build\semantic.exe src\semantic.cpp
g++ -o build\codegen.exe src\codegen.cpp
g++ -o build\optimize.exe src\optimize.cpp
g++ -o build\exe_gen.exe src\exe_gen.cpp
g++ -o build\citu.exe src\citu.cpp
```

Or just double-click `run_citu.bat` and choose option **4** (rebuild all tools).

Note: everything under `build/` is ignored by git. Everyone builds on their own PC.

---

## How to run the project

### Easiest: terminal menu

1. Double-click `run_citu.bat`  
   (or run `build\citu.exe`)  
2. You’ll see a menu like:

```
1) Compile samples/sample_input.citu (full pipeline)
2) Compile another .citu file
3) Run build/program.exe
4) Rebuild all compiler tools
5) Show current sample_input.citu
0) Exit
```

3. Press **1** to compile the default sample  
4. Press **3** to run the generated program  
5. If it asks for numbers, type them (example: `10` then `20`)

That’s the normal student demo flow.

---

### Manual way (one tool at a time)

1. Put your code in `samples/sample_input.citu`  
2. Run these in order (from the project root):

```bat
build\lexer.exe
build\parser.exe
build\semantic.exe
build\codegen.exe
build\optimize.exe
build\exe_gen.exe
build\program.exe
```

This is useful when you want to show each phase separately in viva.

---

### GUI way

```bat
python ui.py
```

or double-click `run_ui.bat`.

Then:

1. paste Citu code on top  
2. put inputs for `poocho` in the input box (one per line)  
3. click **Run**  
4. read the output panel  

---

## Project files (what matters)

### Compiler source (`src/`)

| File | Job |
|------|-----|
| `src/lexer.cpp` | tokens |
| `src/parser.cpp` | parse tree |
| `src/semantic.cpp` | meaning checks |
| `src/codegen.cpp` | IR |
| `src/optimize.cpp` | optimize IR |
| `src/exe_gen.cpp` | assembly + exe |
| `src/citu.cpp` | menu / driver |

### Samples (`samples/`)

| File | Job |
|------|-----|
| `samples/sample_input.citu` | default program being compiled |
| `samples/sample_codes.txt` | more sample programs for demos |

### Helpful extras

| File | Job |
|------|-----|
| `ui.py` | GUI runner |
| `run_citu.bat` | open terminal compiler |
| `run_ui.bat` | open GUI |

### Generated files (`build/`)

Created automatically when you run the compiler:

- `build/tokens.txt`  
- `build/tree.json`  
- `build/symbols.txt`  
- `build/ir.txt`  
- `build/ir_opt.txt`  
- `build/out.s`  
- `build/program.exe`  

Useful for viva (“this phase produced this file”), but you don’t hand-write them.

---

## Good demo for class / viva

1. Open `samples/sample_codes.txt` and copy a simple sample  
2. Paste into `samples/sample_input.citu` (or UI)  
3. Run full compile (`run_citu.bat` → option 1)  
4. Show a few outputs:
   - `build/tokens.txt` (lexer worked)  
   - `build/ir.txt` (codegen worked)  
   - `build/ir_opt.txt` (optimizer worked)  
   - `build/out.s` (assembly backend)  
5. Run `build/program.exe` with `10` and `20`  
6. It should print something like **Total sum is: 30**

If someone asks what optimization is:  
**“We improve IR so it’s smaller/faster, but the program still does the same thing.”**

---

## Common problems

**`g++` not found**  
Install MinGW/WinLibs and fix PATH, then rebuild.

**`build/program.exe` missing**  
You didn’t finish the pipeline. Run option 1 in `run_citu.bat` first.

**Semantic errors**  
Your Citu code has undeclared variables / bad types. Fix the source and compile again.

**UI opens but no output**  
Make sure you clicked **Run**, and Python can find the `.exe` tools in `build/`.

---

## Final note

This is a student project on purpose:

- one `.cpp` per phase  
- simple file outputs between phases  
- easy to explain in viva  

Not a huge industrial compiler — but it works end-to-end, and that’s the point.
