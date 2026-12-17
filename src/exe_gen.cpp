// exe_gen.cpp — Phase 6: native code generation (x86-64)
// Reads build/ir_opt.txt → build/out.s → gcc → build/program.exe
// Uses printf/scanf from libc; demo run feeds build/demo_input.txt via redirect

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
using namespace std;

// quad, same as other stages
struct Quad {
    string op;
    string arg1;
    string arg2;
    string result;
};

vector<Quad> quads;

// --- load quads from build/ir_opt.txt ---

Quad makeQuad(string op, string arg1, string arg2, string result) {
    Quad q;
    q.op = op;
    q.arg1 = arg1;
    q.arg2 = arg2;
    q.result = result;
    return q;
}

void clearQuads() {
    quads.clear();
}

int quadCount() {
    return (int)quads.size();
}

void addQuad(Quad q) {
    quads.push_back(q);
}

string trimSpaces(string s) {
    while (s.size() > 0 && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (s.size() > 0 && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

string quadToLine(const Quad& q) {
    string s = "(";
    s = s + q.op;
    s = s + ", ";
    s = s + q.arg1;
    s = s + ", ";
    s = s + q.arg2;
    s = s + ", ";
    s = s + q.result;
    s = s + ")";
    return s;
}

// parse one quad line (commas inside print strings are kept)
bool parseQuadLine(const string& line, Quad& out) {
    if (line.size() < 5) return false;
    if (line[0] != '(') return false;
    if (line[line.size() - 1] != ')') return false;

    string inside = line.substr(1, line.size() - 2);
    vector<string> parts;
    string cur = "";
    int inQuotes = 0;
    for (int i = 0; i < (int)inside.size(); i++) {
        char c = inside[i];
        if (c == '"') {
            inQuotes = 1 - inQuotes;
            cur = cur + c;
        } else if (c == ',' && inQuotes == 0) {
            parts.push_back(trimSpaces(cur));
            cur = "";
        } else {
            cur = cur + c;
        }
    }
    parts.push_back(trimSpaces(cur));
    if (parts.size() != 4) return false;

    out.op = parts[0];
    out.arg1 = parts[1];
    out.arg2 = parts[2];
    out.result = parts[3];
    return true;
}

vector<Quad> readIrFile(const string& path) {
    vector<Quad> result;
    ifstream fin(path.c_str());
    if (!fin.is_open()) {
        cout << "cant open " << path << endl;
        return result;
    }
    string line;
    while (getline(fin, line)) {
        line = trimSpaces(line);
        if (line.size() == 0) continue;
        Quad q;
        if (parseQuadLine(line, q)) {
            result.push_back(q);
        }
    }
    fin.close();
    return result;
}

void printAllQuads(const vector<Quad>& list) {
    cout << "=== quads (" << list.size() << ") ===" << endl;
    for (int i = 0; i < (int)list.size(); i++) {
        cout << i << ": " << quadToLine(list[i]) << endl;
    }
}

void loadQuadsFromIr(const string& path) {
    clearQuads();
    vector<Quad> loaded = readIrFile(path);
    for (int i = 0; i < (int)loaded.size(); i++) {
        addQuad(loaded[i]);
    }
}

void printPhaseBanner() {
    cout << "Citu Exe Gen (native asm) - commit 7" << endl;
}

int loadIrOrFail(const string& inputFile) {
    cout << "reading: " << inputFile << endl;
    loadQuadsFromIr(inputFile);
    if (quadCount() == 0) {
        cout << "no quads (run optimize first)" << endl;
        return 0;
    }
    return 1;
}

// --- collect vars, arrays, string literals for .bss / .rdata ---

bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

bool isNumberString(const string& s) {
    if (s.size() == 0) return false;
    int i = 0;
    if (s[0] == '-' || s[0] == '+') i = 1;
    if (i >= (int)s.size()) return false;
    int dots = 0;
    for (; i < (int)s.size(); i++) {
        if (s[i] == '.') {
            dots = dots + 1;
            if (dots > 1) return false;
        } else if (!isDigitChar(s[i])) {
            return false;
        }
    }
    return true;
}

bool isStringLiteral(const string& s) {
    if (s.size() < 2) return false;
    if (s[0] != '"') return false;
    if (s[s.size() - 1] != '"') return false;
    return true;
}

bool isIgnoredName(const string& s) {
    if (s.size() == 0) return true;
    if (s == "_") return true;
    if (isNumberString(s)) return true;
    if (isStringLiteral(s)) return true;
    return false;
}

bool nameAlreadyInList(const vector<string>& names, const string& name) {
    for (int i = 0; i < (int)names.size(); i++) {
        if (names[i] == name) return true;
    }
    return false;
}

void maybeAddName(vector<string>& names, const string& name) {
    if (isIgnoredName(name)) return;
    if (nameAlreadyInList(names, name)) return;
    names.push_back(name);
}

// asm-safe symbol: dots -> underscores, prefix v_ so names never clash with registers
string sanitizeAsmName(const string& name) {
    string out = "v_";
    for (int i = 0; i < (int)name.size(); i++) {
        char c = name[i];
        if (c == '.') out = out + "_";
        else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') {
            out = out + c;
        } else {
            out = out + "_";
        }
    }
    return out;
}

// IR labels stay as L1, L2, ...
string sanitizeLabelName(const string& s) {
    string out = "";
    for (int i = 0; i < (int)s.size(); i++) {
        char c = s[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') {
            out = out + c;
        } else {
            out = out + "_";
        }
    }
    if (out.size() == 0) out = "Lunk";
    return out;
}

bool looksLikeLabelName(const string& s) {
    if (s.size() < 2) return false;
    if (s[0] != 'L') return false;
    for (int i = 1; i < (int)s.size(); i++) {
        if (!isDigitChar(s[i])) return false;
    }
    return true;
}

vector<string> collectArrayNames() {
    vector<string> names;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad q = quads[i];
        if (q.op == "[]=" || q.op == "=[]") {
            maybeAddName(names, q.arg1);
        }
    }
    return names;
}

bool isArrayName(const vector<string>& arrays, const string& name) {
    for (int i = 0; i < (int)arrays.size(); i++) {
        if (arrays[i] == name) return true;
    }
    return false;
}

vector<string> collectVarNames() {
    vector<string> arrays = collectArrayNames();
    vector<string> names;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad q = quads[i];
        if (q.op == "Label" || q.op == "goto") {
            continue;
        }
        if (q.op == "ifFalse") {
            maybeAddName(names, q.arg1);
            continue;
        }
        if (q.op == "[]=" || q.op == "=[]") {
            maybeAddName(names, q.arg2);
            maybeAddName(names, q.result);
            continue;
        }
        maybeAddName(names, q.arg1);
        maybeAddName(names, q.arg2);
        maybeAddName(names, q.result);
    }
    vector<string> onlyVars;
    for (int i = 0; i < (int)names.size(); i++) {
        if (isArrayName(arrays, names[i])) continue;
        if (looksLikeLabelName(names[i])) continue;
        onlyVars.push_back(names[i]);
    }
    return onlyVars;
}

