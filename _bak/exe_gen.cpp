// exe gen cpp is the last stage of the citu compiler pipeline
// pipeline order is lexer then parser then semantic then codegen then optimize then exe gen
// it reads the optimized quads from the ir opt text file
// then it translates every quad into a line of c code and writes out c file
// then it calls the gpp compiler to compile that c file into program exe
// then it runs the exe once with demo inputs to show it works
// so the flow is ir to c to exe

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
using namespace std;

// one three address code line same layout as the other stages
// op is the operation arg1 arg2 are inputs result is the output or label
struct Quad {
    string op;
    string arg1;
    string arg2;
    string result;
};

// global list holding all quads we loaded from the file
vector<Quad> quads;

// builds a quad from four strings
Quad makeQuad(string op, string arg1, string arg2, string result) {
    Quad q;
    q.op = op;
    q.arg1 = arg1;
    q.arg2 = arg2;
    q.result = result;
    return q;
}

// wipes the quad list
void clearQuads() {
    quads.clear();
}

// number of quads loaded
int quadCount() {
    return (int)quads.size();
}

// add one quad to the end
void addQuad(Quad q) {
    quads.push_back(q);
}

// cuts spaces and tabs from the front and spaces tabs and carriage return from the back
string trimSpaces(string s) {
    while (s.size() > 0 && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (s.size() > 0 && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

// quad to printable text with brackets and commas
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

// parses one text line into a quad
// different from the optimizer version because here we track quotes
// a comma inside a string literal like a print message must not split the quad
// the in quotes flag flips every time we see a double quote char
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
            // toggle between 0 and 1 and keep the quote in the text
            inQuotes = 1 - inQuotes;
            cur = cur + c;
        } else if (c == ',' && inQuotes == 0) {
            // only split on commas that are outside quotes
            parts.push_back(trimSpaces(cur));
            cur = "";
        } else {
            cur = cur + c;
        }
    }
    parts.push_back(trimSpaces(cur));
    // a good quad always has exactly four fields
    if (parts.size() != 4) return false;

    out.op = parts[0];
    out.arg1 = parts[1];
    out.arg2 = parts[2];
    out.result = parts[3];
    return true;
}

// reads the whole ir file and returns the quads that parsed fine
// empty lines and broken lines are skipped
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

// debug print of every quad with its index
void printAllQuads(const vector<Quad>& list) {
    cout << "=== quads (" << list.size() << ") ===" << endl;
    for (int i = 0; i < (int)list.size(); i++) {
        cout << i << ": " << quadToLine(list[i]) << endl;
    }
}

// loads the file into the global list
void loadQuadsFromIr(const string& path) {
    clearQuads();
    vector<Quad> loaded = readIrFile(path);
    for (int i = 0; i < (int)loaded.size(); i++) {
        addQuad(loaded[i]);
    }
}

// banner so we know which stage is running in the menu output
void printPhaseBanner() {
    cout << "Citu Exe Gen - commit 7" << endl;
}

// loads input and returns 0 on empty
// empty usually means optimize was not run first
int loadIrOrFail(const string& inputFile) {
    cout << "reading: " << inputFile << endl;
    loadQuadsFromIr(inputFile);
    if (quadCount() == 0) {
        cout << "no quads (run optimize first)" << endl;
        return 0;
    }
    return 1;
}

// true for a digit char
bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

// number check with optional sign and at most one dot
// used to tell constants apart from variable names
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

// a string literal starts and ends with a double quote
bool isStringLiteral(const string& s) {
    if (s.size() < 2) return false;
    if (s[0] != '"') return false;
    if (s[s.size() - 1] != '"') return false;
    return true;
}

// names we should not declare as c variables
// empty filler underscore numbers and string literals are not variables
bool isIgnoredName(const string& s) {
    if (s.size() == 0) return true;
    if (s == "_") return true;
    if (isNumberString(s)) return true;
    if (isStringLiteral(s)) return true;
    return false;
}

// is this name already collected
bool nameAlreadyInList(const vector<string>& names, const string& name) {
    for (int i = 0; i < (int)names.size(); i++) {
        if (names[i] == name) return true;
    }
    return false;
}

// adds a name to the list once and only if it is a real name
void maybeAddName(vector<string>& names, const string& name) {
    if (isIgnoredName(name)) return;
    if (nameAlreadyInList(names, name)) return;
    names.push_back(name);
}

// makes a name legal in c by changing dots into underscores
// c identifiers cannot contain a dot
string sanitizeCName(const string& name) {
    string out = "";
    for (int i = 0; i < (int)name.size(); i++) {
        char c = name[i];
        if (c == '.') {
            out = out + "_";
        } else {
            out = out + c;
        }
    }
    return out;
}

