// Intermediate code generator for citu (last stage after lexer + semantic)
// Reads tokens.txt and makes three address code as quads: (op, arg1, arg2, result)
// Unused slots are "_". Output goes to ir.txt and the console
// No parse tree, it's just recursive descent straight on the tokens

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

// one 3-address instruction, e.g. (+, a, b, t1)
struct Quad {
    string op;
    string arg1;
    string arg2;
    string result;
};

struct Tok {
    int line;
    string type;
    string lex;
};

// left side of an assignment
// base can have dots (a.b), index is the temp/value of [idx]
struct LVal {
    string base;
    string index;
    bool isArr;
};

// globals
// break/cont stacks hold jump labels of the loops we're inside
vector<Quad> quads;
vector<Tok> toks;
vector<string> breakStack;
vector<string> contStack;
int tempCount = 0;
int labelCount = 0;
int pos = 0;

// quad helpers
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
    breakStack.clear();
    contStack.clear();
    tempCount = 0;
    labelCount = 0;
}

int quadCount() {
    return (int)quads.size();
}

// everything else goes through this
void emitQuad(string op, string arg1, string arg2, string result) {
    quads.push_back(makeQuad(op, arg1, arg2, result));
}

// shortcuts for common quads
void emitBinary(string op, string a, string b, string res) {
    emitQuad(op, a, b, res);
}

void emitAssign(string src, string dst) {
    emitQuad("=", src, "_", dst);
}

void emitLabel(string lab) {
    emitQuad("Label", lab, "_", "_");
}

// jump to lab when cond is false (used by if/while)
void emitIfFalse(string cond, string lab) {
    emitQuad("ifFalse", cond, "_", lab);
}

void emitGoto(string lab) {
    emitQuad("goto", lab, "_", "_");
}

// loop label stacks (for nikal / jari)
void pushLoopLabels(string contLab, string breakLab) {
    contStack.push_back(contLab);
    breakStack.push_back(breakLab);
}

void popLoopLabels() {
    if (contStack.size() > 0) contStack.pop_back();
    if (breakStack.size() > 0) breakStack.pop_back();
}

// "" if not inside a loop
string currentBreakLabel() {
    if (breakStack.size() == 0) return "";
    return breakStack[breakStack.size() - 1];
}

string currentContLabel() {
    if (contStack.size() == 0) return "";
    return contStack[contStack.size() - 1];
}

void emitArrayLoad(string arr, string idx, string dst) {
    emitQuad("=[]", arr, idx, dst);
}

void emitArrayStore(string arr, string idx, string val) {
    emitQuad("[]=", arr, idx, val);
}

void emitReturn(string val) {
    emitQuad("return", val, "_", "_");
}

// does nothing outside a loop
void emitBreak() {
    string lab = currentBreakLabel();
    if (lab != "") emitGoto(lab);
}

void emitContinue() {
    string lab = currentContLabel();
    if (lab != "") emitGoto(lab);
}

// temps (t1, t2..) and labels (L1, L2..)
string makeTempName() {
    tempCount = tempCount + 1;
    string t = "t";
    t = t + to_string(tempCount);
    return t;
}

string makeLabelName() {
    labelCount = labelCount + 1;
    string L = "L";
    L = L + to_string(labelCount);
    return L;
}

string newTemp() {
    return makeTempName();
}

string newLabel() {
    return makeLabelName();
}

// printing / writing ir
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

// console output
void printOneQuad(const Quad& q) {
    cout << quadToLine(q) << endl;
}

void printAllQuads() {
    cout << "=== IR quads (" << quadCount() << ") ===" << endl;
    for (int i = 0; i < (int)quads.size(); i++) {
        cout << i << ": ";
        printOneQuad(quads[i]);
    }
}

// save quads to ir.txt
void writeIrFile(const string& path) {
    ofstream fout(path.c_str());
    if (!fout.is_open()) {
        cout << "cant write " << path << endl;
        return;
    }
    for (int i = 0; i < (int)quads.size(); i++) {
        fout << quadToLine(quads[i]) << "\n";
    }
    fout.close();
}

