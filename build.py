"""Build the native Windows x64 application and isolated checks with LLVM-MinGW."""
import argparse
import concurrent.futures
import os
from pathlib import Path
import subprocess as sp

os.chdir(Path(__file__).resolve().parent)
parser = argparse.ArgumentParser()
parser.add_argument("--test", action="store_true", help="run synthetic and hidden-control tests")
parser.add_argument("--incremental", action="store_true", help="reuse current object files")
args = parser.parse_args()
out = Path("build")
out.mkdir(exist_ok=True)
os.environ["SOURCE_DATE_EPOCH"] = "1797681600"
flags = ["-std=c++17", "-include", "windows.h", "-O2", "-DUNICODE", "-D_UNICODE", "-DNOMINMAX",
         "-D_WIN32_WINNT=0x0A00", "-DNDEBUG", "-Iengine", "-Isrc",
         "-ffunction-sections", "-fdata-sections", "-Wno-unknown-pragmas"]
link = ["-static", "-Wl,--gc-sections,--no-insert-timestamp", "-s",
        "-luser32", "-lshell32", "-lcomctl32", "-ladvapi32", "-lgdi32",
        "-lole32", "-luuid", "-lcomdlg32", "-lversion", "-lshlwapi"]
sources = sorted([*Path("engine").glob("*.cpp"), *Path("src").glob("*.cpp")])
headers = [p for d in ("engine", "src") for p in Path(d).rglob("*") if p.suffix in (".h",".inc")]
def compile_unit(p):
    obj = out / (p.stem + ".o")
    if not (args.incremental and obj.exists() and
            obj.stat().st_mtime > max(x.stat().st_mtime for x in [p, *headers, Path(__file__)])):
        sp.run(["clang++", *flags, "-c", p, "-o", obj], check=True)
    return obj

with concurrent.futures.ThreadPoolExecutor(4) as pool:
    objects = list(pool.map(compile_unit, sources))
if Path("src/app.rc").exists():
    resource = out / "resources.o"
    sp.run(["windres", "-c", "65001", "-i", "src/app.rc", "-o", resource], check=True)
    objects.append(resource)
if Path("src/main.cpp").exists():
    sp.run(["clang++", "-municode", "-mwindows", *objects, *link, "-o", out / "Telex++.exe"], check=True)
if args.test:
    check = out / "checks.exe"
    test_units = [compile_unit(p) for p in sorted(Path("tests").glob("*.cpp"))]
    sp.run(["clang++", *test_units, *(o for o in objects if o.stem != "main"), *link, "-o", check], check=True)
    sp.run([check], check=True, timeout=90)
