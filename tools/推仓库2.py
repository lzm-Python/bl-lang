"""把工作目录的源码推到 lzm-Python/bl-lang：
   clone -> 同步文件 -> commit -> push main -> 打三个 tag -> push tags

用法： python tools\推仓库2.py <token>
"""

import os, shutil, sys
from dulwich import porcelain
from dulwich.repo import Repo

ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
TOKEN = sys.argv[1]
OWNER, REPO = "lzm-Python", "bl-lang"
URL = "https://%s@github.com/%s/%s.git" % (TOKEN, OWNER, REPO)
WORK = os.path.join(ROOT, ".gitrepo")

SKIP_DIRS = {".git", "dist", "out", "__pycache__", "system", ".gitrepo"}
SKIP_DIRS_UNDER_RUNTIME = {"py3139", "jre21"}
SKIP_EXT = {".exe", ".o", ".obj", ".zip", ".launch"}

def is_skip_dir(dirpath, name):
    if name in SKIP_DIRS:
        return True
    if os.path.basename(dirpath) == "runtime" and name in SKIP_DIRS_UNDER_RUNTIME:
        return True
    return False

def walk(base):
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames[:] = [d for d in dirnames if not is_skip_dir(dirpath, d)]
        for f in sorted(filenames):
            p = os.path.join(dirpath, f)
            rel = os.path.relpath(p, base).replace("\\", "/")
            if os.path.splitext(f)[1].lower() in SKIP_EXT:
                continue
            yield rel, p

if os.path.exists(WORK):
    shutil.rmtree(WORK, ignore_errors=True)
print("clone ...")
repo = porcelain.clone(URL, WORK, checkout=True)
print("本地文件同步 ...")
count = 0
for rel, p in walk(ROOT):
    dst = os.path.join(WORK, rel.replace("/", os.sep))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(p, dst)
    count += 1
print("拷了", count, "个文件")

porcelain.add(repo, [b"."])
msg = (b"B.L. 0.8.0: self-contained multi-language builds\n\n"
       b"blc can compile .bl .c .py .js .java. .py embeds CPython 3.13,\n"
       b".js embeds QuickJS, .java uses javac (optionally embeds a jlink'd JRE).\n"
       b"Source is one tree, -DBL_STAGE=1/2/3 builds 0.6.0/0.7.0/0.8.0.")
c = porcelain.commit(repo, message=msg,
                     author=b"lzm-Python <lzm-Python@users.noreply.github.com>",
                     committer=b"lzm-Python <lzm-Python@users.noreply.github.com>")
print("commit", c.decode())
porcelain.push(repo, URL, "refs/heads/main:refs/heads/main")
print("main 推完")

for tag in (b"v0.6.0", b"v0.7.0", b"v0.8.0"):
    repo.refs[b"refs/tags/" + tag] = c
porcelain.push(repo, URL, "refs/tags/v0.6.0:refs/tags/v0.6.0")
porcelain.push(repo, URL, "refs/tags/v0.7.0:refs/tags/v0.7.0")
porcelain.push(repo, URL, "refs/tags/v0.8.0:refs/tags/v0.8.0")
print("三个 tag 推完")
