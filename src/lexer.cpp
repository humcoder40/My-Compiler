// lexer.cpp - phase 1 of the citu compiler (lexical analysis)
// reads sample_input.citu and chops it into tokens -> tokens.txt
// token line format: <line, TYPE, lexeme>  (parser.cpp has to match this)
// pipeline: source -> lexer -> tokens.txt -> parser -> tree.json

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype>
using namespace std;

// checking ranges by hand instead of isalpha
bool isLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

bool isSpaceChar(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// not really used in main lexing, just a helper
bool startsWith(const string& s, int i, const string& word) {
    if (i + (int)word.size() > (int)s.size()) return false;
    for (int k = 0; k < (int)word.size(); k++) {
        if (s[i + k] != word[k]) return false;
    }
    return true;
}

// keywords of citu (khali = void, agar = if, warna = else, jabtak = while,
// dohrao = for, chuno = switch, soorat = case, baqi = default, nikal = break,
// jari = continue, wapis = return, dhancha = struct, dikhao = print, poocho = input)
bool isKeywordWord(const string& w) {
    if (w == "int") return true;
    if (w == "float") return true;
    if (w == "char") return true;
    if (w == "khali") return true;
    if (w == "agar") return true;
    if (w == "warna") return true;
    if (w == "jabtak") return true;
    if (w == "dohrao") return true;
    if (w == "chuno") return true;
    if (w == "soorat") return true;
    if (w == "baqi") return true;
    if (w == "nikal") return true;
    if (w == "jari") return true;
    if (w == "wapis") return true;
    if (w == "dhancha") return true;
    if (w == "dikhao") return true;
    if (w == "poocho") return true;
    return false;
}

// keyword -> token type (parser matches these exact strings!)
string keywordTypeName(const string& w) {
    if (w == "int") return "KEYWORD_INT";
    if (w == "float") return "KEYWORD_FLOAT";
    if (w == "char") return "KEYWORD_CHAR";
    if (w == "khali") return "KEYWORD_KHALI";
    if (w == "agar") return "KEYWORD_AGAR";
    if (w == "warna") return "KEYWORD_WARNA";
    if (w == "jabtak") return "KEYWORD_JABTAK";
    if (w == "dohrao") return "KEYWORD_DOHRAO";
    if (w == "chuno") return "KEYWORD_CHUNO";
    if (w == "soorat") return "KEYWORD_SOORAT";
    if (w == "baqi") return "KEYWORD_BAQI";
    if (w == "nikal") return "KEYWORD_NIKAL";
    if (w == "jari") return "KEYWORD_JARI";
    if (w == "wapis") return "KEYWORD_WAPIS";
    if (w == "dhancha") return "KEYWORD_DHANCHA";
    if (w == "dikhao") return "KEYWORD_DIKHAO";
    if (w == "poocho") return "KEYWORD_POOCHO";
    return "UNKNOWN";
}

// shro / khatam = { and }, treated as punctuation
bool isBlockWord(const string& w) {
    return w == "shro" || w == "khatam";
}

string blockTypeName(const string& w) {
    if (w == "shro") return "PUNCT_SHRO";
    if (w == "khatam") return "PUNCT_KHATAM";
    return "UNKNOWN";
}

// medalo is the = of citu
bool isAssignWord(const string& w) {
    return w == "medalo";
}

// builds "<line, TYPE, lexeme>", parseTokenLine in parser splits it back
string makeTokenLine(int line, const string& typeName, const string& lexeme) {
    string out = "<";
    out = out + to_string(line);
    out = out + ", ";
    out = out + typeName;
    out = out + ", ";
    out = out + lexeme;
    out = out + ">";
    return out;
}

// build the token line and store it
void addToken(vector<string>& tokens, int line, const string& typeName, const string& lexeme) {
    tokens.push_back(makeTokenLine(line, typeName, lexeme));
}

// read whole file into a string (empty string if it cant open)
string readWholeFile(const string& path) {
    ifstream fin(path.c_str());
    if (!fin.is_open()) {
        cout << "cant open input file: " << path << endl;
        return "";
    }
    string all = "";
    string line;
    while (getline(fin, line)) {
        all = all + line + "\n";   // getline eats the newline, add back for line count
    }
    fin.close();
    return all;
}

// tokens.txt = lexer output / parser input
void writeTokensFile(const string& path, const vector<string>& tokens) {
    ofstream fout(path.c_str());
    if (!fout.is_open()) {
        cout << "cant write output file: " << path << endl;
        return;
    }
    for (int i = 0; i < (int)tokens.size(); i++) {
        fout << tokens[i] << "\n";
    }
    fout.close();
}

// skip whitespace, count newlines
void skipSpaces(const string& src, int& i, int& line) {
    while (i < (int)src.size() && isSpaceChar(src[i])) {
        if (src[i] == '\n') line++;
        i++;
    }
}

// skip // comment, stops before the newline (skipSpaces counts the line)
void skipLineComment(const string& src, int& i, int& line) {
    if (i + 1 < (int)src.size() && src[i] == '/' && src[i + 1] == '/') {
        while (i < (int)src.size() && src[i] != '\n') i++;
    }
}

// letters/digits/underscore, first char already checked by caller
string readIdentifier(const string& src, int& i) {
    string w = "";
    while (i < (int)src.size() && (isLetter(src[i]) || isDigit(src[i]))) {
        w = w + src[i];
        i++;
    }
    return w;
}

// int or float, dot only counts if a digit follows it
string readNumber(const string& src, int& i, bool& isFloat) {
    string w = "";
    isFloat = false;
    while (i < (int)src.size() && isDigit(src[i])) {
        w = w + src[i];
        i++;
    }
    if (i < (int)src.size() && src[i] == '.' && i + 1 < (int)src.size() && isDigit(src[i + 1])) {
        isFloat = true;
        w = w + src[i];
        i++;
        while (i < (int)src.size() && isDigit(src[i])) {
            w = w + src[i];
            i++;
        }
    }
    return w;
}

// returns the string without the quotes, warns if newline comes first
string readStringLiteral(const string& src, int& i, int line) {
    string w = "";
    i++;
    while (i < (int)src.size() && src[i] != '"') {
        if (src[i] == '\n') {
            cout << "warning: string not closed near line " << line << endl;
            break;
        }
        w = w + src[i];
        i++;
    }
    if (i < (int)src.size() && src[i] == '"') i++;
    return w;
}

// ==, !=, <=, >=  (must be tried before single char ops)
bool tryTwoCharOp(const string& src, int& i, string& op) {
    if (i + 1 >= (int)src.size()) return false;
    char a = src[i];
    char b = src[i + 1];
    if (a == '=' && b == '=') { op = "=="; i += 2; return true; }
    if (a == '!' && b == '=') { op = "!="; i += 2; return true; }
    if (a == '<' && b == '=') { op = "<="; i += 2; return true; }
    if (a == '>' && b == '=') { op = ">="; i += 2; return true; }
    return false;
}

// single char -> token type
string singleOpType(char c) {
    if (c == '+') return "OP_PLUS";
    if (c == '-') return "OP_MINUS";
    if (c == '*') return "OP_MUL";
    if (c == '/') return "OP_DIV";
    if (c == '<') return "OP_LT";
    if (c == '>') return "OP_GT";
    if (c == ';') return "PUNCT_SEMI";
    if (c == ',') return "PUNCT_COMMA";
    if (c == '(') return "PUNCT_LPAREN";
    if (c == ')') return "PUNCT_RPAREN";
    if (c == '[') return "PUNCT_LBRACK";
    if (c == ']') return "PUNCT_RBRACK";
    if (c == '.') return "PUNCT_DOT";
    if (c == ':') return "PUNCT_COLON";
    return "UNKNOWN";
}

// two char op -> token type
string twoCharOpType(const string& op) {
    if (op == "==") return "OP_EQ";
    if (op == "!=") return "OP_NEQ";
    if (op == "<=") return "OP_LTE";
    if (op == ">=") return "OP_GTE";
    return "UNKNOWN";
}

// true if char is an operator or punctuation
bool isSingleOpChar(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/' ||
           c == '<' || c == '>' || c == ';' || c == ',' ||
           c == '(' || c == ')' || c == '[' || c == ']' ||
           c == '.' || c == ':';
}

// main scanner loop, order of checks matters:
// whitespace, comment, string, word, number, 2-char op, 1-char op, unknown
void lexSource(const string& src, vector<string>& tokens) {
    int i = 0;
    int line = 1;

    // scan until end of source
    while (i < (int)src.size()) {
        skipSpaces(src, i, line);
        if (i >= (int)src.size()) break;

        // comment
        if (i + 1 < (int)src.size() && src[i] == '/' && src[i + 1] == '/') {
            skipLineComment(src, i, line);
            continue;
        }

        // string literal
        if (src[i] == '"') {
            string s = readStringLiteral(src, i, line);
            addToken(tokens, line, "STR_LITERAL", s);
            continue;
        }

        // keywords vs identifiers
        if (isLetter(src[i])) {
            string w = readIdentifier(src, i);
            if (isKeywordWord(w)) {
                addToken(tokens, line, keywordTypeName(w), w);
            } else if (isBlockWord(w)) {
                addToken(tokens, line, blockTypeName(w), w);
            } else if (isAssignWord(w)) {
                addToken(tokens, line, "OP_MEDALO", w);
            } else {
                addToken(tokens, line, "IDENTIFIER", w);
            }
            continue;
        }

        // numbers
        if (isDigit(src[i])) {
            bool isFloat = false;
            string n = readNumber(src, i, isFloat);
            if (isFloat) addToken(tokens, line, "FLOAT_LITERAL", n);
            else addToken(tokens, line, "NUM_LITERAL", n);
            continue;
        }

        // two char ops first so <= doesnt get split
        string op2 = "";
        if (tryTwoCharOp(src, i, op2)) {
            addToken(tokens, line, twoCharOpType(op2), op2);
            continue;
        }

        // single char ops / punctuation
        if (isSingleOpChar(src[i])) {
            char c = src[i];
            string one = "";
            one = one + c;
            addToken(tokens, line, singleOpType(c), one);
            i++;
            continue;
        }

        // nothing matched, report and skip
        cout << "unknown char '" << src[i] << "' at line " << line << endl;
        i++;
    }
}

// reads sample_input.citu, writes tokens.txt, prints first few tokens
// returns 1 if input is empty/missing
int main() {
    string inputFile = "samples/sample_input.citu";
    string outputFile = "build/tokens.txt";

    cout << "Citu Lexer" << endl;
    cout << "reading: " << inputFile << endl;

    // stage 1: read source
    string src = readWholeFile(inputFile);
    if (src == "") {
        return 1;
    }

    vector<string> tokens;
    // stage 2: scan into tokens, then save
    lexSource(src, tokens);

    writeTokensFile(outputFile, tokens);

    cout << "done. wrote " << tokens.size() << " tokens to " << outputFile << endl;

    // quick preview for debugging
    int show = 10;
    if ((int)tokens.size() < show) show = (int)tokens.size();
    cout << "first tokens:" << endl;
    for (int i = 0; i < show; i++) {
        cout << tokens[i] << endl;
    }

    return 0;
}