// unique string literals from print quads (keep the quotes)
vector<string> collectStringLiterals() {
    vector<string> list;
    for (int i = 0; i < (int)quads.size(); i++) {
        if (quads[i].op != "print") continue;
        if (!isStringLiteral(quads[i].arg1)) continue;
        if (!nameAlreadyInList(list, quads[i].arg1)) {
            list.push_back(quads[i].arg1);
        }
    }
    return list;
}

int findStringIndex(const vector<string>& strs, const string& s) {
    for (int i = 0; i < (int)strs.size(); i++) {
        if (strs[i] == s) return i;
    }
    return -1;
}

// --- per-quad x86 emit (Windows x64 calling convention) ---

bool isArithOp(const string& op) {
    if (op == "+") return true;
    if (op == "-") return true;
    if (op == "*") return true;
    if (op == "/") return true;
    return false;
}

bool isCompareOp(const string& op) {
    if (op == "<") return true;
    if (op == ">") return true;
    if (op == "<=") return true;
    if (op == ">=") return true;
    if (op == "==") return true;
    if (op == "!=") return true;
    return false;
}

// strip surrounding quotes for .ascii body, escape \ and "
string asmStringBody(const string& quoted) {
    string inner = quoted.substr(1, quoted.size() - 2);
    string out = "";
    for (int i = 0; i < (int)inner.size(); i++) {
        char c = inner[i];
        if (c == '\\') out = out + "\\\\";
        else if (c == '"') out = out + "\\\"";
        else out = out + c;
    }
    return out;
}

