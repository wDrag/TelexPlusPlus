"""Package the source of the current commit and its tested Windows binary."""
import hashlib
from pathlib import Path
import subprocess as sp
import shutil
import sys
import zipfile

root = Path(__file__).resolve().parent
def git(*args):
    return sp.check_output(["git", "-C", root, *args]).decode().strip()

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

if git("status", "--porcelain"):
    sys.exit("Commit the intended changes before packaging.")
commit = git("rev-parse","HEAD")
folder = root / "dist" / commit[:12]
folder.mkdir(parents=True,exist_ok=False)
release = folder / "release"
release.mkdir()
archive = release / "Telex++-source.zip"
git("archive","--format=zip","--output=" + str(archive),commit)
checkout = folder / "clean"
with zipfile.ZipFile(archive) as source:
    if source.comment.decode()!=commit:
        sys.exit("Unexpected source revision.")
    source.extractall(checkout)
sp.run([sys.executable,"build.py","--test"],cwd=checkout,check=True)
shutil.copy2(checkout / "build" / "Telex++.exe", release)
for name in ["LICENSE","README.md","README.vi.md","ORIGIN.md","CITATION.cff",
             "THIRD_PARTY_NOTICES.md","CHANGELOG.md","CHANGELOG.vi.md"]:
    shutil.copy2(checkout / name, release)
for name in ["LICENSES","docs"]:
    shutil.copytree(checkout / name,release / name)
(release / "COMMIT.txt").write_text(commit+"\n",encoding="ascii")
items = sorted(p for p in release.rglob("*") if p.is_file())
manifest = "".join(f"{digest(p)}  {p.relative_to(release).as_posix()}\n" for p in items)
(release / "SHA256.txt").write_text(manifest,encoding="ascii",newline="\n")
print("Packaged",commit,release)
print("SHA256",digest(release / "Telex++.exe"))
