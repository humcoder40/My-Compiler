// Semantic analyzer for citu
// Reads tokens.txt from the lexer (no parse tree, just the flat token list)
// Pass 1 builds the symbol table, pass 2 does scope + type checks
// Writes symbols / errors / report files

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

// one row of the symbol table
// scope = "global", a function name, or a struct name (for fields)
struct SymbolEntry {
    string name;
    string dataType;
    string scope;
    bool isFunction;
    bool isStruct;
    bool isArray;
    int arraySize;
    // param types in order (functions only)
    vector<string> parameterTypes;
};

// one token from tokens.txt
struct Tok {
    int line;
    string type;
    string lex;
};

// globals
vector<SymbolEntry> symbolTable;
vector<Tok> toks;
vector<string> errors;
int pos = 0;

// symbol entry makers
SymbolEntry makeEmptyEntry() {
    SymbolEntry e;
    e.name = "";
    e.dataType = "";
    e.scope = "";
    e.isFunction = false;
    e.isStruct = false;
    e.isArray = false;
    e.arraySize = 0;
    return e;
}

SymbolEntry makeVarEntry(string name, string dataType, string scope) {
    SymbolEntry e = makeEmptyEntry();
    e.name = name;
    e.dataType = dataType;
    e.scope = scope;
    return e;
}

SymbolEntry makeArrayEntry(string name, string dataType, string scope, int size) {
    SymbolEntry e = makeEmptyEntry();
    e.name = name;
    e.dataType = dataType;
    e.scope = scope;
    e.isArray = true;
    e.arraySize = size;
    return e;
}

// dataType is the return type, params added later
SymbolEntry makeFuncEntry(string name, string dataType, string scope) {
    SymbolEntry e = makeEmptyEntry();
    e.name = name;
    e.dataType = dataType;
    e.scope = scope;
    e.isFunction = true;
    return e;
}

// dhancha = struct. type name is also its datatype
SymbolEntry makeStructEntry(string name, string scope) {
    SymbolEntry e = makeEmptyEntry();
    e.name = name;
    e.dataType = name;
    e.scope = scope;
    e.isStruct = true;
    return e;
}

// table / error list helpers
void clearSymbolTable() {
    symbolTable.clear();
}

void clearErrors() {
    errors.clear();
}

int symbolTableSize() {
    return (int)symbolTable.size();
}

int errorCount() {
    return (int)errors.size();
}

// error helpers
void addError(string msg) {
    errors.push_back(msg);
}

// adds "line N: msg"
void addErrorLine(int line, string msg) {
    string s = "line ";
    s = s + to_string(line);
    s = s + ": ";
    s = s + msg;
    addError(s);
}

void printErrors() {
    cout << "=== semantic errors (" << errorCount() << ") ===" << endl;
    for (int i = 0; i < (int)errors.size(); i++) {
        cout << errors[i] << endl;
    }
}

// symbol table helpers
bool sameNameAndScope(const SymbolEntry& a, string name, string scope) {
    if (a.name != name) return false;
    if (a.scope != scope) return false;
    return true;
}

// returns index or -1
int findSymbolIndex(string name, string scope) {
    for (int i = 0; i < (int)symbolTable.size(); i++) {
        if (sameNameAndScope(symbolTable[i], name, scope)) return i;
    }
    return -1;
}

bool symbolExists(string name, string scope) {
    if (findSymbolIndex(name, scope) == -1) return false;
    return true;
}

// empty entry if index is bad
SymbolEntry getSymbolAt(int index) {
    if (index < 0 || index >= (int)symbolTable.size()) return makeEmptyEntry();
    return symbolTable[index];
}

// look in current scope first, then global
int findVisibleIndex(string name, string scope) {
    int idx = findSymbolIndex(name, scope);
    if (idx != -1) return idx;
    if (scope != "global") {
        idx = findSymbolIndex(name, "global");
        if (idx != -1) return idx;
    }
    return -1;
}

bool symbolVisible(string name, string scope) {
    return findVisibleIndex(name, scope) != -1;
}

SymbolEntry getVisibleSymbol(string name, string scope) {
    int idx = findVisibleIndex(name, scope);
    return getSymbolAt(idx);
}

// reports redeclaration and skips the insert
void addSymbol(SymbolEntry e) {
    if (symbolExists(e.name, e.scope)) {
        string msg = "redeclared '";
        msg = msg + e.name;
        msg = msg + "' in scope ";
        msg = msg + e.scope;
        addError(msg);
        return;
    }
    symbolTable.push_back(e);
}