// load operand into %eax (number or memory var)
void emitLoadEax(ofstream& fout, const string& s) {
    if (isNumberString(s)) {
        fout << "    movl $" << s << ", %eax\n";
    } else if (isIgnoredName(s)) {
        fout << "    movl $0, %eax\n";
    } else {
        fout << "    movl " << sanitizeAsmName(s) << "(%rip), %eax\n";
    }
}

// load operand into %ecx
void emitLoadEcx(ofstream& fout, const string& s) {
    if (isNumberString(s)) {
        fout << "    movl $" << s << ", %ecx\n";
    } else if (isIgnoredName(s)) {
        fout << "    movl $0, %ecx\n";
    } else {
        fout << "    movl " << sanitizeAsmName(s) << "(%rip), %ecx\n";
    }
}

void emitStoreEax(ofstream& fout, const string& dest) {
    if (isIgnoredName(dest) || isNumberString(dest)) return;
    fout << "    movl %eax, " << sanitizeAsmName(dest) << "(%rip)\n";
}

// Windows x64: rcx, rdx, r8, r9 + 32-byte shadow space
void emitCallPrintf(ofstream& fout) {
    fout << "    call printf\n";
}

void emitCallScanf(ofstream& fout) {
    fout << "    call scanf\n";
}

void emitPrintAsm(ofstream& fout, const Quad& q, const vector<string>& strs) {
    if (isStringLiteral(q.arg1)) {
        int idx = findStringIndex(strs, q.arg1);
        fout << "    leaq fmt_str(%rip), %rcx\n";
        fout << "    leaq str" << idx << "(%rip), %rdx\n";
        emitCallPrintf(fout);
        return;
    }
    emitLoadEax(fout, q.arg1);
    fout << "    leaq fmt_int(%rip), %rcx\n";
    fout << "    movl %eax, %edx\n";
    emitCallPrintf(fout);
}

void emitInputAsm(ofstream& fout, const Quad& q) {
    fout << "    leaq fmt_in(%rip), %rcx\n";
    fout << "    leaq " << sanitizeAsmName(q.result) << "(%rip), %rdx\n";
    emitCallScanf(fout);
}

void emitLabelAsm(ofstream& fout, const Quad& q) {
    fout << sanitizeLabelName(q.arg1) << ":\n";
}

void emitGotoAsm(ofstream& fout, const Quad& q) {
    fout << "    jmp " << sanitizeLabelName(q.arg1) << "\n";
}

void emitIfFalseAsm(ofstream& fout, const Quad& q) {
    emitLoadEax(fout, q.arg1);
    fout << "    testl %eax, %eax\n";
    fout << "    je " << sanitizeLabelName(q.result) << "\n";
}

void emitAssignAsm(ofstream& fout, const Quad& q) {
    emitLoadEax(fout, q.arg1);
    emitStoreEax(fout, q.result);
}

void emitArithAsm(ofstream& fout, const Quad& q) {
    emitLoadEax(fout, q.arg1);
    emitLoadEcx(fout, q.arg2);
    if (q.op == "+") {
        fout << "    addl %ecx, %eax\n";
    } else if (q.op == "-") {
        fout << "    subl %ecx, %eax\n";
    } else if (q.op == "*") {
        fout << "    imull %ecx, %eax\n";
    } else if (q.op == "/") {
        // idiv uses edx:eax / ecx
        fout << "    cltd\n";
        fout << "    idivl %ecx\n";
    }
    emitStoreEax(fout, q.result);
}

