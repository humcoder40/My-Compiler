// citu.cpp — menu driver (orchestrates the pipeline, no compiler logic here)
// Builds stage tools into build/*.exe; runs lex→parse→semantic→codegen→optimize→exe_gen
// Inputs: samples/sample_input.citu (and copies for custom files); outputs live under build/

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
using namespace std;

// use backslashes for Windows system() / cmd.exe (forward slash breaks: 'build' is not recognized)
const string SRC_DIR = "src\\";
const string BUILD_DIR = "build\\";
const string SAMPLE_FILE = "samples\\sample_input.citu";

// --- toolchain paths ---

string gppPath() {
    string full = "C:\\Users\\Asus\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\g++.exe";
    ifstream check(full.c_str());
    if (check.is_open()) {
        check.close();
        return full;
    }
    return "g++";
}

string quotePath(const string& s) {
    if (s.find(' ') == string::npos) return s;
    return "\"" + s + "\"";
}

int fileExists(const string& path) {
    ifstream fin(path.c_str());
    if (!fin.is_open()) return 0;
    fin.close();
    return 1;
}

// make sure build/ exists (tools write outputs there)
void ensureBuildDir() {
#ifdef _WIN32
    _mkdir("build");
#else
    mkdir("build", 0755);
#endif
}

// --- run / build stage exes in build/ ---

int runTool(const string& exeName) {
    string path = BUILD_DIR + exeName;
    if (!fileExists(path)) {
        cout << "missing " << path << " (build tools first)" << endl;
        return 0;
    }
    cout << endl << ">>> " << path << endl;
    // always quote so cmd.exe does not treat build/foo.exe "/" as a switch
    string cmd = "\"" + path + "\"";
    int code = system(cmd.c_str());
    if (code != 0) {
        cout << exeName << " failed code " << code << endl;
        return 0;
    }
    return 1;
}

// compile one stage: src/foo.cpp -> build/foo.exe
int buildOneTool(const string& cppName, const string& exeName) {
    ensureBuildDir();
    string gpp = gppPath();
    string cppPath = SRC_DIR + cppName;
    string exePath = BUILD_DIR + exeName;
    string cmd = quotePath(gpp) + " -o " + quotePath(exePath) + " " + quotePath(cppPath);
    cout << "building " << exePath << " ..." << endl;
    int code = system(cmd.c_str());
    if (code != 0) {
        cout << "build failed: " << exeName << endl;
        return 0;
    }
    return 1;
}

int buildAllTools() {
    if (!buildOneTool("lexer.cpp", "lexer.exe")) return 0;
    if (!buildOneTool("parser.cpp", "parser.exe")) return 0;
    if (!buildOneTool("semantic.cpp", "semantic.exe")) return 0;
    if (!buildOneTool("codegen.cpp", "codegen.exe")) return 0;
    if (!buildOneTool("optimize.cpp", "optimize.exe")) return 0;
    if (!buildOneTool("exe_gen.cpp", "exe_gen.exe")) return 0;
    cout << "all tools ready in build/" << endl;
    return 1;
}

int ensureTools() {
    if (fileExists(BUILD_DIR + "lexer.exe") && fileExists(BUILD_DIR + "parser.exe")
        && fileExists(BUILD_DIR + "semantic.exe") && fileExists(BUILD_DIR + "codegen.exe")
        && fileExists(BUILD_DIR + "optimize.exe") && fileExists(BUILD_DIR + "exe_gen.exe")) {
        return 1;
    }
    cout << "some tools missing, building..." << endl;
    return buildAllTools();
}

// copy user file to samples/sample_input.citu (lexer reads that name)
int copyFileToSample(const string& src) {
    ifstream fin(src.c_str());
    if (!fin.is_open()) {
        cout << "cant open " << src << endl;
        return 0;
    }
    ofstream fout(SAMPLE_FILE.c_str());
    if (!fout.is_open()) {
        cout << "cant write " << SAMPLE_FILE << endl;
        return 0;
    }
    string line;
    while (getline(fin, line)) {
        fout << line << "\n";
    }
    fin.close();
    fout.close();
    cout << "using source: " << src << " -> " << SAMPLE_FILE << endl;
    return 1;
}

// Run all six stages in order (tokens → tree → symbols → ir → ir_opt → program.exe)
int runFullPipeline() {
    ensureBuildDir();
    if (!ensureTools()) return 0;
    if (!runTool("lexer.exe")) return 0;
    if (!runTool("parser.exe")) return 0;
    if (!runTool("semantic.exe")) return 0;
    if (!runTool("codegen.exe")) return 0;
    if (!runTool("optimize.exe")) return 0;
    if (!runTool("exe_gen.exe")) return 0;
    cout << endl << "pipeline done. build/program.exe is ready." << endl;
    return 1;
}

// --- menu UI ---

void pauseEnter() {
    cout << endl << "press Enter...";
    string junk;
    getline(cin, junk);
}

void showBanner() {
    cout << endl;
    cout << "========================================" << endl;
    cout << "           CITU COMPILER" << endl;
    cout << "========================================" << endl;
    cout << "  lex -> parse -> semantic -> ir" << endl;
    cout << "       -> optimize -> exe" << endl;
    cout << "  src/  samples/  build/" << endl;
    cout << "========================================" << endl;
}

void showMenu() {
    cout << endl;
    cout << "1) Compile samples/sample_input.citu (full pipeline)" << endl;
    cout << "2) Compile another .citu file" << endl;
    cout << "3) Run build/program.exe" << endl;
    cout << "4) Rebuild all compiler tools" << endl;
    cout << "5) Show current sample_input.citu" << endl;
    cout << "0) Exit" << endl;
    cout << endl << "choice: ";
}

void showSample() {
    ifstream fin(SAMPLE_FILE.c_str());
    if (!fin.is_open()) {
        cout << "no " << SAMPLE_FILE << " yet" << endl;
        return;
    }
    cout << endl << "---- " << SAMPLE_FILE << " ----" << endl;
    string line;
    while (getline(fin, line)) {
        cout << line << endl;
    }
    fin.close();
    cout << "--------------------------" << endl;
}

void runProgram() {
    string exePath = BUILD_DIR + "program.exe";
    if (!fileExists(exePath)) {
        cout << "no build/program.exe - compile first (option 1 or 2)" << endl;
        return;
    }
    cout << endl << "running " << exePath << " (type inputs if asked)" << endl;
    cout << "----------------------------------------" << endl;
    string cmd = "\"" + exePath + "\"";
    system(cmd.c_str());
    cout << "----------------------------------------" << endl;
}

int main() {
    string choice;
    string path;

    ensureBuildDir();
    showBanner();

    while (1) {
        showMenu();
        if (!getline(cin, choice)) break;
        if (choice.size() == 0) continue;

        if (choice == "0") {
            cout << "bye" << endl;
            break;
        } else if (choice == "1") {
            if (!fileExists(SAMPLE_FILE)) {
                cout << SAMPLE_FILE << " missing" << endl;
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