// printing
string boolToYesNo(bool v) {
    if (v) return "yes";
    return "no";
}

string entryKindLabel(const SymbolEntry& e) {
    if (e.isFunction) return "function";
    if (e.isStruct) return "dhancha";
    if (e.isArray) return "array";
    return "var";
}

void printOneSymbol(const SymbolEntry& e) {
    cout << "name=" << e.name;
    cout << " type=" << e.dataType;
    cout << " scope=" << e.scope;
    cout << " kind=" << entryKindLabel(e);
    cout << " func=" << boolToYesNo(e.isFunction);
    cout << " struct=" << boolToYesNo(e.isStruct);
    cout << " array=" << boolToYesNo(e.isArray);
    if (e.isArray) cout << " size=" << e.arraySize;
    cout << endl;
}

void printSymbolTable() {
    cout << "=== symbol table (" << symbolTableSize() << ") ===" << endl;
    for (int i = 0; i < (int)symbolTable.size(); i++) {
        cout << i << ": ";
        printOneSymbol(symbolTable[i]);
    }
}

// remember param type for later call checks
void addParamType(SymbolEntry& e, string t) {
    e.parameterTypes.push_back(t);
}

// token file reading
// also strips \r because of windows line endings
string trimSpaces(string s) {
    while (s.size() > 0 && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
    while (s.size() > 0 && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

// line looks like <line, type, lexeme>
// only split on first 2 commas since the lexeme can have commas too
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

// bad lines are skipped, empty vector if file wont open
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

// returns fake EOF token when out of range so we dont crash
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

// type checks
// khali = void
bool isTypeTok(const string& t) {
    if (t == "KEYWORD_INT") return true;
    if (t == "KEYWORD_FLOAT") return true;
    if (t == "KEYWORD_CHAR") return true;
    if (t == "KEYWORD_KHALI") return true;
    return false;
}

// int and float can mix
bool isNumType(const string& t) {
    if (t == "int") return true;
    if (t == "float") return true;
    if (t == "NUM") return true;
    return false;
}

// struct names live in global scope
bool isStructTypeName(string typeName) {
    int idx = findSymbolIndex(typeName, "global");
    if (idx == -1) return false;
    return getSymbolAt(idx).isStruct;
}

// struct fields use the struct name as their scope
int findFieldIndex(string structType, string fieldName) {
    return findSymbolIndex(fieldName, structType);
}

bool fieldExistsOnStruct(string structType, string fieldName) {
    return findFieldIndex(structType, fieldName) != -1;
}

SymbolEntry getFieldEntry(string structType, string fieldName) {
    int idx = findFieldIndex(structType, fieldName);
    return getSymbolAt(idx);
}

// p.x check, returns field type or "" on error
string checkMemberAccess(string structType, string fieldName, int line) {
    if (!isStructTypeName(structType)) {
        addErrorLine(line, "'" + structType + "' is not a dhancha type");
        return "";
    }
    if (!fieldExistsOnStruct(structType, fieldName)) {
        addErrorLine(line, "dhancha '" + structType + "' has no member '" + fieldName + "'");
        return "";
    }
    SymbolEntry f = getFieldEntry(structType, fieldName);
    return f.dataType;
}

// "" = unknown type from an earlier error, accept it so we dont spam errors
bool typesCompatible(string a, string b) {
    if (a == "") return true;
    if (b == "") return true;
    if (a == b) return true;
    if (isNumType(a) && isNumType(b)) return true;
    return false;
}

int stringToInt(const string& s) {
    int n = 0;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] >= '0' && s[i] <= '9') n = n * 10 + (s[i] - '0');
    }
    return n;
}

// pass 1 helpers
// called after the ( of a function, params become locals of that function
void collectParamsInto(SymbolEntry& fn) {
    while (!atEnd() && cur().type != "PUNCT_RPAREN") {
        if (isTypeTok(cur().type)) {
            string ptype = cur().lex;
            eat();
            if (cur().type == "IDENTIFIER") {
                string pname = cur().lex;
                eat();
                addParamType(fn, ptype);
                addSymbol(makeVarEntry(pname, ptype, fn.name));
            }
        } else {
            eat();
        }
    }
}