// compare -> 0/1 in dest (setcc)
void emitCompareAsm(ofstream& fout, const Quad& q) {
    emitLoadEax(fout, q.arg1);
    emitLoadEcx(fout, q.arg2);
    fout << "    cmpl %ecx, %eax\n";
    if (q.op == "<") fout << "    setl %al\n";
    else if (q.op == ">") fout << "    setg %al\n";
    else if (q.op == "<=") fout << "    setle %al\n";
    else if (q.op == ">=") fout << "    setge %al\n";
    else if (q.op == "==") fout << "    sete %al\n";
    else if (q.op == "!=") fout << "    setne %al\n";
    fout << "    movzbl %al, %eax\n";
    emitStoreEax(fout, q.result);
}

// arr[idx] = val
void emitArrayStoreAsm(ofstream& fout, const Quad& q) {
    emitLoadEax(fout, q.arg2);
    fout << "    movslq %eax, %rax\n";
    fout << "    leaq " << sanitizeAsmName(q.arg1) << "(%rip), %rdx\n";
    emitLoadEcx(fout, q.result);
    fout << "    movl %ecx, (%rdx,%rax,4)\n";
}

// dest = arr[idx]
void emitArrayLoadAsm(ofstream& fout, const Quad& q) {
    emitLoadEax(fout, q.arg2);
    fout << "    movslq %eax, %rax\n";
    fout << "    leaq " << sanitizeAsmName(q.arg1) << "(%rip), %rdx\n";
    fout << "    movl (%rdx,%rax,4), %eax\n";
    emitStoreEax(fout, q.result);
}

void emitReturnAsm(ofstream& fout, const Quad& q) {
    if (!isIgnoredName(q.arg1)) {
        emitLoadEax(fout, q.arg1);
    } else {
        fout << "    movl $0, %eax\n";
    }
    fout << "    leave\n";
    fout << "    ret\n";
}

int emitBodyAsm(ofstream& fout, const vector<string>& strs) {
    int emitted = 0;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad q = quads[i];
        fout << "    # " << quadToLine(q) << "\n";
        if (q.op == "=") {
            emitAssignAsm(fout, q);
        } else if (isArithOp(q.op)) {
            emitArithAsm(fout, q);
        } else if (isCompareOp(q.op)) {
            emitCompareAsm(fout, q);
        } else if (q.op == "print") {
            emitPrintAsm(fout, q, strs);
        } else if (q.op == "input") {
            emitInputAsm(fout, q);
        } else if (q.op == "Label") {
            emitLabelAsm(fout, q);
        } else if (q.op == "goto") {
            emitGotoAsm(fout, q);
        } else if (q.op == "ifFalse") {
            emitIfFalseAsm(fout, q);
        } else if (q.op == "[]=") {
            emitArrayStoreAsm(fout, q);
        } else if (q.op == "=[]") {
            emitArrayLoadAsm(fout, q);
        } else if (q.op == "return") {
            emitReturnAsm(fout, q);
        } else {
            continue;
        }
        emitted = emitted + 1;
    }
    return emitted;
}

