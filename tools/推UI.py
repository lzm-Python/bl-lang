import os, shutil, sys
from dulwich import porcelain
from dulwich.repo import Repo

ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
TOKEN = sys.argv[1]
URL = "https://%s@github.com/lzm-Python/bl-lang.git" % TOKEN
WORK = os.path.join(ROOT, ".gitrepo")

SKIP_DIRS = {".git", "dist", "out", "__pycache__", "system", ".gitrepo"}
SKIP_RT = {"py3139", "jre21"}
SKIP_EXT = {".exe", ".o", ".obj", ".zip", ".png"}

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
porcelain.add(repo, [b"."])
msg = (b"Add B.L. Workbench (blstudio) GUI for blc\n\n"
       b"Pure Win32 + C99, static, no third-party libs. Pick a source file, set the\n"
       b"output path, compile, run, open folder. Captures blc output in a log box,\n"
       b"supports drag and drop, and passes -b for Java JRE bundling.")
c = porcelain.commit(repo, message=msg,
                     author=b"lzm-Python <lzm-Python@users.noreply.github.com>",
                     committer=b"lzm-Python <lzm-Python@users.noreply.github.com>")
print("commit", c.decode())
porcelain.push(repo, URL, "refs/heads/main:refs/heads/main")
print("main 推完")
