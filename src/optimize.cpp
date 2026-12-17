// optimize.cpp - optimizer stage of citu
// pipeline: lexer -> parser -> semantic -> codegen -> optimize -> exe gen
// reads quads from ir.txt, runs a few passes, writes ir_opt.txt

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

// one quad: op arg1 arg2 result ('_' = unused)
struct Quad {
    string op;
    string arg1;
    string arg2;
    string result;
};

// whole program lives here
vector<Quad> quads;

// build a quad from 4 fields
Quad makeQuad(string op, string arg1, string arg2, string result) {
    Quad q;
    q.op = op;
    q.arg1 = arg1;
    q.arg2 = arg2;
    q.result = result;
    return q;
}

// quad list helpers
void clearQuads() {
    quads.clear();
}

int quadCount() {
    return (int)quads.size();
}

void addQuad(Quad q) {
    quads.push_back(q);
}

// trim spaces/tabs (and \r for windows files)
string trimSpaces(string s) {
    while (s.size() > 0 && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (s.size() > 0 && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

// quad -> text, same format codegen writes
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

// parse one "(op, a, b, res)" line, false if its not a quad
bool parseQuadLine(const string& line, Quad& out) {
    if (line.size() < 5) return false;
    if (line[0] != '(') return false;
    if (line[line.size() - 1] != ')') return false;

    string inside = line.substr(1, line.size() - 2);
    vector<string> parts;
    string cur = "";
    for (int i = 0; i < (int)inside.size(); i++) {
        if (inside[i] == ',') {
            parts.push_back(trimSpaces(cur));
            cur = "";
        } else {
            cur = cur + inside[i];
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

// read ir file, skips bad lines
vector<Quad> readIrFile(const string& path) {
    vector<Quad> result;
    ifstream fin(path.c_str());
    if (!fin.is_open()) {
        cout << "cant open " << path << endl;
        return result;
    }
    string line;
    while (getline(fin, line)) {
        if (line.size() == 0) continue;
        Quad q;
        if (parseQuadLine(line, q)) result.push_back(q);
    }
    fin.close();
    return result;
}

// write all quads to a file, one per line
void writeIrFile(const string& path, const vector<Quad>& list) {
    ofstream fout(path.c_str());
    if (!fout.is_open()) {
        cout << "cant write " << path << endl;
        return;
    }
    for (int i = 0; i < (int)list.size(); i++) {
        fout << quadToLine(list[i]) << "\n";
    }
    fout.close();
}

// debug print
void printAllQuads(const vector<Quad>& list) {
    cout << "=== quads (" << list.size() << ") ===" << endl;
    for (int i = 0; i < (int)list.size(); i++) {
        cout << i << ": " << quadToLine(list[i]) << endl;
    }
}

// ir.txt -> global quads
void loadQuadsFromIr(const string& path) {
    clearQuads();
    vector<Quad> loaded = readIrFile(path);
    for (int i = 0; i < (int)loaded.size(); i++) {
        addQuad(loaded[i]);
    }
}

// global quads -> ir_opt.txt
void copyQuadsToOptFile(const string& path) {
    writeIrFile(path, quads);
}

// small char / number helpers
bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

// number check (optional sign, one dot)
bool isNumberString(const string& s) {
    if (s.size() == 0) return false;
    int i = 0;
    if (s[0] == '-' || s[0] == '+') i = 1;
    if (i >= (int)s.size()) return false;
    bool sawDigit = false;
    bool sawDot = false;
    for (; i < (int)s.size(); i++) {
        if (isDigitChar(s[i])) {
            sawDigit = true;
        } else if (s[i] == '.' && !sawDot) {
            sawDot = true;
        } else {
            return false;
        }
    }
    return sawDigit;
}

// ints only, folding uses int math
bool isIntString(const string& s) {
    if (!isNumberString(s)) return false;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] == '.') return false;
    }
    return true;
}

// string -> int (no error checking, we checked before)
int stringToIntVal(const string& s) {
    int n = 0;
    int i = 0;
    int sign = 1;
    if (s.size() > 0 && s[0] == '-') {
        sign = -1;
        i = 1;
    } else if (s.size() > 0 && s[0] == '+') {
        i = 1;
    }
    for (; i < (int)s.size(); i++) {
        if (isDigitChar(s[i])) n = n * 10 + (s[i] - '0');
    }
    return n * sign;
}

string intToStringVal(int n) {
    return to_string(n);
}

// ops we can fold
bool isFoldOp(const string& op) {
    if (op == "+") return true;
    if (op == "-") return true;
    if (op == "*") return true;
    if (op == "/") return true;
    if (op == "==") return true;
    if (op == "!=") return true;
    if (op == "<") return true;
    if (op == ">") return true;
    if (op == "<=") return true;
    if (op == ">=") return true;
    return false;
}

// compute a op b, comparisons give 1/0
// returns false on divide by 0 so we leave it for runtime
bool evalFoldInt(const string& op, int a, int b, int& outVal) {
    if (op == "+") { outVal = a + b; return true; }
    if (op == "-") { outVal = a - b; return true; }
    if (op == "*") { outVal = a * b; return true; }
    if (op == "/") {
        if (b == 0) return false;
        outVal = a / b;
        return true;
    }
    if (op == "==") { outVal = (a == b) ? 1 : 0; return true; }
    if (op == "!=") { outVal = (a != b) ? 1 : 0; return true; }
    if (op == "<") { outVal = (a < b) ? 1 : 0; return true; }
    if (op == ">") { outVal = (a > b) ? 1 : 0; return true; }
    if (op == "<=") { outVal = (a <= b) ? 1 : 0; return true; }
    if (op == ">=") { outVal = (a >= b) ? 1 : 0; return true; }
    return false;
}

// replace the op with a plain assign of the result
Quad foldQuadToAssign(const Quad& q, int value) {
    return makeQuad("=", intToStringVal(value), "_", q.result);
}

// fold one quad if both args are int constants
bool tryFoldOneQuad(const Quad& q, Quad& outQ) {
    if (!isFoldOp(q.op)) return false;
    if (!isIntString(q.arg1)) return false;
    if (!isIntString(q.arg2)) return false;
    int a = stringToIntVal(q.arg1);
    int b = stringToIntVal(q.arg2);
    int res = 0;
    if (!evalFoldInt(q.op, a, b, res)) return false;
    outQ = foldQuadToAssign(q, res);
    return true;
}

// pass 1: constant folding
// t1 = 2 + 3  ->  t1 = 5
void applyConstantFolding() {
    vector<Quad> out;
    int folded = 0;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad foldedQ;
        if (tryFoldOneQuad(quads[i], foldedQ)) {
            out.push_back(foldedQ);
            folded = folded + 1;
        } else {
            out.push_back(quads[i]);
        }
    }
    quads = out;
    cout << "constant folding changed " << folded << " quads" << endl;
}

// temps look like t1, t2...
bool isTempName(const string& s) {
    if (s.size() < 2) return false;
    if (s[0] != 't') return false;
    for (int i = 1; i < (int)s.size(); i++) {
        if (!isDigitChar(s[i])) return false;
    }
    return true;
}

// pass 2 helper: identity rules (x+0, x*1, x*0, x/1, x=x)
bool tryAlgebraicOneQuad(const Quad& q, Quad& outQ) {
    if (q.op == "+") {
        if (q.arg2 == "0") {
            outQ = makeQuad("=", q.arg1, "_", q.result);
            return true;
        }
        if (q.arg1 == "0") {
            outQ = makeQuad("=", q.arg2, "_", q.result);
            return true;
        }
    }
    if (q.op == "-") {
        if (q.arg2 == "0") {
            outQ = makeQuad("=", q.arg1, "_", q.result);
            return true;
        }
    }
    if (q.op == "*") {
        if (q.arg2 == "1") {
            outQ = makeQuad("=", q.arg1, "_", q.result);
            return true;
        }
        if (q.arg1 == "1") {
            outQ = makeQuad("=", q.arg2, "_", q.result);
            return true;
        }
        if (q.arg1 == "0" || q.arg2 == "0") {
            outQ = makeQuad("=", "0", "_", q.result);
            return true;
        }
    }
    if (q.op == "/") {
        if (q.arg2 == "1") {
            outQ = makeQuad("=", q.arg1, "_", q.result);
            return true;
        }
    }
    // x = x does nothing
    if (q.op == "=") {
        if (q.arg1 == q.result) {
            outQ = makeQuad("nop", "_", "_", "_");
            return true;
        }
    }
    return false;
}

// pass 2: algebraic simplify
void applyAlgebraicSimplify() {
    vector<Quad> out;
    int changed = 0;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad simp;
        if (tryAlgebraicOneQuad(quads[i], simp)) {
            if (simp.op == "nop") {
                changed = changed + 1;
            } else {
                out.push_back(simp);
                changed = changed + 1;
            }
        } else {
            out.push_back(quads[i]);
        }
    }
    quads = out;
    cout << "algebraic simplify changed " << changed << " quads" << endl;
}

// not used anywhere
string replaceIfCopy(string name, const string& from, const string& to) {
    if (name == from) return to;
    return name;
}

// pass 3: copy peephole
// t1 = x ; y = t1  ->  y = x
void applyCopyPeephole() {
    vector<Quad> out;
    int changed = 0;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad q = quads[i];

        // peephole case 1: temp copy followed by assignment
        // look ahead
        if (q.op == "=" && isTempName(q.arg1) && i + 1 < (int)quads.size()) {
            Quad next = quads[i + 1];
            if (next.op == "=" && next.arg1 == q.result && next.arg2 == "_") {
                Quad merged = makeQuad("=", q.arg1, "_", next.result);
                out.push_back(merged);
                i = i + 1;
                changed = changed + 1;
                continue;
            }
        }

        // peephole case 2: previous quad was t = src, use src directly
        // look back, replace temp with its source
        if (i > 0 && out.size() > 0) {
            Quad prev = out[out.size() - 1];
            if (prev.op == "=" && prev.arg2 == "_" && isTempName(prev.result)) {
                string t = prev.result;
                string src = prev.arg1;
                bool used = false;
                if (q.arg1 == t || q.arg2 == t || (q.result == t && q.op != "=")) used = true;
                if (q.op == "=" && q.arg1 == t) {
                    q.arg1 = src;
                    out.pop_back();
                    out.push_back(q);
                    changed = changed + 1;
                    continue;
                }
                if (used && q.arg1 == t) {
                    q.arg1 = src;
                    changed = changed + 1;
                }
                if (used && q.arg2 == t) {
                    q.arg2 = src;
                    changed = changed + 1;
                }
            }
        }

        out.push_back(q);
    }
    quads = out;
    cout << "copy peephole changed " << changed << " quads" << endl;
}

