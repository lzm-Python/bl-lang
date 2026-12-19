# -*- coding: utf-8 -*-
"""把项目目录里的全部源码/文档推到 lzm-Python/quiddre-blc（走 api.github.com，不用 git 协议）。
规则：跳过构建产物与二进制，整棵树对齐本地（远端多余文件会被删掉）。
"""
import base64, json, os, sys, time, urllib.request

ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
OWNER, REPO = "lzm-Python", "quiddre-blc"
TOKEN = os.environ.get("BL_GH_TOKEN") or ""
SKIP_DIRS = {"out", "dist", "__pycache__", ".gitrepo", ".gitrepo9", ".gitrepo10",
             "runtime", "system", ".skills", ".git"}
SKIP_EXT = {".exe", ".o", ".obj", ".zip", ".png", ".pdb", ".log", ".pyc", ".dll"}
API = "https://api.github.com"


def req(method, url, data=None):
    body = json.dumps(data).encode() if data is not None else None
    r = urllib.request.Request(url, data=body, method=method, headers={
        "Authorization": "Bearer " + TOKEN,
        "Accept": "application/vnd.github+json",
        "User-Agent": "bl-push",
        "Content-Type": "application/json",
    })
    with urllib.request.urlopen(r, timeout=90) as f:
        return json.loads(f.read().decode())


def collect():
    out = []
    for dp, dns, fns in os.walk(ROOT):
        dns[:] = [d for d in dns if d not in SKIP_DIRS]
        for fn in fns:
            p = os.path.join(dp, fn)
            if os.path.splitext(fn)[1].lower() in SKIP_EXT:
                continue
            rel = os.path.relpath(p, ROOT).replace("\\", "/")
            out.append((rel, p))
    return out


def main():
    files = collect()
    print("本地文件 %d 个" % len(files))
    ref = req("GET", "%s/repos/%s/%s/git/ref/heads/main" % (API, OWNER, REPO))
    base_sha = ref["object"]["sha"]
    commit = req("GET", "%s/repos/%s/%s/git/commits/%s" % (API, OWNER, REPO, base_sha))
    base_tree = commit["tree"]["sha"]
    print("远端 main =", base_sha[:8], "tree", base_tree[:8])

    entries = []
    for i, (rel, p) in enumerate(files, 1):
        raw = open(p, "rb").read()
        blob = req("POST", "%s/repos/%s/%s/git/blobs" % (API, OWNER, REPO), {
            "content": base64.b64encode(raw).decode(),
            "encoding": "base64",
        })
        entries.append({"path": rel, "mode": "100644", "type": "blob", "sha": blob["sha"]})
        if i % 20 == 0:
            print("  blob %d/%d" % (i, len(files)))

    tree = req("POST", "%s/repos/%s/%s/git/trees" % (API, OWNER, REPO),
               {"tree": entries})  # 不带 base_tree：整树替换，与本地一致
    new = req("POST", "%s/repos/%s/%s/git/commits" % (API, OWNER, REPO), {
        "message": "B.L. 1.0.0：全量源码对齐，14 种语言收口",
        "tree": tree["sha"],
        "parents": [base_sha],
    })
    req("PATCH", "%s/repos/%s/%s/git/refs/heads/main" % (API, OWNER, REPO),
        {"sha": new["sha"], "force": False})
    print("新 commit =", new["sha"])
    print("https://github.com/%s/%s/commit/%s" % (OWNER, REPO, new["sha"]))


if __name__ == "__main__":
    main()