// Write full build/out.s: .rdata formats, .bss vars, main + quad body
void writeOutAsm(const string& path) {
    vector<string> names = collectVarNames();
    vector<string> arrays = collectArrayNames();
    vector<string> strs = collectStringLiterals();

    ofstream fout(path.c_str());
    if (!fout.is_open()) {
        cout << "cant write " << path << endl;
        return;
    }

    fout << "# citu generated x86-64 assembly (from ir_opt.txt)\n";
    fout << "# assemble+link: gcc build/out.s -o build/program.exe\n\n";

    // read-only data: format strings + print literals
    fout << "    .section .rdata,\"dr\"\n";
    fout << "    .align 8\n";
    fout << "fmt_int:\n";
    fout << "    .ascii \"%d\\n\\0\"\n";
    fout << "fmt_str:\n";
    fout << "    .ascii \"%s\\n\\0\"\n";
    fout << "fmt_in:\n";
    fout << "    .ascii \"%d\\0\"\n";
    for (int i = 0; i < (int)strs.size(); i++) {
        fout << "str" << i << ":\n";
        fout << "    .ascii \"" << asmStringBody(strs[i]) << "\\0\"\n";
    }
    fout << "\n";

    // uninitialized vars + arrays (100 ints each)
    fout << "    .section .bss,\"w\"\n";
    fout << "    .align 4\n";
    for (int i = 0; i < (int)names.size(); i++) {
        fout << sanitizeAsmName(names[i]) << ":\n";
        fout << "    .space 4\n";
    }
    for (int i = 0; i < (int)arrays.size(); i++) {
        fout << sanitizeAsmName(arrays[i]) << ":\n";
        fout << "    .space 400\n";
    }
    fout << "\n";

    // code
    fout << "    .section .text\n";
    fout << "    .globl main\n";
    fout << "main:\n";
    fout << "    pushq %rbp\n";
    fout << "    movq %rsp, %rbp\n";
    fout << "    subq $32, %rsp\n";
    fout << "\n";

    int emitted = emitBodyAsm(fout, strs);

    fout << "\n";
    fout << "    movl $0, %eax\n";
    fout << "    leave\n";
    fout << "    ret\n";
    fout.close();

    cout << "wrote " << path << " with " << names.size() << " vars, "
         << arrays.size() << " arrays, " << strs.size() << " strings, "
         << emitted << " emit lines" << endl;
}

string quoteIfNeeded(const string& s) {
    if (s.find(' ') == string::npos) return s;
    return "\"" + s + "\"";
}

// prefer WinLibs gcc next to the known g++ path; else gcc / g++ on PATH
string findGccCompiler() {
    string fullGpp = "C:\\Users\\Asus\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\g++.exe";
    string fullGcc = "C:\\Users\\Asus\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\gcc.exe";
    ifstream checkGcc(fullGcc.c_str());
    if (checkGcc.is_open()) {
        checkGcc.close();
        return fullGcc;
    }
    ifstream checkGpp(fullGpp.c_str());
    if (checkGpp.is_open()) {
        checkGpp.close();
        return fullGpp;
    }
    return "gcc";
}

// Invoke gcc on build/out.s to produce build/program.exe
int assembleAndLink(const string& asmFile, const string& exeFile) {
    string gcc = findGccCompiler();
    string cmd = quoteIfNeeded(gcc);
    cmd = cmd + " ";
    cmd = cmd + quoteIfNeeded(asmFile);
    cmd = cmd + " -o ";
    cmd = cmd + quoteIfNeeded(exeFile);
    cout << "assemble+link: " << cmd << endl;
    int code = system(cmd.c_str());
    if (code != 0) {
        cout << "assemble/link failed code " << code << endl;
        return 0;
    }
    cout << "built " << exeFile << endl;
    return 1;
}

// Quick test: redirect stdin from build/demo_input.txt so poocho does not block
int runExeDemo(const string& exeFile) {
    ofstream fin("build/demo_input.txt");
    if (!fin.is_open()) {
        cout << "cant write build/demo_input.txt" << endl;
        return 0;
    }
    fin << "10\n";
    fin << "20\n";
    fin.close();

    // backslashes: MinGW system()/cmd treats "build/foo" badly with redirects
    string cmd = "build\\program.exe < build\\demo_input.txt";
    cout << "running demo: " << cmd << endl;
    int code = system(cmd.c_str());
    cout << "demo exit code " << code << endl;
    remove("build/demo_input.txt");
    return 1;
}

int main() {
    string inputFile = "build/ir_opt.txt";
    string outputFile = "build/out.s";
    string exeFile = "build/program.exe";

    printPhaseBanner();
    if (loadIrOrFail(inputFile) == 0) {
        return 1;
    }

    printAllQuads(quads);
    cout << "loaded " << quadCount() << " quads for exe gen" << endl;

    writeOutAsm(outputFile);
    if (assembleAndLink(outputFile, exeFile) == 0) {
        return 1;
    }
    runExeDemo(exeFile);
    return 0;
}
