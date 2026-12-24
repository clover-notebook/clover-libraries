"""Builds and runs every complete program in the documentation, in C and C++.

python tests/examples.py C_COMPILER CXX_COMPILER [FOLDER_OF_HEADERS...]

The folders are those of tsf.h, microui.h and raylib.h. A program that opens a
window is only compiled. What a program prints must be the text block after it."""
import os, pathlib, re, subprocess, sys, tempfile

root = pathlib.Path(__file__).resolve().parent.parent
c, cpp, *more = sys.argv[1:]
libraries = [p.parent for p in root.glob("*/README.md")]
include = [f"-I{folder}" for folder in [*libraries, *map(os.path.abspath, more)]]
programs = 0
for page in sorted(root.glob("**/README.md")):
    if "build" in page.relative_to(root).parts:
        continue
    text = page.read_text(encoding="utf-8")
    for match in re.finditer(r"```c\n(.*?)```\s*(?:It prints:\s*)?(?:```text\n(.*?)```)?", text, re.S):
        code, printed = match.groups()
        if "main(" not in code:
            continue
        for compiler, name in ((c, "main.c"), (cpp, "main.cpp")):
            if name == "main.cpp" and "soundfont.h" in code:
                continue  # Its soundfont.c is C.
            with tempfile.TemporaryDirectory() as folder:
                path = pathlib.Path(folder, name)
                path.write_text(code, encoding="utf-8")
                window = "raylib.h" in code
                command = [compiler, "-Wall", *include, name]
                command += ["-c"] if window else ["-o", "main"]
                if "soundfont.h" in code:
                    command.append(str(root / "soundfont/soundfont.c"))
                if not window:
                    command.append("-lm")
                subprocess.run(command, cwd=folder, check=True)
                if not window:
                    run = subprocess.run(["./main"], cwd=folder, capture_output=True, text=True)
                    where = f"{page.relative_to(root)} ({name}):\n{code}"
                    if run.returncode or (printed is not None and run.stdout != printed):
                        sys.exit(f"{where}\n{run.stdout}{run.stderr}")
                    draws = re.search(r'"(plot|picture|sound)\.h"', code)
                    if draws and not pathlib.Path(folder, "clover-output.html").exists():
                        sys.exit(f"No page from {where}")
        programs += 1
print(f"{programs} programs of the documentation work.")