// label names from codegen look like l1 l2 so capital l then digits
// we need this so labels dont get declared as int variables
bool looksLikeLabelName(const string& s) {
    if (s.size() < 2) return false;
    if (s[0] != 'L') return false;
    for (int i = 1; i < (int)s.size(); i++) {
        if (!isDigitChar(s[i])) return false;
    }
    return true;
}

// finds all array names
// in an array store or array load quad the array is always in arg1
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

// simple lookup in the array name list
bool isArrayName(const vector<string>& arrays, const string& name) {
    for (int i = 0; i < (int)arrays.size(); i++) {
        if (arrays[i] == name) return true;
    }
    return false;
}

// collects every plain int variable and temp that must be declared at the top of the c file
// labels and gotos have no variables so we skip them
// for if false only arg1 the condition is a variable
// for array ops arg1 is the array so we only take arg2 and result
// at the end we remove arrays and label names because they are declared differently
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

// turns one quad field into text that can sit inside a c expression
// filler like underscore becomes 0 numbers and strings stay as they are
// real names go through sanitize so dots are fixed
string emitOperand(const string& s) {
    if (isIgnoredName(s) && !isNumberString(s)) {
        return "0";
    }
    if (isNumberString(s)) {
        return s;
    }
    if (isStringLiteral(s)) {
        return s;
    }
    return sanitizeCName(s);
}

// plus minus times divide map straight to the same c operator
bool isArithOp(const string& op) {
    if (op == "+") return true;
    if (op == "-") return true;
    if (op == "*") return true;
    if (op == "/") return true;
    return false;
}

// comparison ops also have the same spelling in c
bool isCompareOp(const string& op) {
    if (op == "<") return true;
    if (op == ">") return true;
    if (op == "<=") return true;
    if (op == ">=") return true;
    if (op == "==") return true;
    if (op == "!=") return true;
    return false;
}

// print quad becomes a printf
// string literal uses percent s and everything else is printed as an int with percent d
string emitPrintLine(const Quad& q) {
    if (isStringLiteral(q.arg1)) {
        return "    printf(\"%s\\n\", " + q.arg1 + ");\n";
    }
    string v = emitOperand(q.arg1);
    return "    printf(\"%d\\n\", " + v + ");\n";
}

// input quad becomes a scanf that reads an int into the result variable
string emitInputLine(const Quad& q) {
    string v = emitOperand(q.result);
    return "    scanf(\"%d\", &" + v + ");\n";
}

// label quad becomes a c label with a colon
string emitLabelLine(const Quad& q) {
    return sanitizeCName(q.arg1) + ":\n";
}

// goto quad becomes a c goto
string emitGotoLine(const Quad& q) {
    return "    goto " + sanitizeCName(q.arg1) + ";\n";
}

// if false means jump when the condition is zero
// so we write if not cond then goto the label
string emitIfFalseLine(const Quad& q) {
    string cond = emitOperand(q.arg1);
    string lab = sanitizeCName(q.result);
    return "    if (!(" + cond + ")) goto " + lab + ";\n";
}

// array store is arr index gets value
string emitArrayStoreLine(const Quad& q) {
    string arr = emitOperand(q.arg1);
    string idx = emitOperand(q.arg2);
    string val = emitOperand(q.result);
    return "    " + arr + "[" + idx + "] = " + val + ";\n";
}

// array load is dest gets arr index
string emitArrayLoadLine(const Quad& q) {
    string arr = emitOperand(q.arg1);
    string idx = emitOperand(q.arg2);
    string dest = emitOperand(q.result);
    return "    " + dest + " = " + arr + "[" + idx + "];\n";
}

// the main translator for one quad
// picks the right c statement based on op
// assign gives dest gets src
// arithmetic gives dest gets a op b
// compare gives dest gets the condition as 1 or 0
// everything else goes to its own helper
// unknown ops like nop return an empty string so nothing is written
string emitOneQuadLine(const Quad& q) {
    if (q.op == "=") {
        string left = emitOperand(q.result);
        string right = emitOperand(q.arg1);
        return "    " + left + " = " + right + ";\n";
    }
    if (isArithOp(q.op)) {
        string dest = emitOperand(q.result);
        string a = emitOperand(q.arg1);
        string b = emitOperand(q.arg2);
        return "    " + dest + " = " + a + " " + q.op + " " + b + ";\n";
    }
    if (isCompareOp(q.op)) {
        string dest = emitOperand(q.result);
        string a = emitOperand(q.arg1);
        string b = emitOperand(q.arg2);
        return "    " + dest + " = (" + a + " " + q.op + " " + b + ") ? 1 : 0;\n";
    }
    if (q.op == "print") {
        return emitPrintLine(q);
    }
    if (q.op == "input") {
        return emitInputLine(q);
    }
    if (q.op == "Label") {
        return emitLabelLine(q);
    }
    if (q.op == "goto") {
        return emitGotoLine(q);
    }
    if (q.op == "ifFalse") {
        return emitIfFalseLine(q);
    }
    if (q.op == "[]=") {
        return emitArrayStoreLine(q);
    }
    if (q.op == "=[]") {
        return emitArrayLoadLine(q);
    }
    return "";
}

