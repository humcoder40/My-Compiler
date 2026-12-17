# ui.py — optional GUI for the Citu compiler
# Saves the editor buffer to samples/sample_input.citu, builds tools into build/
# if needed, runs the same pipeline as citu.cpp, then runs build/program.exe.
# Layout: paste source on top, poocho inputs on the left, log/output on the right.

import os
import subprocess
import threading
import tkinter as tk
from tkinter import font as tkfont

ROOT = os.path.dirname(os.path.abspath(__file__))
SRC_DIR = os.path.join(ROOT, "src")
BUILD_DIR = os.path.join(ROOT, "build")
SAMPLES_DIR = os.path.join(ROOT, "samples")
SAMPLE = os.path.join(SAMPLES_DIR, "sample_input.citu")
MINGW_BIN = r"C:\Users\Asus\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"

BG = "#DDE5EC"
SURFACE = "#F4F7FA"
INK = "#0E1620"
MUTED = "#334155"
LINE = "#94A3B8"
ACCENT = "#0B7A75"
ACCENT_HOVER = "#08635F"
ACCENT_TEXT = "#FFFFFF"
CODE_BG = "#1B2733"
CODE_FG = "#F1F5F9"
OUT_BG = "#15202B"
OUT_FG = "#E2F3E8"

DEFAULT_CODE = """khali asal() shro
    int qeemat1;
    int qeemat2;
    int jama;
    dikhao("Enter first number: ");
    poocho(qeemat1);
    dikhao("Enter second number: ");
    poocho(qeemat2);
    jama medalo qeemat1 + qeemat2;
    dikhao("Total sum is: ", jama);
khatam
"""

STEPS = [
    ("lexer.exe", "lexer.cpp"),
    ("parser.exe", "parser.cpp"),
    ("semantic.exe", "semantic.cpp"),
    ("codegen.exe", "codegen.cpp"),
    ("optimize.exe", "optimize.cpp"),
    ("exe_gen.exe", "exe_gen.cpp"),
]


def pick_font(families, size, weight="normal"):
    """Pick the first installed font from the list (fallback Consolas)."""
    available = set(tkfont.families())
    for name in families:
        if name in available:
            return (name, size, weight)
    return ("Consolas", size, weight)


def make_env():
    """PATH with MinGW so g++ / gcc are found when building tools."""
    env = os.environ.copy()
    path = env.get("PATH", "")
    if MINGW_BIN not in path:
        env["PATH"] = MINGW_BIN + os.pathsep + path
    return env


def run_cmd(cmd, stdin_text=None):
    """Run a process from the project root; capture stdout/stderr as text."""
    return subprocess.run(
        cmd,
        cwd=ROOT,
        env=make_env(),
        input=stdin_text,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        shell=False,
    )


def ensure_build_dir():
    """Create build/ and samples/ if missing."""
    os.makedirs(BUILD_DIR, exist_ok=True)
    os.makedirs(SAMPLES_DIR, exist_ok=True)


def ensure_tool(exe_name, cpp_name, log):
    """Compile src/<cpp> into build/<exe> when the tool binary is missing."""
    ensure_build_dir()
    exe_path = os.path.join(BUILD_DIR, exe_name)
    if os.path.isfile(exe_path):
        return True
    gpp = os.path.join(MINGW_BIN, "g++.exe")
    if not os.path.isfile(gpp):
        gpp = "g++"
    cpp_path = os.path.join(SRC_DIR, cpp_name)
    log("building " + exe_name + "...\n")
    r = run_cmd([gpp, "-o", exe_path, cpp_path])
    if r.returncode != 0:
        log((r.stdout or "") + (r.stderr or ""))
        return False
    return True


