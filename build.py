#!/usr/bin/env python3
"""Builds dist/more-dynamite.zip. Needs Python 3.8+ and LLVM (on Windows: winget install LLVM.LLVM)."""
import pathlib, shutil, subprocess, sys, zipfile

ROOT = pathlib.Path(__file__).resolve().parent
OUT, DIST = ROOT / "build", ROOT / "dist"
CC = ["--target=x86_64-pc-windows-msvc", "-c", "-O2", "-Wall", "-Wextra", "-Werror"]
CXX = CC + ["-std=c++17", "-ffreestanding", "-fno-exceptions", "-fno-rtti", "-fno-stack-protector",
            "-fno-threadsafe-statics", "-fno-builtin"]


def tool(name):
    if sys.platform == "win32":
        p = pathlib.Path(r"C:\Program Files\LLVM\bin") / (name + ".exe")
        if p.exists():
            return str(p)
    found = shutil.which(name) or shutil.which(name + "-18")
    if not found:
        sys.exit(f"{name} was not found. Install LLVM first (see README.md).")
    return found


def main():
    for d in (OUT, DIST):
        shutil.rmtree(d, ignore_errors=True)
        d.mkdir()
    objects = []
    for src in (ROOT / "src/more-dynamite.cpp", ROOT / "sdk/runtime.cpp", ROOT / "sdk/runtime.S"):
        obj = OUT / (src.name + ".obj")
        subprocess.run([tool("clang"), *(CC if src.suffix == ".S" else CXX), str(src), "-o", str(obj)], check=True)
        objects.append(str(obj))
    dll = DIST / "more-dynamite.dll"
    subprocess.run([tool("lld-link"), "/dll", "/noentry", "/nodefaultlib", "/machine:x64", "/Brepro", "/dynamicbase",
                    "/nxcompat", "/opt:ref", f"/out:{dll}", f"/implib:{OUT / 'more-dynamite.lib'}", *objects], check=True)
    with zipfile.ZipFile(DIST / "more-dynamite.zip", "w", zipfile.ZIP_DEFLATED) as z:
        z.write(dll, "more-dynamite/more-dynamite.dll")
        z.write(ROOT / "src/mod.ini", "more-dynamite/mod.ini")
        z.write(ROOT / "src/config.ini", "more-dynamite/config.ini")
        z.write(ROOT / "src/settings.ini", "more-dynamite/settings.ini")
        z.write(ROOT / "LICENSE", "more-dynamite/LICENSE.txt")
    print("Built", DIST / "more-dynamite.zip")


if __name__ == "__main__":
    main()
