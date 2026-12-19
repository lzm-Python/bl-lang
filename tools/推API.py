import base64, json, sys, urllib.request

TOKEN = sys.argv[1]
ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
API = "https://api.github.com/repos/lzm-Python/bl-lang"
H = {"Authorization": "token " + TOKEN, "Accept": "application/vnd.github+json",
     "User-Agent": "bl-push"}

def req(method, url, data=None):
    body = json.dumps(data).encode() if data is not None else None
    r = urllib.request.Request(url, data=body, headers=H, method=method)
    with urllib.request.urlopen(r, timeout=60) as f:
        return json.loads(f.read().decode())

FILES = ["bl-src/bl.h", "blc-src/lang.c", "blc-src/main.c", "blc-src/pack.h",
         "blc-src/htmlstub.c", "blc-src/htmlstub.rc", "blui-src/studio.c",
         "examples/hello.rs", "examples/hello.f90", "examples/hello.asm",
         "examples/hello.cs", "examples/hello.vb", "examples/hello.fs",
         "examples/hello.go", "examples/hello.html", "examples/hello.cpp",
         "README.md", "发布说明-0.10.0.md"]

ref = req("GET", API + "/git/ref/heads/main")
parent = ref["object"]["sha"]
print("parent", parent[:7])

entries = []
for rel in FILES:
    import os
    p = os.path.join(ROOT, rel.replace("/", os.sep))
    if not os.path.exists(p):
        print("跳过（本地没有）", rel)
        continue
    data = open(p, "rb").read()
    blob = req("POST", API + "/git/blobs",
               {"content": base64.b64encode(data).decode(), "encoding": "base64"})
    entries.append({"path": rel, "mode": "100644", "type": "blob", "sha": blob["sha"]})
    print("blob", rel, len(data))

tree = req("POST", API + "/git/trees", {"base_tree": parent, "tree": entries})
msg = ("B.L. 0.10.0: blc adds Rust, Fortran, asm, C#, VB, F#, Go, HTML\n\n"
       "- blc/lang.c: eight new front ends (.rs .f90 .asm .cs .vb .fs .go .html)\n"
       "- blc-src/htmlstub.c: GUI-subsystem web shell, opens the page in Edge app mode\n"
       "- toolchain lookup: beside gcc, PATH, common install dirs, clear install hints\n"
       "- blc-src/main.c, pack.h: usage text, PK_HTML\n"
       "- bl-src/bl.h: 0.10.0\n"
       "- blui-src/studio.c: new extensions in the tree, eight keyword tables,\n"
       "  per-language comments, HTML tag colouring; fixed CR-only saving (GT_USECRLF)\n"
       "  and the truncated CRLF save buffer\n"
       "- examples: hello.rs f90 asm cs vb fs go html, restored hello.cpp\n")
commit = req("POST", API + "/git/commits",
             {"message": msg, "tree": tree["sha"], "parents": [parent]})
print("commit", commit["sha"][:7])
req("PATCH", API + "/git/refs/heads/main", {"sha": commit["sha"]})
print("main 更新完成")