class CituUi:
    """Main window: source editor, stdin box, output log, Run button."""

    def __init__(self, root):
        self.root = root
        root.title("Citu")
        root.geometry("1100x780")
        root.minsize(900, 650)
        root.configure(bg=BG)

        self.font_brand = pick_font(["Cascadia Code", "Consolas", "Courier New"], 28, "bold")
        self.font_sub = pick_font(["Cascadia Code", "Consolas", "Courier New"], 12)
        self.font_label = pick_font(["Cascadia Code", "Consolas", "Courier New"], 13, "bold")
        self.font_hint = pick_font(["Cascadia Code", "Consolas", "Courier New"], 11)
        self.font_code = pick_font(["Cascadia Code", "Consolas", "Courier New"], 14)
        self.font_btn = pick_font(["Cascadia Code", "Consolas", "Courier New"], 13, "bold")
        self.font_status = pick_font(["Cascadia Code", "Consolas", "Courier New"], 12)

        self._build_header()
        self._build_body()
        self._build_footer()

    def _build_header(self):
        header = tk.Frame(self.root, bg=INK, height=72)
        header.pack(fill="x")
        header.pack_propagate(False)

        inner = tk.Frame(header, bg=INK)
        inner.pack(fill="both", expand=True, padx=28, pady=16)

        tk.Label(inner, text="CITU", bg=INK, fg="#FFFFFF", font=self.font_brand).pack(anchor="w")

    def _section_label(self, parent, text):
        row = tk.Frame(parent, bg=BG)
        row.pack(fill="x", pady=(0, 8))
        bar = tk.Frame(row, bg=ACCENT, width=5, height=18)
        bar.pack(side="left", padx=(0, 10))
        tk.Label(row, text=text, bg=BG, fg=INK, font=self.font_label).pack(side="left")

    def _text_box(self, parent, height, bg, fg):
        wrap = tk.Frame(parent, bg=LINE, padx=2, pady=2)
        box = tk.Text(
            wrap,
            height=height,
            bg=bg,
            fg=fg,
            insertbackground="#FFFFFF",
            selectbackground=ACCENT,
            selectforeground="#FFFFFF",
            relief="flat",
            borderwidth=0,
            padx=14,
            pady=12,
            font=self.font_code,
            undo=True,
            wrap="none",
        )
        yscroll = tk.Scrollbar(wrap, orient="vertical", command=box.yview)
        box.configure(yscrollcommand=yscroll.set)
        yscroll.pack(side="right", fill="y")
        box.pack(side="left", fill="both", expand=True)
        return wrap, box

    def _build_body(self):
        body = tk.Frame(self.root, bg=BG)
        body.pack(fill="both", expand=True, padx=28, pady=20)

        self._section_label(body, "SOURCE")
        code_wrap, self.code = self._text_box(body, 14, CODE_BG, CODE_FG)
        code_wrap.pack(fill="both", expand=True)
        self.code.insert("1.0", DEFAULT_CODE)

        mid = tk.Frame(body, bg=BG)
        mid.pack(fill="both", expand=True, pady=(20, 0))

        left = tk.Frame(mid, bg=BG)
        left.pack(side="left", fill="both", expand=True, padx=(0, 12))
        self._section_label(left, "PROGRAM INPUT")
        tk.Label(
            left,
            text="one value per line for poocho",
            bg=BG,
            fg=MUTED,
            font=self.font_hint,
        ).pack(anchor="w", pady=(0, 8))
        in_wrap, self.stdin_box = self._text_box(left, 8, CODE_BG, CODE_FG)
        in_wrap.pack(fill="both", expand=True)
        self.stdin_box.insert("1.0", "10\n20\n")

        right = tk.Frame(mid, bg=BG)
        right.pack(side="left", fill="both", expand=True, padx=(12, 0))
        self._section_label(right, "OUTPUT")
        tk.Label(
            right,
            text="compiler log + program result",
            bg=BG,
            fg=MUTED,
            font=self.font_hint,
        ).pack(anchor="w", pady=(0, 8))
        out_wrap, self.out = self._text_box(right, 8, OUT_BG, OUT_FG)
        out_wrap.pack(fill="both", expand=True)

        actions = tk.Frame(body, bg=BG)
        actions.pack(fill="x", pady=(18, 0))

        self.run_btn = tk.Button(
            actions,
            text="  Run  ",
            command=self.on_run,
            bg=ACCENT,
            fg=ACCENT_TEXT,
            activebackground=ACCENT_HOVER,
            activeforeground=ACCENT_TEXT,
            disabledforeground="#D1E8E6",
            relief="flat",
            borderwidth=0,
            padx=22,
            pady=10,
            cursor="hand2",
            font=self.font_btn,
        )
        self.run_btn.pack(side="left")
        self.run_btn.bind("<Enter>", lambda e: self._hover_run(True))
        self.run_btn.bind("<Leave>", lambda e: self._hover_run(False))

        self.clear_btn = tk.Button(
            actions,
            text="  Clear output  ",
            command=self.clear_out,
            bg=SURFACE,
            fg=INK,
            activebackground="#E2E8F0",
            activeforeground=INK,
            relief="solid",
            borderwidth=1,
            padx=18,
            pady=10,
            cursor="hand2",
            font=self.font_btn,
        )
        self.clear_btn.pack(side="left", padx=(12, 0))

    def _hover_run(self, on):
        if str(self.run_btn["state"]) == "disabled":
            return
        self.run_btn.config(bg=ACCENT_HOVER if on else ACCENT)

    def _build_footer(self):
        foot = tk.Frame(self.root, bg=SURFACE, height=44)
        foot.pack(fill="x", side="bottom")
        foot.pack_propagate(False)
        self.status = tk.Label(
            foot,
            text="ready  ·  paste a sample from samples/sample_codes.txt then hit Run",
            bg=SURFACE,
            fg=INK,
            font=self.font_status,
            anchor="w",
        )
        self.status.pack(fill="x", padx=28, pady=10)

    def set_status(self, text):
        def apply():
            self.status.config(text=text)
        self.root.after(0, apply)

    def log(self, text):
        def append():
            self.out.insert("end", text)
            self.out.see("end")
        self.root.after(0, append)

    def clear_out(self):
        self.out.delete("1.0", "end")
        self.set_status("output cleared")

    def on_run(self):
        self.run_btn.config(state="disabled", bg="#6A9A97")
        self.clear_out()
        self.out.insert("end", "starting...\n")
        self.set_status("running pipeline...")
        code = self.code.get("1.0", "end")
        stdin_text = self.stdin_box.get("1.0", "end")
        threading.Thread(target=self.run_pipeline, args=(code, stdin_text), daemon=True).start()

    def finish(self, ok=True):
        self.run_btn.config(state="normal", bg=ACCENT)
        if ok:
            self.set_status("done  ·  check OUTPUT for program result")
        else:
            self.set_status("failed  ·  see OUTPUT for details")

    def run_pipeline(self, code, stdin_text):
        """Background worker: save sample → ensure tools → run phases → run program.exe."""
        ok = False
        try:
            ensure_build_dir()
            with open(SAMPLE, "w", encoding="utf-8", newline="\n") as f:
                f.write(code.replace("\r\n", "\n"))
            self.log("saved samples/sample_input.citu\n")

            for exe_name, cpp_name in STEPS:
                if not ensure_tool(exe_name, cpp_name, self.log):
                    self.log("FAILED building " + exe_name + "\n")
                    return

            for exe_name, _cpp in STEPS:
                self.set_status("running " + exe_name + "...")
                self.log("\n--- " + exe_name + " ---\n")
                r = run_cmd([os.path.join(BUILD_DIR, exe_name)])
                self.log(r.stdout or "")
                if r.stderr:
                    self.log(r.stderr)
                if r.returncode != 0:
                    self.log("FAILED " + exe_name + " (code " + str(r.returncode) + ")\n")
                    return

            prog = os.path.join(BUILD_DIR, "program.exe")
            if not os.path.isfile(prog):
                self.log("build/program.exe missing after exe_gen\n")
                return

            self.set_status("running program.exe...")
            self.log("\n=== program output ===\n")
            r = run_cmd([prog], stdin_text=stdin_text)
            self.log(r.stdout or "")
            if r.stderr:
                self.log(r.stderr)
            self.log("\n(exit " + str(r.returncode) + ")\n")
            self.log("done.\n")
            ok = r.returncode == 0
        except Exception as e:
            self.log("error: " + str(e) + "\n")
            ok = False
        finally:
            self.root.after(0, lambda: self.finish(ok))


def main():
    root = tk.Tk()
    try:
        root.call("tk", "scaling", 1.25)
    except Exception:
        pass
    CituUi(root)
    root.mainloop()


if __name__ == "__main__":
    main()