// called after the { of a dhancha, fields get the struct name as scope
void collectStructFields(string structName) {
    while (!atEnd() && cur().type != "PUNCT_KHATAM") {
        if (isTypeTok(cur().type)) {
            string ftype = cur().lex;
            eat();
            if (cur().type != "IDENTIFIER") continue;
            string fname = cur().lex;
            eat();
            // array field
            if (cur().type == "PUNCT_LBRACK") {
                eat();
                int sz = 0;
                if (cur().type == "NUM_LITERAL") {
                    sz = stringToInt(cur().lex);
                    eat();
                }
                if (cur().type == "PUNCT_RBRACK") eat();
                if (cur().type == "PUNCT_SEMI") eat();
                addSymbol(makeArrayEntry(fname, ftype, structName, sz));
            } else {
                if (cur().type == "PUNCT_SEMI") eat();
                addSymbol(makeVarEntry(fname, ftype, structName));
            }
        } else {
            eat();
        }
    }
}

// first pass: build the symbol table
// scope switches to the function name inside a function body,
// blockDepth tracks nested braces so we know when the function ends
void fillSymbolTableFromTokens() {
    clearSymbolTable();
    pos = 0;
    // scope starts global, changes inside functions
    string scope = "global";
    int blockDepth = 0;

    // walk all tokens once
    while (!atEnd()) {
        // dhancha: struct definition or struct variable
        if (cur().type == "KEYWORD_DHANCHA") {
            eat();
            if (cur().type != "IDENTIFIER") continue;
            string firstId = cur().lex;
            eat();

            // definition: dhancha name { fields }
            if (cur().type == "PUNCT_SHRO") {
                addSymbol(makeStructEntry(firstId, "global"));
                eat();
                collectStructFields(firstId);
                if (cur().type == "PUNCT_KHATAM") eat();
                if (cur().type == "PUNCT_SEMI") eat();
                continue;
            }

            // variable: dhancha Type var
            if (cur().type == "IDENTIFIER") {
                string varName = cur().lex;
                eat();
                if (!symbolVisible(firstId, "global")) {
                    addErrorLine(cur().line, "unknown dhancha type '" + firstId + "'");
                }
                if (cur().type == "PUNCT_LBRACK") {
                    eat();
                    int sz = 0;
                    if (cur().type == "NUM_LITERAL") {
                        sz = stringToInt(cur().lex);
                        eat();
                    }
                    if (cur().type == "PUNCT_RBRACK") eat();
                    if (cur().type == "PUNCT_SEMI") eat();
                    addSymbol(makeArrayEntry(varName, firstId, scope, sz));
                } else {
                    if (cur().type == "PUNCT_SEMI") eat();
                    addSymbol(makeVarEntry(varName, firstId, scope));
                }
                continue;
            }
            continue;
        }

        // builtin type: function, array or normal var
        if (isTypeTok(cur().type)) {
            string dtype = cur().lex;
            eat();
            if (cur().type != "IDENTIFIER") continue;
            string name = cur().lex;
            eat();

            // function (always stored in global)
            if (cur().type == "PUNCT_LPAREN") {
                SymbolEntry fn = makeFuncEntry(name, dtype, "global");
                eat();
                collectParamsInto(fn);
                if (cur().type == "PUNCT_RPAREN") eat();
                addSymbol(fn);
                if (cur().type == "PUNCT_SHRO") {
                    eat();
                    scope = name;
                    blockDepth = 1;
                }
                continue;
            }

            // array
            if (cur().type == "PUNCT_LBRACK") {
                eat();
                int sz = 0;
                if (cur().type == "NUM_LITERAL") {
                    sz = stringToInt(cur().lex);
                    eat();
                }
                if (cur().type == "PUNCT_RBRACK") eat();
                if (cur().type == "PUNCT_SEMI") eat();
                addSymbol(makeArrayEntry(name, dtype, scope, sz));
                continue;
            }

            // normal var
            if (cur().type == "PUNCT_SEMI") {
                eat();
                addSymbol(makeVarEntry(name, dtype, scope));
                continue;
            }
            continue;
        }

        // nested block inside a function
        if (cur().type == "PUNCT_SHRO") {
            eat();
            if (scope != "global") blockDepth++;
            continue;
        }

        // depth 0 = function is over, back to global
        if (cur().type == "PUNCT_KHATAM") {
            eat();
            if (scope != "global") {
                blockDepth--;
                if (blockDepth <= 0) {
                    scope = "global";
                    blockDepth = 0;
                }
            }
            continue;
        }

        eat();
    }
}

