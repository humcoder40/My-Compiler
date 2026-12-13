#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
using namespace std;

struct Quad {
    string op;
    string arg1;
    string arg2;
    string result;
};

vector<Quad> quads;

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
    cout << "Citu Exe Gen - commit 7" << endl;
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

string emitPrintLine(const Quad& q) {
    if (isStringLiteral(q.arg1)) {
        return "    printf(\"%s\\n\", " + q.arg1 + ");\n";
    }
    string v = emitOperand(q.arg1);
    return "    printf(\"%d\\n\", " + v + ");\n";
}

string emitInputLine(const Quad& q) {
    string v = emitOperand(q.result);
    return "    scanf(\"%d\", &" + v + ");\n";
}

string emitLabelLine(const Quad& q) {
    return sanitizeCName(q.arg1) + ":\n";
}

string emitGotoLine(const Quad& q) {
    return "    goto " + sanitizeCName(q.arg1) + ";\n";
}

string emitIfFalseLine(const Quad& q) {
    string cond = emitOperand(q.arg1);
    string lab = sanitizeCName(q.result);
    return "    if (!(" + cond + ")) goto " + lab + ";\n";
}

string emitArrayStoreLine(const Quad& q) {
    string arr = emitOperand(q.arg1);
    string idx = emitOperand(q.arg2);
    string val = emitOperand(q.result);
    return "    " + arr + "[" + idx + "] = " + val + ";\n";
}

string emitArrayLoadLine(const Quad& q) {
    string arr = emitOperand(q.arg1);
    string idx = emitOperand(q.arg2);
    string dest = emitOperand(q.result);
    return "    " + dest + " = " + arr + "[" + idx + "];\n";
}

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

string quoteIfNeeded(const string& s) {
    if (s.find(' ') == string::npos) return s;
    return "\"" + s + "\"";
}

string findGppCompiler() {
    string full = "C:\\Users\\Asus\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\g++.exe";
    ifstream check(full.c_str());
    if (check.is_open()) {
        check.close();
        return full;
    }
    return "g++";
}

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
