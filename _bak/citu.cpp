// citu cpp is the menu driver of the citu compiler
// it does not compile anything itself it just runs the other stage programs in order
// pipeline is lexer then parser then semantic then codegen then optimize then exe gen
// each stage is its own exe that reads the file made by the stage before it
// this file builds those exes if missing then runs them one by one with system
// and it gives the user a text menu to compile run and view the source

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

// finds the gpp compiler
// tries the winlibs path on this laptop first and falls back to plain gpp from path
string gppPath() {
    string full = "C:\\Users\\Asus\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\g++.exe";
    ifstream check(full.c_str());
    if (check.is_open()) {
        check.close();
        return full;
    }
    return "g++";
}

// puts double quotes around a path with spaces so the command line is not broken
string quotePath(const string& s) {
    if (s.find(' ') == string::npos) return s;
    return "\"" + s + "\"";
}

// checks if a file exists by trying to open it
// returns 1 for yes and 0 for no
int fileExists(const string& path) {
    ifstream fin(path.c_str());
    if (!fin.is_open()) return 0;
    fin.close();
    return 1;
}

// runs one stage exe like lexer exe through system
// if the file is missing or the exit code is not zero we stop and return 0
// that is how the pipeline stops at the first stage that fails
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

// compiles one cpp source into its exe using gpp with dash o
// returns 0 if gpp reports an error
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

// builds all six stage tools in pipeline order
// stops at the first failure so we dont keep going with a broken tool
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

// makes sure every stage exe exists before running the pipeline
// if all six are there we do nothing else we rebuild everything
int ensureTools() {
    if (fileExists("lexer.exe") && fileExists("parser.exe") && fileExists("semantic.exe")
        && fileExists("codegen.exe") && fileExists("optimize.exe") && fileExists("exe_gen.exe")) {
        return 1;
    }
    cout << "some tools missing, building..." << endl;
    return buildAllTools();
}

// copies any citu source file the user picked into sample input citu
// the lexer always reads that fixed file name so this is how option two feeds it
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

// the full compile pipeline
// lexer makes tokens from the source then parser checks grammar
// then semantic checks types and names then codegen makes the quads in ir text
// then optimize makes the quads smaller then exe gen makes c and builds program exe
// if any run tool call returns 0 we return 0 right away
int runFullPipeline() {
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

// waits for enter so the output stays on screen before the menu comes back
void pauseEnter() {
    cout << endl << "press Enter...";
    string junk;
    getline(cin, junk);
}

// title box shown once when the program starts
void showBanner() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "           CITU COMPILER" << endl;
    cout << "========================================" << endl;
    cout << "  lex -> parse -> semantic -> ir" << endl;
    cout << "       -> optimize -> exe" << endl;
    cout << "========================================" << endl;
}

// prints the menu options and the choice prompt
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

// option five prints the current source file line by line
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

// option three runs the compiled program exe
// needs option one or two to have been done first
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

// main is the menu loop
// it shows the banner once then keeps showing the menu until the user types zero
// or input ends on eof
// each choice calls one of the helpers above
// choice one runs the pipeline on the current sample file
// choice two copies a user file into the sample then runs the pipeline
// choice three runs the exe four rebuilds tools five shows the source
int main() {
    string choice;
    string path;

    showBanner();

    while (1) {
        showMenu();
        // eof or closed input ends the loop
        if (!getline(cin, choice)) break;
        // empty enter just shows the menu again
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
