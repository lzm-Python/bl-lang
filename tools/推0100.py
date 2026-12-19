import os, shutil, sys
from dulwich import porcelain
from dulwich.repo import Repo

ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
TOKEN = sys.argv[1]
URL = "https://%s@github.com/lzm-Python/bl-lang.git" % TOKEN
WORK = os.path.join(ROOT, ".gitrepo10")
SKIP_DIRS = {".git", "dist", "out", "__pycache__", "system", ".gitrepo", ".gitrepo10"}
SKIP_RT = {"py3139", "jre21"}
SKIP_EXT = {".exe", ".o", ".obj", ".zip", ".png", ".pyc"}

if not os.path.exists(WORK):
    porcelain.clone(URL, WORK, checkout=True)

def walk(base):
    for dp, dns, fns in os.walk(base):
        dns[:] = [d for d in dns if d not in SKIP_DIRS and not (os.path.basename(dp) == "runtime" and d in SKIP_RT)]
        for f in sorted(fns):
            p = os.path.join(dp, f)
            if os.path.splitext(f)[1].lower() in SKIP_EXT:
                continue
            yield os.path.relpath(p, base).replace("\\", "/"), p

n = 0
for rel, p in walk(ROOT):
    dst = os.path.join(WORK, rel.replace("/", os.sep))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(p, dst)
    n += 1
print("同步", n, "个文件")

repo = Repo(WORK)
for dead in ["blui-src/blstudio.c", "blui-src/blstudio.rc", "blui-src/blstudio.manifest"]:
    fp = os.path.join(WORK, dead.replace("/", os.sep))
    if os.path.exists(fp):
        porcelain.remove(repo, [os.path.relpath(fp, WORK)])
        print("删除", dead)

porcelain.add(repo, [b"."])
msg = ("B.L. 0.10.0: blc adds Rust, Fortran, asm, C#, VB, F#, Go, HTML\n\n"
       "- blc/lang.c: eight new front ends.\n"
       "  .rs        rustc -O --edition 2021\n"
       "  .f90 etc.  gfortran -O2 -static\n"
       "  .asm       nasm -f win64 then gcc -static\n"
       "  .cs .vb .fs  generated minimal csproj/vbproj/fsproj, dotnet publish\n"
       "             single-file (framework dependent, needs .NET 8 runtime)\n"
       "  .go        go build -ldflags \"-s -w\"\n"
       "  .html/.htm packaged with the new blhtml.exe shell\n"
       "- blc-src/htmlstub.c: GUI-subsystem web shell. Reads the appended payload\n"
       "  and opens it in Edge app mode, so a compiled page has no address bar\n"
       "  and no console window.\n"
       "- toolchain lookup: beside gcc, then PATH, then common install dirs, with\n"
       "  a concrete 'install this' message when nothing is found.\n"
       "- blc-src/main.c, pack.h: usage text and PK_HTML.\n"
       "- bl-src/bl.h: version 0.10.0.\n"
       "- blui-src/studio.c: tree lists the new extensions, eight new keyword\n"
       "  tables, per-language comment styles, HTML tag colouring.\n"
       "  Fixed two save bugs: RichEdit stores CR only, so files were written\n"
       "  CR-only (Go rejects that) - now GT_USECRLF; and the CRLF save buffer\n"
       "  was sized by character count, truncating long files.\n"
       "- examples: hello.rs/f90/asm/cs/vb/fs/go/html added, hello.cpp restored.\n")
c = porcelain.commit(repo, message=msg.encode(),
                     author=b"lzm-Python <lzm-Python@users.noreply.github.com>",
                     committer=b"lzm-Python <lzm-Python@users.noreply.github.com>")
print("commit", c.decode())
porcelain.push(repo, URL, "refs/heads/main:refs/heads/main")
print("main 推完")


