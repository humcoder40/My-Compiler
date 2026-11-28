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
int tempCount = 0;
int labelCount = 0;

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

void demoFakeQuads() {
    clearQuads();

    string t1 = newTemp();
    emitBinary("+", "5", "10", t1);
    emitAssign(t1, "ginti");

    string t2 = newTemp();
    emitBinary("<", "ginti", "5", t2);
    string L1 = newLabel();
    emitIfFalse(t2, L1);
    emitAssign("1", "ginti");
    emitLabel(L1);
}

int main() {
    string outputFile = "ir.txt";

    cout << "Citu Code Gen 1 - commit 1" << endl;
    cout << "quad helpers + demo ir.txt" << endl;

    demoFakeQuads();
    printAllQuads();
    writeIrFile(outputFile);

    cout << "wrote " << outputFile << endl;
    return 0;
}
