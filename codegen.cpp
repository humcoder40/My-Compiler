#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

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

vector<Quad> quads;
vector<Tok> toks;
int tempCount = 0;
int labelCount = 0;
int pos = 0;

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
    tempCount = 0;
    labelCount = 0;
}

int quadCount() {
    return (int)quads.size();
}

void emitQuad(string op, string arg1, string arg2, string result) {
    quads.push_back(makeQuad(op, arg1, arg2, result));
}

void emitBinary(string op, string a, string b, string res) {
    emitQuad(op, a, b, res);
}

void emitAssign(string src, string dst) {
    emitQuad("=", src, "_", dst);
}

void emitLabel(string lab) {
    emitQuad("Label", lab, "_", "_");
}

void emitIfFalse(string cond, string lab) {
    emitQuad("ifFalse", cond, "_", lab);
}

void emitGoto(string lab) {
    emitQuad("goto", lab, "_", "_");
}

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

string trimSpaces(string s) {
    while (s.size() > 0 && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (s.size() > 0 && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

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

bool atEnd() {
    return pos >= (int)toks.size();
}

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

bool isTypeTok(const string& t) {
    if (t == "KEYWORD_INT") return true;
    if (t == "KEYWORD_FLOAT") return true;
    if (t == "KEYWORD_CHAR") return true;
    if (t == "KEYWORD_KHALI") return true;
    return false;
}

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

string genExpr();
string genFactor();

string genLValueName() {
    if (cur().type != "IDENTIFIER") return "";
    string name = cur().lex;
    eat();
    while (cur().type == "PUNCT_DOT" || cur().type == "PUNCT_LBRACK") {
        if (cur().type == "PUNCT_DOT") {
            eat();
            if (cur().type == "IDENTIFIER") {
                name = name + "." + cur().lex;
                eat();
            }
        } else {
            eat();
            string idx = genExpr();
            if (cur().type == "PUNCT_RBRACK") eat();
            string t = newTemp();
            emitQuad("=[]", name, idx, t);
            name = t;
        }
    }
    return name;
}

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
        return genLValueName();
    }
    if (cur().type == "PUNCT_LPAREN") {
        eat();
        string v = genExpr();
        if (cur().type == "PUNCT_RPAREN") eat();
        return v;
    }
    return "_";
}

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

void skipDecl() {
    if (isTypeTok(cur().type)) {
        eat();
        if (cur().type == "IDENTIFIER") eat();
        if (cur().type == "PUNCT_LBRACK") {
            while (!atEnd() && cur().type != "PUNCT_SEMI" && cur().type != "PUNCT_SHRO") eat();
        }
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

void genAssignmentFromCurrentId() {
    string lhs = genLValueName();
    if (cur().type != "OP_MEDALO") return;
    eat();
    string rhs = genExpr();
    emitAssign(rhs, lhs);
    if (cur().type == "PUNCT_SEMI") eat();
}

void skipUntilSemi() {
    while (!atEnd() && cur().type != "PUNCT_SEMI") eat();
    if (cur().type == "PUNCT_SEMI") eat();
}

void emitPrint(string val) {
    emitQuad("print", val, "_", "_");
}

void emitInput(string dst) {
    emitQuad("input", "_", "_", dst);
}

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

void genBlockUntilKhatam() {
    while (!atEnd() && cur().type != "PUNCT_KHATAM" &&
           cur().type != "KEYWORD_SOORAT" && cur().type != "KEYWORD_BAQI") {
        genStatement();
    }
}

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

void genJabtak() {
    string Lstart = newLabel();
    string Lend = newLabel();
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
}

void genNikalJariWapisSkip() {
    if (cur().type == "KEYWORD_NIKAL" || cur().type == "KEYWORD_JARI") {
        eat();
        if (cur().type == "PUNCT_SEMI") eat();
        return;
    }
    if (cur().type == "KEYWORD_WAPIS") {
        eat();
        if (cur().type != "PUNCT_SEMI") {
            genExpr();
        }
        if (cur().type == "PUNCT_SEMI") eat();
        return;
    }
}

void genStatement() {
    if (isTypeTok(cur().type) || cur().type == "KEYWORD_DHANCHA") {
        skipDecl();
        return;
    }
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
    if (cur().type == "KEYWORD_NIKAL" || cur().type == "KEYWORD_JARI" || cur().type == "KEYWORD_WAPIS") {
        genNikalJariWapisSkip();
        return;
    }
    if (cur().type == "IDENTIFIER" && look(1).type == "OP_MEDALO") {
        genAssignmentFromCurrentId();
        return;
    }
    if (cur().type == "IDENTIFIER") {
        int save = pos;
        string maybe = genLValueName();
        if (cur().type == "OP_MEDALO") {
            eat();
            string rhs = genExpr();
            emitAssign(rhs, maybe);
            if (cur().type == "PUNCT_SEMI") eat();
            return;
        }
        pos = save;
        eat();
        return;
    }
    eat();
}

void generateFromTokens() {
    clearQuads();
    pos = 0;
    while (!atEnd()) {
        genStatement();
    }
}

int main() {
    string inputFile = "tokens.txt";
    string outputFile = "ir.txt";

    cout << "Citu Code Gen 1 - commit 4" << endl;
    cout << "reading: " << inputFile << endl;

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
