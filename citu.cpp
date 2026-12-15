// citu.cpp - menu driver for the citu compiler
// doesnt compile anything itself, just builds and runs the stage exes in order
// lexer -> parser -> semantic -> codegen -> optimize -> exe_gen

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

// find g++ (winlibs path first, else from PATH)
string gppPath() {
    string full = "C:\\Users\\Asus\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\g++.exe";
    ifstream check(full.c_str());
    if (check.is_open()) {
        check.close();
        return full;
    }
    return "g++";
}

// wrap path in quotes if it has spaces
string quotePath(const string& s) {
    if (s.find(' ') == string::npos) return s;
    return "\"" + s + "\"";
}

// 1 if file can be opened
int fileExists(const string& path) {
    ifstream fin(path.c_str());
    if (!fin.is_open()) return 0;
    fin.close();
    return 1;
}

// run one stage exe, stops pipeline if it fails
int runTool(const string& exeName) {
    if (!fileExists(exeName)) {
        cout << "missing " << exeName << " (build tools first)" << endl;
        return 0;
    }
    cout << endl << ">>> " << exeName << endl;
    int code = system(exeName.c_str());
    if (code != 0) {
        cout << exeName << " failed code " << code << endl;
        return 0;
    }
    return 1;
}

// compile one stage cpp into its exe
int buildOneTool(const string& cppName, const string& exeName) {
    string gpp = gppPath();
    string cmd = quotePath(gpp) + " -o " + exeName + " " + cppName;
    cout << "building " << exeName << " ..." << endl;
    int code = system(cmd.c_str());
    if (code != 0) {
        cout << "build failed: " << exeName << endl;
        return 0;
    }
    return 1;
}

// build all 6 tools, stop at first failure
int buildAllTools() {
    if (!buildOneTool("lexer.cpp", "lexer.exe")) return 0;
    if (!buildOneTool("parser.cpp", "parser.exe")) return 0;
    if (!buildOneTool("semantic.cpp", "semantic.exe")) return 0;
    if (!buildOneTool("codegen.cpp", "codegen.exe")) return 0;
    if (!buildOneTool("optimize.cpp", "optimize.exe")) return 0;
    if (!buildOneTool("exe_gen.cpp", "exe_gen.exe")) return 0;
    cout << "all tools ready" << endl;
    return 1;
}

// build tools only if some exe is missing
int ensureTools() {
    if (fileExists("lexer.exe") && fileExists("parser.exe") && fileExists("semantic.exe")
        && fileExists("codegen.exe") && fileExists("optimize.exe") && fileExists("exe_gen.exe")) {
        return 1;
    }
    cout << "some tools missing, building..." << endl;
    return buildAllTools();
}

// copy user file to sample_input.citu (lexer reads that name)
int copyFileToSample(const string& src) {
    ifstream fin(src.c_str());
    if (!fin.is_open()) {
        cout << "cant open " << src << endl;
        return 0;
    }
    ofstream fout("sample_input.citu");
    if (!fout.is_open()) {
        cout << "cant write sample_input.citu" << endl;
        return 0;
    }
    string line;
    while (getline(fin, line)) {
        fout << line << "\n";
    }
    fin.close();
    fout.close();
    cout << "using source: " << src << " -> sample_input.citu" << endl;
    return 1;
}

// lexer -> parser -> semantic -> codegen -> optimize -> exe_gen
int runFullPipeline() {
    // make sure all stage exes exist first
    if (!ensureTools()) return 0;
    if (!runTool("lexer.exe")) return 0;
    if (!runTool("parser.exe")) return 0;
    if (!runTool("semantic.exe")) return 0;
    if (!runTool("codegen.exe")) return 0;
    if (!runTool("optimize.exe")) return 0;
    if (!runTool("exe_gen.exe")) return 0;
    cout << endl << "pipeline done. program.exe is ready." << endl;
    return 1;
}

// wait so the menu output stays visible
void pauseEnter() {
    cout << endl << "press Enter...";
    string junk;
    getline(cin, junk);
}

// title box at startup
void showBanner() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "           CITU COMPILER" << endl;
    cout << "========================================" << endl;
    cout << "  lex -> parse -> semantic -> ir" << endl;
    cout << "       -> optimize -> exe" << endl;
    cout << "========================================" << endl;
}

// print the options
void showMenu() {
    cout << endl;
    cout << "1) Compile sample_input.citu (full pipeline)" << endl;
    cout << "2) Compile another .citu file" << endl;
    cout << "3) Run program.exe" << endl;
    cout << "4) Rebuild all compiler tools" << endl;
    cout << "5) Show current sample_input.citu" << endl;
    cout << "0) Exit" << endl;
    cout << endl << "choice: ";
}

// print sample_input.citu to console
void showSample() {
    ifstream fin("sample_input.citu");
    if (!fin.is_open()) {
        cout << "no sample_input.citu yet" << endl;
        return;
    }
    cout << endl << "---- sample_input.citu ----" << endl;
    string line;
    while (getline(fin, line)) {
        cout << line << endl;
    }
    fin.close();
    cout << "--------------------------" << endl;
}

// run the compiled program.exe
void runProgram() {
    if (!fileExists("program.exe")) {
        cout << "no program.exe - compile first (option 1 or 2)" << endl;
        return;
    }
    cout << endl << "running program.exe (type inputs if asked)" << endl;
    cout << "----------------------------------------" << endl;
    system("program.exe");
    cout << "----------------------------------------" << endl;
}

// menu loop
int main() {
    string choice;
    string path;

    showBanner();

    // keep showing menu until user exits
    while (1) {
        showMenu();
        if (!getline(cin, choice)) break;
        if (choice.size() == 0) continue;

        if (choice == "0") {
            cout << "bye" << endl;
            break;
        } else if (choice == "1") {
            if (!fileExists("sample_input.citu")) {
                cout << "sample_input.citu missing" << endl;
            } else {
                runFullPipeline();
            }
            pauseEnter();
        // option 2 asks for a path and copies it first
        } else if (choice == "2") {
            cout << "path to .citu file: ";
            if (!getline(cin, path)) break;
            if (path.size() == 0) {
                cout << "empty path" << endl;
            } else if (!copyFileToSample(path)) {
                cout << "copy failed" << endl;
            } else {
                runFullPipeline();
            }
            pauseEnter();
        } else if (choice == "3") {
            runProgram();
            pauseEnter();
        } else if (choice == "4") {
            buildAllTools();
            pauseEnter();
        } else if (choice == "5") {
            showSample();
            pauseEnter();
        } else {
            cout << "unknown choice" << endl;
        }
    }
    return 0;
}
