// optimize cpp is the optimizer stage of the citu compiler pipeline
// pipeline order is lexer then parser then semantic then codegen then optimize then exe gen
// this program reads the raw quads that codegen wrote into the ir text file
// then it runs a few small passes folding algebra peephole and dead code removal
// then it writes the smaller quad list into the ir opt text file for exe gen to read
// each quad is four things op arg1 arg2 result like three address code

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

// one line of three address code
// op is the operation arg1 and arg2 are the inputs result is where the answer goes
// unused slots are filled with an underscore string
struct Quad {
    string op;
    string arg1;
    string arg2;
    string result;
};

// global list that holds the whole program as quads while we optimize
vector<Quad> quads;

// small helper to build a quad from four strings so we dont repeat field assigns
Quad makeQuad(string op, string arg1, string arg2, string result) {
    Quad q;
    q.op = op;
    q.arg1 = arg1;
    q.arg2 = arg2;
    q.result = result;
    return q;
}

// empties the global quad list before loading a new file
void clearQuads() {
    quads.clear();
}

// how many quads we have right now used for before and after counts
int quadCount() {
    return (int)quads.size();
}

// push one quad at the end of the global list
void addQuad(Quad q) {
    quads.push_back(q);
}

// removes spaces tabs from the front and spaces tabs and carriage return from the back
// the carriage return part is for windows line endings
string trimSpaces(string s) {
    while (s.size() > 0 && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (s.size() > 0 && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

// turns a quad back into text form with brackets and commas
// this is the same format codegen wrote so the next stage can parse it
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

// reads one text line and fills a quad
// returns false if the line does not look like a quad so caller can skip it
// logic is strip the outer brackets then split on commas and trim each piece
// must end up with exactly four pieces
bool parseQuadLine(const string& line, Quad& out) {
    // too short or missing brackets means not a quad
    if (line.size() < 5) return false;
    if (line[0] != '(') return false;
    if (line[line.size() - 1] != ')') return false;

    // inside is the line without first and last char
    string inside = line.substr(1, line.size() - 2);
    vector<string> parts;
    string cur = "";
    // walk char by char and cut a new part at every comma
    for (int i = 0; i < (int)inside.size(); i++) {
        if (inside[i] == ',') {
            parts.push_back(trimSpaces(cur));
            cur = "";
        } else {
            cur = cur + inside[i];
        }
    }
    // last part has no comma after it so push it here
    parts.push_back(trimSpaces(cur));
    if (parts.size() != 4) return false;

    out.op = parts[0];
    out.arg1 = parts[1];
    out.arg2 = parts[2];
    out.result = parts[3];
    return true;
}

// opens the ir file and returns all valid quads in order
// blank lines and bad lines are ignored
// if file is missing we print a message and return an empty list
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

// writes a list of quads to a file one quad per line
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

// debug print of all quads with their index so we can see before and after
void printAllQuads(const vector<Quad>& list) {
    cout << "=== quads (" << list.size() << ") ===" << endl;
    for (int i = 0; i < (int)list.size(); i++) {
        cout << i << ": " << quadToLine(list[i]) << endl;
    }
}

// read the ir file into the global quads list
void loadQuadsFromIr(const string& path) {
    clearQuads();
    vector<Quad> loaded = readIrFile(path);
    for (int i = 0; i < (int)loaded.size(); i++) {
        addQuad(loaded[i]);
    }
}

// dumps the global quads into the optimized output file
void copyQuadsToOptFile(const string& path) {
    writeIrFile(path, quads);
}

// true if char is a digit zero to nine
bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

// checks if a string is a number like 12 or minus 5 or 3 point 5
// allows one optional sign at front and at most one dot and needs at least one digit
bool isNumberString(const string& s) {
    if (s.size() == 0) return false;
    int i = 0;
    if (s[0] == '-' || s[0] == '+') i = 1;
    // just a sign alone is not a number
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

// integer only check so numbers with a dot are rejected
// folding only works on ints because we use int math
bool isIntString(const string& s) {
    if (!isNumberString(s)) return false;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] == '.') return false;
    }
    return true;
}

// converts an int string to a real int by hand with sign handling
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

// int back to string for writing the folded constant into a quad
string intToStringVal(int n) {
    return to_string(n);
}

// which operators we know how to fold at compile time
// math ops and comparison ops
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

// actually computes a op b and puts it in the out value
// comparisons give 1 for true and 0 for false same as c
// divide by zero returns false so we leave that quad alone and let runtime deal with it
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

// builds the replacement quad after folding
// it is a plain assign of the computed number into the same result name
Quad foldQuadToAssign(const Quad& q, int value) {
    return makeQuad("=", intToStringVal(value), "_", q.result);
}

// tries to fold one quad
// only works when op is foldable and both args are int constants
// returns true and fills the out quad if it folded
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

// pass one constant folding
// constant folding turns two number ops into one assign so later code is smaller
// example t1 gets 2 plus 3 becomes t1 gets 5 done at compile time not runtime
// we build a new list and swap it in at the end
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

// temp names made by codegen look like t1 t2 t3 so letter t then only digits
// we use this to know which results are safe to delete if unused
bool isTempName(const string& s) {
    if (s.size() < 2) return false;
    if (s[0] != 't') return false;
    for (int i = 1; i < (int)s.size(); i++) {
        if (!isDigitChar(s[i])) return false;
    }
    return true;
}

// strength reduction style identity rules
// x plus 0 is x and 0 plus x is x
// x minus 0 is x
// x times 1 is x and x times 0 is 0
// x divide 1 is x
// and an assign of a thing to itself becomes a nop
// all of them turn into a simple assign which is cheaper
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
        // anything times zero is zero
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
    // x gets x does nothing so mark it as nop and drop it later
    if (q.op == "=") {
        if (q.arg1 == q.result) {
            outQ = makeQuad("nop", "_", "_", "_");
            return true;
        }
    }
    return false;
}