// loops over all quads and writes the c statements inside main
// returns how many lines were actually written
int emitBodyLines(ofstream& fout) {
    int emitted = 0;
    for (int i = 0; i < (int)quads.size(); i++) {
        string line = emitOneQuadLine(quads[i]);
        if (line.size() > 0) {
            fout << line;
            emitted = emitted + 1;
        }
    }
    return emitted;
}

// step one ir to c
// writes the whole out c file
// first the stdio include then int declarations for all vars and temps
// then arrays as int arrays of size 100 then main with the body then return 0
void writeOutC(const string& path) {
    vector<string> names = collectVarNames();
    vector<string> arrays = collectArrayNames();
    ofstream fout(path.c_str());
    if (!fout.is_open()) {
        cout << "cant write " << path << endl;
        return;
    }

    fout << "#include <stdio.h>\n";
    fout << "\n";
    // globals so every label and goto can see them
    for (int i = 0; i < (int)names.size(); i++) {
        fout << "int " << sanitizeCName(names[i]) << ";\n";
    }
    for (int i = 0; i < (int)arrays.size(); i++) {
        fout << "int " << sanitizeCName(arrays[i]) << "[100];\n";
    }
    fout << "\n";
    fout << "int main() {\n";
    int emitted = emitBodyLines(fout);
    fout << "    return 0;\n";
    fout << "}\n";
    fout.close();

    cout << "wrote " << path << " with " << names.size() << " vars, " << arrays.size() << " arrays, " << emitted << " emit lines" << endl;
}

// wraps a path in double quotes if it has a space so the shell does not split it
string quoteIfNeeded(const string& s) {
    if (s.find(' ') == string::npos) return s;
    return "\"" + s + "\"";
}

// looks for the gpp in the winlibs install path first
// if that file cant be opened we just hope gpp is in path
string findGppCompiler() {
    string full = "C:\\Users\\Asus\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\g++.exe";
    ifstream check(full.c_str());
    if (check.is_open()) {
        check.close();
        return full;
    }
    return "g++";
}

// step two c to exe
// builds a command line like gpp out c file dash o program exe and runs it with system
// returns 0 if the compiler gave a bad exit code
int linkToExe(const string& cFile, const string& exeFile) {
    string gpp = findGppCompiler();
    string cmd = quoteIfNeeded(gpp);
    cmd = cmd + " ";
    cmd = cmd + cFile;
    cmd = cmd + " -o ";
    cmd = cmd + exeFile;
    cout << "linking: " << cmd << endl;
    int code = system(cmd.c_str());
    if (code != 0) {
        cout << "link failed code " << code << endl;
        return 0;
    }
    cout << "built " << exeFile << endl;
    return 1;
}

// step three run the exe
// writes a small demo input file with two numbers then runs the exe with input redirected
// so any input statements in the source get 10 then 20 and dont hang waiting
// deletes the demo file after
int runExeDemo(const string& exeFile) {
    ofstream fin("demo_input.txt");
    if (!fin.is_open()) {
        cout << "cant write demo_input.txt" << endl;
        return 0;
    }
    fin << "10\n";
    fin << "20\n";
    fin.close();

    string cmd = exeFile;
    cmd = cmd + " < demo_input.txt";
    cout << "running demo: " << cmd << endl;
    int code = system(cmd.c_str());
    cout << "demo exit code " << code << endl;
    remove("demo_input.txt");
    return 1;
}

// main flow
// load ir opt then write out c then link to program exe then run the demo
// returns 1 if any early step fails so citu menu can stop the pipeline
int main() {
    string inputFile = "ir_opt.txt";
    string outputFile = "out.c";
    string exeFile = "program.exe";

    printPhaseBanner();
    if (loadIrOrFail(inputFile) == 0) {
        return 1;
    }

    printAllQuads(quads);
    cout << "loaded " << quadCount() << " quads for exe gen" << endl;
    writeOutC(outputFile);
    if (linkToExe(outputFile, exeFile) == 0) {
        return 1;
    }
    runExeDemo(exeFile);
    return 0;
}