// used-name list helpers for dead code pass
bool nameInList(const vector<string>& list, const string& name) {
    for (int i = 0; i < (int)list.size(); i++) {
        if (list[i] == name) return true;
    }
    return false;
}

void markUsedName(vector<string>& used, const string& name) {
    if (name.size() == 0) return;
    if (name == "_") return;
    if (!nameInList(used, name)) used.push_back(name);
}

// these must never be deleted
bool quadHasSideEffect(const Quad& q) {
    if (q.op == "print") return true;
    if (q.op == "input") return true;
    if (q.op == "return") return true;
    if (q.op == "[]=") return true;
    if (q.op == "ifFalse") return true;
    if (q.op == "goto") return true;
    if (q.op == "Label") return true;
    return false;
}

// true if quad just defines a temp (dce candidate)
bool quadDefinesTemp(const Quad& q, string& tempName) {
    if (quadHasSideEffect(q)) return false;
    if (q.op == "nop") return false;
    if (isTempName(q.result)) {
        tempName = q.result;
        return true;
    }
    return false;
}

// collect every name that gets read
// real variables are always kept alive
void collectUsedNames(vector<string>& used) {
    used.clear();
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad q = quads[i];
        markUsedName(used, q.arg1);
        markUsedName(used, q.arg2);
        if (q.op == "[]=" || q.op == "print" || q.op == "input" || q.op == "return" ||
            q.op == "ifFalse" || q.op == "goto" || q.op == "Label") {
            markUsedName(used, q.result);
        }
        if (q.op == "=" && !isTempName(q.result)) {
            markUsedName(used, q.result);
        }
        if (q.op != "=" && q.op != "=[]" && !quadHasSideEffect(q) && !isTempName(q.result)) {
            markUsedName(used, q.result);
        }
    }
}

