import os, sys
from dulwich import porcelain
from dulwich.repo import Repo

ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
TOKEN = sys.argv[1]
REMOTE = "https://%s@github.com/lzm-Python/bl-lang.git" % TOKEN

SKIP_DIRS = {"dist", "__pycache__", ".git"}
SKIP_EXT = {".exe", ".o", ".obj", ".zip"}

def walk(base):
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS]
        for f in filenames:
            p = os.path.join(dirpath, f)
            rel = os.path.relpath(p, base).replace("\\", "/")
            if os.path.splitext(f)[1].lower() in SKIP_EXT:
                continue
            if rel.startswith("system/"):
                continue
            yield rel, p

repo_dir = os.path.join(ROOT, ".gitrepo")
if os.path.exists(repo_dir):
    import shutil; shutil.rmtree(repo_dir, ignore_errors=True)
os.makedirs(repo_dir)

files = list(walk(ROOT))
print("文件数:", len(files))
added = []
for rel, p in files:
    dst = os.path.join(repo_dir, rel.replace("/", os.sep))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    import shutil; shutil.copy2(p, dst)
    added.append(rel.encode("utf-8"))

repo = Repo.init(repo_dir)
porcelain.add(repo, list(added))
c = porcelain.commit(repo, message=b"B.L. 0.5.0: bl interpreter + blc multi-language entry\n\nC99 handwritten lexer/parser/interpreter/codegen, no third-party deps.\nblc dispatches .bl .c .py .js .java.",
                    author=b"lzm-Python <lzm-Python@users.noreply.github.com>",
                    committer=b"lzm-Python <lzm-Python@users.noreply.github.com>")
print("commit:", c.decode())
repo.refs[b"refs/heads/main"] = c
porcelain.push(repo, REMOTE, "refs/heads/main:refs/heads/main", force=False)
porcelain.tag(repo, b"v0.5.0", c)
porcelain.push(repo, REMOTE, "refs/tags/v0.5.0:refs/tags/v0.5.0")
print("推送完成")
