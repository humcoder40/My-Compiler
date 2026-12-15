import re, sys, os
os.chdir(r"D:\_University Stuff\Semester 7\Compiler Construction\Project")

def run(fn, header, m):
    src = open("_bak/" + fn, encoding="utf-8", newline="").read()
    nl = "\r\n" if "\r\n" in src else "\n"
    lines = src.split(nl)
    out = []
    i = 0
    first = True
    while i < len(lines):
        s = lines[i].strip()
        if s.startswith("//"):
            j = i
            while j < len(lines) and lines[j].strip().startswith("//"):
                j += 1
            if first:
                out.extend(header)
                first = False
            else:
                key = s
                if key not in m:
                    print("UNMAPPED", fn, key); sys.exit(1)
                ind = lines[i][:len(lines[i]) - len(lines[i].lstrip())]
                for t in m[key]:
                    out.append(ind + t)
            i = j
            continue
        first = False
        out.append(lines[i])
        i += 1
    open(fn, "w", encoding="utf-8", newline="").write(nl.join(out))

D = []  # delete

opt = {
"// one line of three address code": ["// one quad: op arg1 arg2 result ('_' = unused)"],
"// global list that holds the whole program as quads while we optimize": ["// whole program lives here"],
"// small helper to build a quad from four strings so we dont repeat field assigns": D,
"// empties the global quad list before loading a new file": D,
"// how many quads we have right now used for before and after counts": D,
"// push one quad at the end of the global list": D,
"// removes spaces tabs from the front and spaces tabs and carriage return from the back": ["// trim spaces/tabs (and \\r for windows files)"],
"// turns a quad back into text form with brackets and commas": ["// quad -> text, same format codegen writes"],
"// reads one text line and fills a quad": ["// parse one \"(op, a, b, res)\" line, false if its not a quad"],
"// too short or missing brackets means not a quad": D,
"// inside is the line without first and last char": D,
"// walk char by char and cut a new part at every comma": D,
"// last part has no comma after it so push it here": D,
"// opens the ir file and returns all valid quads in order": ["// read ir file, skips bad lines"],
"// writes a list of quads to a file one quad per line": D,
"// debug print of all quads with their index so we can see before and after": ["// debug print"],
"// read the ir file into the global quads list": D,
"// dumps the global quads into the optimized output file": D,
"// true if char is a digit zero to nine": D,
"// checks if a string is a number like 12 or minus 5 or 3 point 5": ["// number check (optional sign, one dot)"],
"// just a sign alone is not a number": D,
"// integer only check so numbers with a dot are rejected": ["// ints only, folding uses int math"],
"// converts an int string to a real int by hand with sign handling": D,
"// int back to string for writing the folded constant into a quad": D,
"// which operators we know how to fold at compile time": ["// ops we can fold"],
"// actually computes a op b and puts it in the out value": ["// compute a op b, comparisons give 1/0", "// returns false on divide by 0 so we leave it for runtime"],
"// builds the replacement quad after folding": D,
"// tries to fold one quad": ["// fold one quad if both args are int constants"],
"// pass one constant folding": ["// pass 1: constant folding", "// t1 = 2 + 3  ->  t1 = 5"],
"// temp names made by codegen look like t1 t2 t3 so letter t then only digits": ["// temps look like t1, t2..."],
"// strength reduction style identity rules": ["// pass 2 helper: identity rules (x+0, x*1, x*0, x/1, x=x)"],
"// anything times zero is zero": D,
"// x gets x does nothing so mark it as nop and drop it later": ["// x = x does nothing"],
"// pass two algebraic simplify": ["// pass 2: algebraic simplify"],
"// dropped quad so we just count it": D,
"// tiny helper that swaps a name if it matches from": ["// not used anywhere"],
"// pass three copy peephole": ["// pass 3: copy peephole", "// t1 = x ; y = t1  ->  y = x"],
"// case one look ahead at the next quad": ["// look ahead"],
"// skip the next quad because we already merged it": D,
"// case two look back at the last quad we kept": ["// look back, replace temp with its source"],
"// used flag says the current quad reads the temp": D,
"// simple copy of the temp so replace and remove the previous quad": D,
"// otherwise just swap the temp for the source in the args": D,
"// linear search to see if a name is already in a string list": D,
"// adds a name to the used list if its real and not already there": D,
"// side effect quads must never be deleted even if nothing reads their result": ["// these must never be deleted"],
"// says if this quad only defines a temp and has no side effect": ["// true if quad just defines a temp (dce candidate)"],
"// first half of dead code elimination": ["// collect every name that gets read", "// real variables are always kept alive"],
"// assign into a normal variable keeps that variable alive": D,
"// same idea for math into a normal variable": D,
"// wrapper so the dead code code reads nicer": D,
"// throws away any leftover nop quads": D,
"// pass four dead code elimination for temps": ["// pass 4: drop unused temps", "// loops because removing one quad can kill another temp"],
"// temp is never read so drop this quad": D,
"// runs all optimizer passes in a fixed order": ["// run all passes"],
"// prints which phase this is so the menu output is easy to follow": D,
"// loads the input ir and returns 0 if nothing was read": ["// 0 if ir is empty (codegen probably not run)"],
"// saves the optimized quads and prints how many were written": D,
"// shows how much smaller the code got": D,
"// main flow": ["// ir.txt -> optimize -> ir_opt.txt", "// returns 1 if no input so citu menu knows it failed"],
"// remember the size before so we can report the difference": D,
}
run("optimize.cpp", [
"// optimize.cpp - optimizer stage of citu",
"// pipeline: lexer -> parser -> semantic -> codegen -> optimize -> exe gen",
"// reads quads from ir.txt, runs a few passes, writes ir_opt.txt",
], opt)