// true if some quad reads this name
bool isUsedName(const vector<string>& used, const string& name) {
    return nameInList(used, name);
}

// remove leftover nop quads
void removeNopQuads() {
    vector<Quad> out;
    for (int i = 0; i < (int)quads.size(); i++) {
        if (quads[i].op == "nop") continue;
        out.push_back(quads[i]);
    }
    quads = out;
}

// pass 4: drop unused temps
// loops because removing one quad can kill another temp
void applyDeadTempRemoval() {
    int totalRemoved = 0;
    bool changed = true;
    // repeat until nothing more can be removed
    while (changed) {
        changed = false;
        // find names that are still read
        vector<string> used;
        collectUsedNames(used);
        vector<Quad> out;
        for (int i = 0; i < (int)quads.size(); i++) {
            string tname = "";
            // temp never read -> drop it
            if (quadDefinesTemp(quads[i], tname)) {
                if (!isUsedName(used, tname)) {
                    totalRemoved = totalRemoved + 1;
                    changed = true;
                    continue;
                }
            }
            if (quads[i].op == "nop") {
                totalRemoved = totalRemoved + 1;
                changed = true;
                continue;
            }
            out.push_back(quads[i]);
        }
        quads = out;
    }
    removeNopQuads();
    cout << "dead temp removal dropped " << totalRemoved << " quads" << endl;
}

