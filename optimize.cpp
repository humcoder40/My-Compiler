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

void copyQuadsToOptFile(const string& path) {
    writeIrFile(path, quads);
}

bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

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

bool isIntString(const string& s) {
    if (!isNumberString(s)) return false;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] == '.') return false;
    }
    return true;
}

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

Quad foldQuadToAssign(const Quad& q, int value) {
    return makeQuad("=", intToStringVal(value), "_", q.result);
}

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

int main() {
    string inputFile = "ir.txt";
    string outputFile = "ir_opt.txt";

    cout << "Citu Code Gen 2 - commit 2" << endl;
    cout << "reading: " << inputFile << endl;

    loadQuadsFromIr(inputFile);
    if (quadCount() == 0) {
        cout << "no quads (run codegen first)" << endl;
        return 1;
    }

    cout << "before:" << endl;
    printAllQuads(quads);

    applyConstantFolding();

    cout << "after:" << endl;
    printAllQuads(quads);
    copyQuadsToOptFile(outputFile);

    cout << "wrote " << outputFile << " (" << quadCount() << " quads)" << endl;
    return 0;
}
