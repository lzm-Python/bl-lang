import os, shutil, sys
from dulwich import porcelain
from dulwich.repo import Repo

ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
TOKEN = sys.argv[1]
URL = "https://%s@github.com/lzm-Python/bl-lang.git" % TOKEN
WORK = os.path.join(ROOT, ".gitrepo9")
SKIP_DIRS = {".git", "dist", "out", "__pycache__", "system", ".gitrepo", ".gitrepo9"}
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
msg = ("B.L. 0.9.0: blc adds C++\n\n"
       "- blc: new C++ backend (.cpp/.cc/.cxx/.c++), g++ -std=c++17 -O2 -static,\n"
       "  so libstdc++ is inside the exe and it runs on machines without MinGW.\n"
       "  .c builds now -static too. .h/.hpp/.hxx are rejected as headers.\n"
       "- blc: .bl builds no longer drop the temp C next to the source; it goes to\n"
       "  %TEMP%\\blc_t<pid> and is cleaned up, so hand-written .c files survive.\n"
       "- installer now ships blrt.c/blrt.h beside blc.exe so .bl works anywhere.\n"
       "- blui-src/studio.c: BLC Studio, a VS Code style IDE written from scratch in\n"
       "  Win32 + C99 (dark theme, activity bar, tree, tabs, gutter, syntax colours\n"
       "  for bl/c/cpp/py/js/java, output+problems panels, drag-drop, Ctrl+B/F5).\n"
       "- bl-src/bl.h bumps the version to 0.9.0.\n"
       "- drop the old single-dialog blstudio workbench.\n")
c = porcelain.commit(repo, message=msg.encode(),
                     author=b"lzm-Python <lzm-Python@users.noreply.github.com>",
                     committer=b"lzm-Python <lzm-Python@users.noreply.github.com>")
print("commit", c.decode())
porcelain.push(repo, URL, "refs/heads/main:refs/heads/main")
print("main 推完")