// pass 2 helpers
// true if the identifier at i is a name being declared (not a use)
bool isDeclNamePosition(int i) {
    if (i <= 0) return false;
    string prev = toks[i - 1].type;
    if (isTypeTok(prev)) return true;
    if (prev == "KEYWORD_DHANCHA") return true;
    if (prev == "IDENTIFIER" && i >= 2 && toks[i - 2].type == "KEYWORD_DHANCHA") return true;
    return false;
}

// type of a literal / identifier (with .field and [idx]) / (expr) starting at i
// endPos = index of last token used, returns "" if unknown or error already reported
string typeOfPrimaryAt(int i, string scope, int& endPos) {
    endPos = i;
    if (i >= (int)toks.size()) return "";

    // literals
    if (toks[i].type == "NUM_LITERAL") {
        endPos = i;
        return "int";
    }
    if (toks[i].type == "FLOAT_LITERAL") {
        endPos = i;
        return "float";
    }
    if (toks[i].type == "STR_LITERAL") {
        endPos = i;
        return "str";
    }

    // identifier
    if (toks[i].type == "IDENTIFIER") {
        string name = toks[i].lex;
        int line = toks[i].line;
        if (!symbolVisible(name, scope)) {
            addErrorLine(line, "undeclared '" + name + "'");
            endPos = i;
            return "";
        }
        SymbolEntry e = getVisibleSymbol(name, scope);
        string t = e.dataType;
        endPos = i;
        int j = i + 1;
        // eat .member and [index] suffixes
        while (j < (int)toks.size()) {
            if (toks[j].type == "PUNCT_DOT") {
                j++;
                if (j < (int)toks.size() && toks[j].type == "IDENTIFIER") {
                    string field = toks[j].lex;
                    string fieldType = checkMemberAccess(t, field, toks[j].line);
                    if (fieldType != "") t = fieldType;
                    else t = "";
                    endPos = j;
                    j++;
                } else {
                    addErrorLine(toks[j - 1].line, "expected member name after '.'");
                    break;
                }
            } else if (toks[j].type == "PUNCT_LBRACK") {
                j++;
                int idxEnd = j;
                string idxType = "";
                if (j < (int)toks.size()) {
                    if (toks[j].type == "NUM_LITERAL") {
                        idxType = "int";
                        idxEnd = j;
                    } else if (toks[j].type == "IDENTIFIER") {
                        string iname = toks[j].lex;
                        if (!symbolVisible(iname, scope)) {
                            addErrorLine(toks[j].line, "undeclared '" + iname + "'");
                        } else {
                            SymbolEntry ie = getVisibleSymbol(iname, scope);
                            idxType = ie.dataType;
                        }
                        idxEnd = j;
                    }
                }
                if (idxType != "" && idxType != "int") {
                    addErrorLine(toks[i].line, "array index should be int");
                }
                j = idxEnd + 1;
                if (j < (int)toks.size() && toks[j].type == "PUNCT_RBRACK") {
                    endPos = j;
                    j++;
                } else break;
                // leftover empty check, does nothing
                if (!e.isArray && e.dataType != "int" && e.dataType != "float" && e.dataType != "char") {
                }
            } else break;
        }
        return t;
    }

    // (expr), type is whatever is inside
    if (toks[i].type == "PUNCT_LPAREN") {
        int j = i + 1;
        int depth = 1;
        string inner = "";
        int innerEnd = j;
        if (j < (int)toks.size()) {
            inner = typeOfPrimaryAt(j, scope, innerEnd);
        }
        j = innerEnd + 1;
        while (j < (int)toks.size() && depth > 0) {
            if (toks[j].type == "PUNCT_LPAREN") depth++;
            if (toks[j].type == "PUNCT_RPAREN") depth--;
            if (depth == 0) {
                endPos = j;
                return inner;
            }
            j++;
        }
        endPos = i;
        return inner;
    }

    return "";
}