// pass two algebraic simplify
// goes over all quads and applies the identity rules above
// nop results are not copied to the new list so they just vanish
void applyAlgebraicSimplify() {
    vector<Quad> out;
    int changed = 0;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad simp;
        if (tryAlgebraicOneQuad(quads[i], simp)) {
            if (simp.op == "nop") {
                // dropped quad so we just count it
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

// tiny helper that swaps a name if it matches from
// not really used by the passes but kept around
string replaceIfCopy(string name, const string& from, const string& to) {
    if (name == from) return to;
    return name;
}

// pass three copy peephole
// peephole means we look at a small window of neighbouring quads
// case one is t1 gets x then y gets t1 so we merge into y gets x using next quad
// case two is the previous kept quad is t gets src and the current quad uses t
// then we replace the use of t with src directly so the temp copy can die later
// this is copy propagation done in a very simple local way
void applyCopyPeephole() {
    vector<Quad> out;
    int changed = 0;
    for (int i = 0; i < (int)quads.size(); i++) {
        Quad q = quads[i];

        // case one look ahead at the next quad
        if (q.op == "=" && isTempName(q.arg1) && i + 1 < (int)quads.size()) {
            Quad next = quads[i + 1];
            if (next.op == "=" && next.arg1 == q.result && next.arg2 == "_") {
                Quad merged = makeQuad("=", q.arg1, "_", next.result);
                out.push_back(merged);
                // skip the next quad because we already merged it
                i = i + 1;
                changed = changed + 1;
                continue;
            }
        }

        // case two look back at the last quad we kept
        if (i > 0 && out.size() > 0) {
            Quad prev = out[out.size() - 1];
            if (prev.op == "=" && prev.arg2 == "_" && isTempName(prev.result)) {
                string t = prev.result;
                string src = prev.arg1;
                bool used = false;
                // used flag says the current quad reads the temp
                if (q.arg1 == t || q.arg2 == t || (q.result == t && q.op != "=")) used = true;
                // simple copy of the temp so replace and remove the previous quad
                if (q.op == "=" && q.arg1 == t) {
                    q.arg1 = src;
                    out.pop_back();
                    out.push_back(q);
                    changed = changed + 1;
                    continue;
                }
                // otherwise just swap the temp for the source in the args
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

// linear search to see if a name is already in a string list
bool nameInList(const vector<string>& list, const string& name) {
    for (int i = 0; i < (int)list.size(); i++) {
        if (list[i] == name) return true;
    }
    return false;
}

// adds a name to the used list if its real and not already there
// empty names and the underscore filler are skipped
void markUsedName(vector<string>& used, const string& name) {
    if (name.size() == 0) return;
    if (name == "_") return;
    if (!nameInList(used, name)) used.push_back(name);
}

// side effect quads must never be deleted even if nothing reads their result
// print input return array store jumps and labels all change program behaviour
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

// says if this quad only defines a temp and has no side effect
// those are the candidates for dead code removal
// the temp name goes out in the temp name arg
bool quadDefinesTemp(const Quad& q, string& tempName) {
    if (quadHasSideEffect(q)) return false;
    if (q.op == "nop") return false;
    if (isTempName(q.result)) {
        tempName = q.result;
        return true;
    }
    return false;
}

// first half of dead code elimination
// collects every name that is read somewhere in the program
// args are always reads
// for some ops the result slot is also a read like print or label or jump targets
// results that are real variables not temps are kept alive because the program may use them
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
        // assign into a normal variable keeps that variable alive
        if (q.op == "=" && !isTempName(q.result)) {
            markUsedName(used, q.result);
        }
        // same idea for math into a normal variable
        if (q.op != "=" && q.op != "=[]" && !quadHasSideEffect(q) && !isTempName(q.result)) {
            markUsedName(used, q.result);
        }
    }
}

// wrapper so the dead code code reads nicer
bool isUsedName(const vector<string>& used, const string& name) {
    return nameInList(used, name);
}

// throws away any leftover nop quads
void removeNopQuads() {
    vector<Quad> out;
    for (int i = 0; i < (int)quads.size(); i++) {
        if (quads[i].op == "nop") continue;
        out.push_back(quads[i]);
    }
    quads = out;
}

// pass four dead code elimination for temps
// dce removes quads whose temp result is never read anywhere
// we loop until nothing changes because deleting one quad can make another temp dead
// example t1 gets a plus b then t2 gets t1 times 2 and t2 is never used
// first t2 quad dies then t1 quad is dead on the next round
void applyDeadTempRemoval() {
    int totalRemoved = 0;
    bool changed = true;
    while (changed) {
        changed = false;
        vector<string> used;
        collectUsedNames(used);
        vector<Quad> out;
        for (int i = 0; i < (int)quads.size(); i++) {
            string tname = "";
            if (quadDefinesTemp(quads[i], tname)) {
                // temp is never read so drop this quad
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

// runs all optimizer passes in a fixed order
// fold first so constants appear then algebra then copy peephole then dce cleans leftovers
void runOptimizerHooks() {
    applyConstantFolding();
    applyAlgebraicSimplify();
    applyCopyPeephole();
    applyDeadTempRemoval();
}

// prints which phase this is so the menu output is easy to follow
void printPhaseBanner() {
    cout << "Citu Optimizer 1 - commit 6" << endl;
}

// loads the input ir and returns 0 if nothing was read
// empty ir usually means codegen was not run first
int loadIrOrFail(const string& inputFile) {
    cout << "reading: " << inputFile << endl;
    loadQuadsFromIr(inputFile);
    if (quadCount() == 0) {
        cout << "no quads (run codegen first)" << endl;
        return 0;
    }
    return 1;
}

// saves the optimized quads and prints how many were written
void writeOptIr(const string& outputFile) {
    copyQuadsToOptFile(outputFile);
    cout << "wrote " << outputFile << " (" << quadCount() << " quads)" << endl;
}

// shows how much smaller the code got
void printQuadCountSummary(int beforeCount, int afterCount) {
    int dropped = beforeCount - afterCount;
    cout << "quad count before: " << beforeCount << endl;
    cout << "quad count after: " << afterCount << endl;
    cout << "quads removed: " << dropped << endl;
}

// main flow
// reads ir txt then prints quads then optimizes then prints again then writes ir opt txt
// returns 1 if there was no input so the citu menu knows this stage failed
int main() {
    string inputFile = "ir.txt";
    string outputFile = "ir_opt.txt";
    int beforeCount = 0;
    int afterCount = 0;

    printPhaseBanner();
    if (loadIrOrFail(inputFile) == 0) {
        return 1;
    }

    // remember the size before so we can report the difference
    beforeCount = quadCount();
    cout << "before:" << endl;
    printAllQuads(quads);

    runOptimizerHooks();

    afterCount = quadCount();
    cout << "after:" << endl;
    printAllQuads(quads);
    printQuadCountSummary(beforeCount, afterCount);
    writeOptIr(outputFile);

    return 0;
}