// run all passes
void runOptimizerHooks() {
    applyConstantFolding();
    applyAlgebraicSimplify();
    applyCopyPeephole();
    applyDeadTempRemoval();
}

// stage title
void printPhaseBanner() {
    cout << "Citu Optimizer 1 - commit 6" << endl;
}

// 0 if ir is empty (codegen probably not run)
int loadIrOrFail(const string& inputFile) {
    cout << "reading: " << inputFile << endl;
    loadQuadsFromIr(inputFile);
    if (quadCount() == 0) {
        cout << "no quads (run codegen first)" << endl;
        return 0;
    }
    return 1;
}

// save optimized quads
void writeOptIr(const string& outputFile) {
    copyQuadsToOptFile(outputFile);
    cout << "wrote " << outputFile << " (" << quadCount() << " quads)" << endl;
}

// shows how many quads the passes removed
void printQuadCountSummary(int beforeCount, int afterCount) {
    int dropped = beforeCount - afterCount;
    cout << "quad count before: " << beforeCount << endl;
    cout << "quad count after: " << afterCount << endl;
    cout << "quads removed: " << dropped << endl;
}

// ir.txt -> optimize -> ir_opt.txt
// returns 1 if no input so citu menu knows it failed
int main() {
    // files for this stage
    string inputFile = "build/ir.txt";
    string outputFile = "build/ir_opt.txt";
    int beforeCount = 0;
    int afterCount = 0;

    printPhaseBanner();
    if (loadIrOrFail(inputFile) == 0) {
        return 1;
    }

    // remember size so we can print the difference
    beforeCount = quadCount();
    cout << "before:" << endl;
    printAllQuads(quads);

    // run the 4 passes in order
    runOptimizerHooks();

    afterCount = quadCount();
    cout << "after:" << endl;
    printAllQuads(quads);
    printQuadCountSummary(beforeCount, afterCount);
    writeOptIr(outputFile);

    return 0;
}