// token reading (same as semantic.cpp)
string trimSpaces(string s) {
    while (s.size() > 0 && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (s.size() > 0 && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

// line looks like <line, type, lexeme>, only split on first 2 commas
bool parseTokenLine(const string& line, Tok& out) {
    if (line.size() < 5) return false;
    if (line[0] != '<') return false;
    if (line[line.size() - 1] != '>') return false;
    string inside = line.substr(1, line.size() - 2);
    int c1 = -1;
    int c2 = -1;
    for (int i = 0; i < (int)inside.size(); i++) {
        if (inside[i] == ',') {
            if (c1 == -1) c1 = i;
            else if (c2 == -1) {
                c2 = i;
                break;
            }
        }
    }
    if (c1 < 0 || c2 < 0) return false;
    string a = trimSpaces(inside.substr(0, c1));
    string b = trimSpaces(inside.substr(c1 + 1, c2 - c1 - 1));
    string c = trimSpaces(inside.substr(c2 + 1));
    out.line = 0;
    for (int i = 0; i < (int)a.size(); i++) {
        if (a[i] >= '0' && a[i] <= '9') out.line = out.line * 10 + (a[i] - '0');
    }
    out.type = b;
    out.lex = c;
    return true;
}

vector<Tok> readTokensFile(const string& path) {
    vector<Tok> result;
    ifstream fin(path.c_str());
    if (!fin.is_open()) {
        cout << "cant open " << path << endl;
        return result;
    }
    string line;
    while (getline(fin, line)) {
        if (line.size() == 0) continue;
        Tok t;
        if (parseTokenLine(line, t)) result.push_back(t);
    }
    fin.close();
    return result;
}

// token cursor helpers
bool atEnd() {
    return pos >= (int)toks.size();
}

// fake EOF token when out of range
Tok cur() {
    if (atEnd()) {
        Tok t;
        t.line = -1;
        t.type = "EOF";
        t.lex = "";
        return t;
    }
    return toks[pos];
}

Tok look(int n) {
    if (pos + n >= (int)toks.size()) {
        Tok t;
        t.line = -1;
        t.type = "EOF";
        t.lex = "";
        return t;
    }
    return toks[pos + n];
}

Tok eat() {
    Tok t = cur();
    if (!atEnd()) pos++;
    return t;
}

// khali = void
bool isTypeTok(const string& t) {
    if (t == "KEYWORD_INT") return true;
    if (t == "KEYWORD_FLOAT") return true;
    if (t == "KEYWORD_CHAR") return true;
    if (t == "KEYWORD_KHALI") return true;
    return false;
}

// operator tokens we turn into quads
bool isBinOpTok(const string& t) {
    if (t == "OP_PLUS") return true;
    if (t == "OP_MINUS") return true;
    if (t == "OP_MUL") return true;
    if (t == "OP_DIV") return true;
    if (t == "OP_EQ") return true;
    if (t == "OP_NEQ") return true;
    if (t == "OP_LT") return true;
    if (t == "OP_GT") return true;
    if (t == "OP_LTE") return true;
    if (t == "OP_GTE") return true;
    return false;
}

// token type -> operator symbol
string binOpLex(const string& t) {
    if (t == "OP_PLUS") return "+";
    if (t == "OP_MINUS") return "-";
    if (t == "OP_MUL") return "*";
    if (t == "OP_DIV") return "/";
    if (t == "OP_EQ") return "==";
    if (t == "OP_NEQ") return "!=";
    if (t == "OP_LT") return "<";
    if (t == "OP_GT") return ">";
    if (t == "OP_LTE") return "<=";
    if (t == "OP_GTE") return ">=";
    return "?";
}

// forward decls (they call each other)
string genExpr();
string genFactor();

// expressions
// parses a / a.b / a[expr]. The index expr is generated right away
// so its temps come out before the load/store
LVal parseLVal() {
    LVal v;
    v.base = "";
    v.index = "";
    v.isArr = false;
    if (cur().type != "IDENTIFIER") return v;
    v.base = cur().lex;
    eat();
    while (cur().type == "PUNCT_DOT" || cur().type == "PUNCT_LBRACK") {
        if (cur().type == "PUNCT_DOT") {
            eat();
            if (cur().type == "IDENTIFIER") {
                v.base = v.base + "." + cur().lex;
                eat();
            }
        } else {
            eat();
            v.index = genExpr();
            v.isArr = true;
            if (cur().type == "PUNCT_RBRACK") eat();
        }
    }
    return v;
}

// plain var gives its name, array element gets loaded into a temp
string loadLVal(LVal v) {
    if (v.base == "") return "_";
    if (v.isArr) {
        string t = newTemp();
        emitArrayLoad(v.base, v.index, t);
        return t;
    }
    return v.base;
}

void storeLVal(LVal v, string rhs) {
    if (v.base == "") return;
    if (v.isArr) {
        emitArrayStore(v.base, v.index, rhs);
    } else {
        emitAssign(rhs, v.base);
    }
}

string genLValueName() {
    LVal v = parseLVal();
    return loadLVal(v);
}

// number, string, var, or (expr). Returns the operand text
string genFactor() {
    if (cur().type == "NUM_LITERAL" || cur().type == "FLOAT_LITERAL") {
        string v = cur().lex;
        eat();
        return v;
    }
    if (cur().type == "STR_LITERAL") {
        string v = "\"" + cur().lex + "\"";
        eat();
        return v;
    }
    if (cur().type == "IDENTIFIER") {
        LVal v = parseLVal();
        return loadLVal(v);
    }
    if (cur().type == "PUNCT_LPAREN") {
        eat();
        string v = genExpr();
        if (cur().type == "PUNCT_RPAREN") eat();
        return v;
    }
    return "_";
}

// left to right, NO precedence (a + b * c is just (a+b)*c)
// each operator makes a new temp
string genExpr() {
    string left = genFactor();
    while (isBinOpTok(cur().type)) {
        string op = binOpLex(cur().type);
        eat();
        string right = genFactor();
        string t = newTemp();
        emitBinary(op, left, right, t);
        left = t;
    }
    return left;
}

// statements
// declarations dont make code so just skip them
void skipDecl() {
    if (isTypeTok(cur().type)) {
        eat();
        if (cur().type == "IDENTIFIER") eat();
        if (cur().type == "PUNCT_LBRACK") {
            while (!atEnd() && cur().type != "PUNCT_SEMI" && cur().type != "PUNCT_SHRO") eat();
        }
        // function header, skip params
        if (cur().type == "PUNCT_LPAREN") {
            while (!atEnd() && cur().type != "PUNCT_RPAREN") eat();
            if (cur().type == "PUNCT_RPAREN") eat();
        }
        if (cur().type == "PUNCT_SEMI") eat();
        return;
    }
    if (cur().type == "KEYWORD_DHANCHA") {
        while (!atEnd() && cur().type != "PUNCT_SEMI" && cur().type != "PUNCT_KHATAM") eat();
        if (cur().type == "PUNCT_KHATAM") eat();
        if (cur().type == "PUNCT_SEMI") eat();
        return;
    }
}

// not used anymore, genStatement does this inline with backtracking
void genAssignmentFromCurrentId() {
    LVal lhs = parseLVal();
    if (cur().type != "OP_MEDALO") return;
    eat();
    string rhs = genExpr();
    storeLVal(lhs, rhs);
    if (cur().type == "PUNCT_SEMI") eat();
}

void skipUntilSemi() {
    while (!atEnd() && cur().type != "PUNCT_SEMI") eat();
    if (cur().type == "PUNCT_SEMI") eat();
}

// print / input quads
void emitPrint(string val) {
    emitQuad("print", val, "_", "_");
}

void emitInput(string dst) {
    emitQuad("input", "_", "_", dst);
}

// dikhao = print, one print quad per arg
void genDikhao() {
    eat();
    if (cur().type == "PUNCT_LPAREN") eat();
    while (!atEnd() && cur().type != "PUNCT_RPAREN") {
        if (cur().type == "PUNCT_COMMA") {
            eat();
            continue;
        }
        if (cur().type == "STR_LITERAL") {
            string v = "\"" + cur().lex + "\"";
            eat();
            emitPrint(v);
            continue;
        }
        string v = genExpr();
        emitPrint(v);
    }
    if (cur().type == "PUNCT_RPAREN") eat();
    if (cur().type == "PUNCT_SEMI") eat();
}

// poocho = input
void genPoocho() {
    eat();
    if (cur().type == "PUNCT_LPAREN") eat();
    string dst = "_";
    if (cur().type == "IDENTIFIER") {
        dst = genLValueName();
    }
    emitInput(dst);
    if (cur().type == "PUNCT_RPAREN") eat();
    if (cur().type == "PUNCT_SEMI") eat();
}

void genStatement();

// stops at khatam (}) or soorat / baqi (switch stuff)
void genBlockUntilKhatam() {
    while (!atEnd() && cur().type != "PUNCT_KHATAM" &&
           cur().type != "KEYWORD_SOORAT" && cur().type != "KEYWORD_BAQI") {
        genStatement();
    }
}

// agar = if, warna = else
// cond, ifFalse Lelse, then block, [goto Lend, Lelse, else block, Lend] or just Lelse
void genAgar() {
    eat();
    if (cur().type == "PUNCT_LPAREN") eat();
    string cond = genExpr();
    if (cur().type == "PUNCT_RPAREN") eat();
    if (cur().type == "PUNCT_SHRO") eat();

    string Lelse = newLabel();
    string Lend = newLabel();
    emitIfFalse(cond, Lelse);
    genBlockUntilKhatam();
    if (cur().type == "PUNCT_KHATAM") eat();

    if (cur().type == "KEYWORD_WARNA") {
        emitGoto(Lend);
        emitLabel(Lelse);
        eat();
        if (cur().type == "PUNCT_SHRO") eat();
        genBlockUntilKhatam();
        if (cur().type == "PUNCT_KHATAM") eat();
        emitLabel(Lend);
    } else {
        emitLabel(Lelse);
    }
}

// jabtak = while
// Lstart, cond, ifFalse Lend, body, goto Lstart, Lend
// start label has to be emitted before the condition so it gets re-evaluated
void genJabtak() {
    string Lstart = newLabel();
    string Lend = newLabel();
    pushLoopLabels(Lstart, Lend);
    emitLabel(Lstart);

    eat();
    if (cur().type == "PUNCT_LPAREN") eat();
    string cond = genExpr();
    if (cur().type == "PUNCT_RPAREN") eat();
    if (cur().type == "PUNCT_SHRO") eat();

    emitIfFalse(cond, Lend);
    genBlockUntilKhatam();
    if (cur().type == "PUNCT_KHATAM") eat();

    emitGoto(Lstart);
    emitLabel(Lend);
    popLoopLabels();
}

// nikal = break
void genNikal() {
    eat();
    emitBreak();
    if (cur().type == "PUNCT_SEMI") eat();
}

// jari = continue
void genJari() {
    eat();
    emitContinue();
    if (cur().type == "PUNCT_SEMI") eat();
}

// wapis = return (value is optional)
void genWapis() {
    eat();
    string val = "_";
    if (cur().type != "PUNCT_SEMI" && !atEnd()) {
        val = genExpr();
    }
    emitReturn(val);
    if (cur().type == "PUNCT_SEMI") eat();
}

// main dispatcher, picks generator by current token
// identifier: try as assignment, if no medalo follows go back and eat 1 token
// (so we always move forward). Unknown tokens like braces just get eaten
void genStatement() {
    // declarations make no code
    if (isTypeTok(cur().type) || cur().type == "KEYWORD_DHANCHA") {
        skipDecl();
        return;
    }
    // keyword statements
    if (cur().type == "KEYWORD_DIKHAO") {
        genDikhao();
        return;
    }
    if (cur().type == "KEYWORD_POOCHO") {
        genPoocho();
        return;
    }
    if (cur().type == "KEYWORD_AGAR") {
        genAgar();
        return;
    }
    if (cur().type == "KEYWORD_JABTAK") {
        genJabtak();
        return;
    }
    if (cur().type == "KEYWORD_NIKAL") {
        genNikal();
        return;
    }
    if (cur().type == "KEYWORD_JARI") {
        genJari();
        return;
    }
    if (cur().type == "KEYWORD_WAPIS") {
        genWapis();
        return;
    }
    // assignment, otherwise rewind and skip the identifier
    if (cur().type == "IDENTIFIER") {
        int save = pos;
        LVal maybe = parseLVal();
        if (cur().type == "OP_MEDALO") {
            eat();
            string rhs = genExpr();
            storeLVal(maybe, rhs);
            if (cur().type == "PUNCT_SEMI") eat();
            return;
        }
        pos = save;
        eat();
        return;
    }
    eat();
}

// reset state and generate statement by statement
void generateFromTokens() {
    clearQuads();
    pos = 0;
    while (!atEnd()) {
        genStatement();
    }
}

int main() {
    string inputFile = "build/tokens.txt";
    string outputFile = "build/ir.txt";

    cout << "Citu Code Gen 1 - commit 5" << endl;
    cout << "reading: " << inputFile << endl;

    // load tokens, generate, save
    toks = readTokensFile(inputFile);
    if (toks.size() == 0) {
        cout << "no tokens (run lexer first)" << endl;
        return 1;
    }

    generateFromTokens();
    printAllQuads();
    writeIrFile(outputFile);

    cout << "wrote " << outputFile << endl;
    return 0;
}