exe = {
"// one three address code line same layout as the other stages": ["// quad, same as other stages"],
"// global list holding all quads we loaded from the file": D,
"// builds a quad from four strings": D,
"// wipes the quad list": D,
"// number of quads loaded": D,
"// add one quad to the end": D,
"// cuts spaces and tabs from the front and spaces tabs and carriage return from the back": D,
"// quad to printable text with brackets and commas": D,
"// parses one text line into a quad": ["// parse one quad line", "// tracks quotes so a comma inside a print string doesnt split it"],
"// toggle between 0 and 1 and keep the quote in the text": D,
"// only split on commas that are outside quotes": D,
"// a good quad always has exactly four fields": D,
"// reads the whole ir file and returns the quads that parsed fine": ["// read ir_opt file"],
"// debug print of every quad with its index": D,
"// loads the file into the global list": D,
"// banner so we know which stage is running in the menu output": D,
"// loads input and returns 0 on empty": ["// 0 if empty (optimize not run?)"],
"// true for a digit char": D,
"// number check with optional sign and at most one dot": ["// constant or variable?"],
"// a string literal starts and ends with a double quote": D,
"// names we should not declare as c variables": ["// stuff we dont declare as c vars (_, numbers, strings)"],
"// is this name already collected": D,
"// adds a name to the list once and only if it is a real name": D,
"// makes a name legal in c by changing dots into underscores": ["// dots -> underscores so its a valid c name"],
"// label names from codegen look like l1 l2 so capital l then digits": ["// labels look like L1, L2 - dont declare them as ints"],
"// finds all array names": ["// array name is always arg1 in array ops"],
"// simple lookup in the array name list": D,
"// collects every plain int variable and temp that must be declared at the top of the c file": ["// all vars + temps to declare at top of out.c", "// arrays and labels are removed, handled separately"],
"// turns one quad field into text that can sit inside a c expression": ["// operand -> c text (filler becomes 0)"],
"// plus minus times divide map straight to the same c operator": D,
"// comparison ops also have the same spelling in c": D,
"// print quad becomes a printf": ["// print -> printf"],
"// input quad becomes a scanf that reads an int into the result variable": ["// input -> scanf"],
"// label quad becomes a c label with a colon": D,
"// goto quad becomes a c goto": D,
"// if false means jump when the condition is zero": ["// ifFalse -> jump if cond is 0"],
"// array store is arr index gets value": D,
"// array load is dest gets arr index": D,
"// the main translator for one quad": ["// one quad -> one c statement", "// unknown ops (nop) give empty string"],
"// loops over all quads and writes the c statements inside main": D,
"// step one ir to c": ["// step 1: ir -> out.c", "// globals, arrays are int[100], then main"],
"// globals so every label and goto can see them": D,
"// wraps a path in double quotes if it has a space so the shell does not split it": D,
"// looks for the gpp in the winlibs install path first": ["// winlibs g++ if its there, else plain g++"],
"// step two c to exe": ["// step 2: out.c -> program.exe"],
"// step three run the exe": ["// step 3: run exe with demo input (10, 20) so input() doesnt hang"],
"// main flow": ["// ir_opt -> out.c -> program.exe -> demo run", "// returns 1 if a step fails"],
}
run("exe_gen.cpp", [
"// exe_gen.cpp - last stage of citu",
"// reads ir_opt.txt, writes out.c, compiles it with g++ to program.exe",
"// then runs it once with demo inputs",
], exe)

cit = {
"// finds the gpp compiler": ["// find g++ (winlibs path first, else from PATH)"],
"// puts double quotes around a path with spaces so the command line is not broken": D,
"// checks if a file exists by trying to open it": D,
"// runs one stage exe like lexer exe through system": ["// run one stage exe, stops pipeline if it fails"],
"// compiles one cpp source into its exe using gpp with dash o": D,
"// builds all six stage tools in pipeline order": ["// build all 6 tools, stop at first failure"],
"// makes sure every stage exe exists before running the pipeline": ["// build tools only if some exe is missing"],
"// copies any citu source file the user picked into sample input citu": ["// copy user file to sample_input.citu (lexer reads that name)"],
"// the full compile pipeline": ["// lexer -> parser -> semantic -> codegen -> optimize -> exe_gen"],
"// waits for enter so the output stays on screen before the menu comes back": D,
"// title box shown once when the program starts": D,
"// prints the menu options and the choice prompt": D,
"// option five prints the current source file line by line": D,
"// option three runs the compiled program exe": D,
"// main is the menu loop": ["// menu loop"],
"// eof or closed input ends the loop": D,
"// empty enter just shows the menu again": D,
}
run("citu.cpp", [
"// citu.cpp - menu driver for the citu compiler",
"// doesnt compile anything itself, just builds and runs the stage exes in order",
"// lexer -> parser -> semantic -> codegen -> optimize -> exe_gen",
], cit)