// type of a whole expression, only checks types (no precedence)
// compare ops give int, float wins if either side is float
string typeOfExpressionFrom(int start, string scope, int& endPos) {
    string left = typeOfPrimaryAt(start, scope, endPos);
    int j = endPos + 1;
    while (j < (int)toks.size()) {
        string tt = toks[j].type;
        if (tt == "OP_PLUS" || tt == "OP_MINUS" || tt == "OP_MUL" || tt == "OP_DIV" ||
            tt == "OP_EQ" || tt == "OP_NEQ" || tt == "OP_LT" || tt == "OP_GT" ||
            tt == "OP_LTE" || tt == "OP_GTE") {
            j++;
            int rEnd = j;
            string right = typeOfPrimaryAt(j, scope, rEnd);
            if (!typesCompatible(left, right)) {
                addErrorLine(toks[start].line, "type mismatch in expression");
            }
            if (tt == "OP_EQ" || tt == "OP_NEQ" || tt == "OP_LT" || tt == "OP_GT" ||
                tt == "OP_LTE" || tt == "OP_GTE") {
                left = "int";
            } else if (left == "float" || right == "float") {
                left = "float";
            } else if (left == "") left = right;
            endPos = rEnd;
            j = rEnd + 1;
        } else break;
    }
    return left;
}

// statement checks
// medalo = assignment (=)
void checkAssignment(int idPos, string scope) {
    int endPos = idPos;
    string lhs = typeOfPrimaryAt(idPos, scope, endPos);
    int j = endPos + 1;
    if (j >= (int)toks.size() || toks[j].type != "OP_MEDALO") return;
    j++;
    int rhsEnd = j;
    string rhs = typeOfExpressionFrom(j, scope, rhsEnd);
    if (!typesCompatible(lhs, rhs)) {
        addErrorLine(toks[idPos].line, "type mismatch in medalo assignment");
    }
}

// poocho = input, arg must be a declared var
void checkPoocho(int poochoPos, string scope) {
    int j = poochoPos + 1;
    if (j >= (int)toks.size() || toks[j].type != "PUNCT_LPAREN") return;
    j++;
    if (j >= (int)toks.size()) return;
    if (toks[j].type == "IDENTIFIER") {
        int endPos = j;
        typeOfPrimaryAt(j, scope, endPos);
    } else {
        addErrorLine(toks[poochoPos].line, "poocho needs a variable");
    }
}

// dikhao = print, type check each expression arg
void checkDikhao(int dikhaoPos, string scope) {
    int j = dikhaoPos + 1;
    if (j >= (int)toks.size() || toks[j].type != "PUNCT_LPAREN") return;
    j++;
    while (j < (int)toks.size() && toks[j].type != "PUNCT_RPAREN") {
        if (toks[j].type == "STR_LITERAL") {
            j++;
        } else if (toks[j].type == "IDENTIFIER" || toks[j].type == "NUM_LITERAL" ||
                   toks[j].type == "FLOAT_LITERAL" || toks[j].type == "PUNCT_LPAREN") {
            int endPos = j;
            typeOfExpressionFrom(j, scope, endPos);
            j = endPos + 1;
        } else if (toks[j].type == "PUNCT_COMMA") {
            j++;
        } else {
            j++;
        }
    }
}

// agar / jabtak (if / while) condition, string not allowed
void checkCondition(int afterParenPos, string scope) {
    int endPos = afterParenPos;
    string t = typeOfExpressionFrom(afterParenPos, scope, endPos);
    if (t == "str") {
        addErrorLine(toks[afterParenPos].line, "condition cannot be string");
    }
}

// second pass: scope + type checks
// tracks function scope the same way as pass 1
void runScopeAndTypeChecks() {
    string scope = "global";
    int blockDepth = 0;
    int i = 0;

    while (i < (int)toks.size()) {
        // function header, switch scope
        if (isTypeTok(toks[i].type) && i + 2 < (int)toks.size() &&
            toks[i + 1].type == "IDENTIFIER" && toks[i + 2].type == "PUNCT_LPAREN") {
            scope = toks[i + 1].lex;
            blockDepth = 0;
            i++;
            continue;
        }

        // track braces so we know when the function ends
        if (toks[i].type == "PUNCT_SHRO") {
            if (scope != "global") blockDepth++;
            i++;
            continue;
        }

        if (toks[i].type == "PUNCT_KHATAM") {
            if (scope != "global") {
                blockDepth--;
                if (blockDepth <= 0) {
                    scope = "global";
                    blockDepth = 0;
                }
            }
            i++;
            continue;
        }

        // identifier use (not a declaration)
        if (toks[i].type == "IDENTIFIER" && !isDeclNamePosition(i)) {
            int j = i + 1;
            bool willAssign = false;
            // skip .x and [..] to see if medalo follows
            while (j < (int)toks.size()) {
                if (toks[j].type == "PUNCT_DOT") {
                    j++;
                    if (j < (int)toks.size() && toks[j].type == "IDENTIFIER") j++;
                } else if (toks[j].type == "PUNCT_LBRACK") {
                    j++;
                    while (j < (int)toks.size() && toks[j].type != "PUNCT_RBRACK") j++;
                    if (j < (int)toks.size()) j++;
                } else if (toks[j].type == "OP_MEDALO") {
                    willAssign = true;
                    break;
                } else break;
            }

            if (willAssign) {
                checkAssignment(i, scope);
                while (i < (int)toks.size() && toks[i].type != "PUNCT_SEMI") i++;
                if (i < (int)toks.size() && toks[i].type == "PUNCT_SEMI") i++;
                continue;
            }

            // plain use, lookup reports undeclared
            int tmpEnd = i;
            typeOfPrimaryAt(i, scope, tmpEnd);
            i = tmpEnd + 1;
            continue;
        }

        // statements with their own checks
        if (toks[i].type == "KEYWORD_POOCHO") {
            checkPoocho(i, scope);
            i++;
            continue;
        }

        if (toks[i].type == "KEYWORD_DIKHAO") {
            checkDikhao(i, scope);
            i++;
            continue;
        }

        if (toks[i].type == "KEYWORD_AGAR" || toks[i].type == "KEYWORD_JABTAK") {
            int j = i + 1;
            if (j < (int)toks.size() && toks[j].type == "PUNCT_LPAREN") {
                checkCondition(j + 1, scope);
            }
            i++;
            continue;
        }

        i++;
    }
}

// output files
// one symbol per line: name | type | scope | kind
void writeSymbolsFile(const string& path) {
    ofstream fout(path.c_str());
    if (!fout.is_open()) {
        cout << "cant write " << path << endl;
        return;
    }
    for (int i = 0; i < (int)symbolTable.size(); i++) {
        SymbolEntry e = symbolTable[i];
        fout << e.name << " | " << e.dataType << " | " << e.scope << " | " << entryKindLabel(e);
        if (e.isArray) fout << " | size=" << e.arraySize;
        fout << "\n";
    }
    fout.close();
}

// one error per line
void writeErrorsFile(const string& path) {
    ofstream fout(path.c_str());
    if (!fout.is_open()) return;
    for (int i = 0; i < (int)errors.size(); i++) {
        fout << errors[i] << "\n";
    }
    fout.close();
}

// short summary + all errors
void writeReportFile(const string& path) {
    ofstream fout(path.c_str());
    if (!fout.is_open()) return;
    fout << "Citu Semantic Report\n";
    fout << "symbols: " << symbolTableSize() << "\n";
    fout << "errors: " << errorCount() << "\n";
    if (errorCount() == 0) fout << "result: OK\n";
    else fout << "result: FAILED\n";
    fout << "--- errors ---\n";
    for (int i = 0; i < (int)errors.size(); i++) {
        fout << errors[i] << "\n";
    }
    fout.close();
}

// summary on console
void printFinalReport() {
    cout << "=== semantic report ===" << endl;
    cout << "symbols collected: " << symbolTableSize() << endl;
    cout << "errors found: " << errorCount() << endl;
    if (errorCount() == 0) cout << "result: OK" << endl;
    else cout << "result: FAILED" << endl;
}

int main() {
    string inputFile = "build/tokens.txt";
    string outputFile = "build/symbols.txt";
    string errFile = "build/semantic_errors.txt";
    string reportFile = "build/semantic_report.txt";

    cout << "Citu Semantic Analyzer - commit 4" << endl;
    cout << "dhancha members + final report" << endl;
    cout << "reading: " << inputFile << endl;

    // start fresh
    clearErrors();
    toks = readTokensFile(inputFile);
    if (toks.size() == 0) {
        cout << "no tokens (run lexer first)" << endl;
        return 1;
    }

    // pass 1 = symbols, pass 2 = checks
    fillSymbolTableFromTokens();
    runScopeAndTypeChecks();

    // show results, then save them to files
    printSymbolTable();
    printErrors();
    printFinalReport();

    writeSymbolsFile(outputFile);
    writeErrorsFile(errFile);
    writeReportFile(reportFile);

    cout << "wrote " << outputFile << ", " << errFile << ", " << reportFile << endl;
    return 0;
}
