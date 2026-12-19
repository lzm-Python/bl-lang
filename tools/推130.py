# -*- coding: utf-8 -*-
"""把 1.3.0 的源码推上 lzm-Python/bl-lang，打 v1.3.0 tag，建 Release 并传 zip。

用法： python tools\推130.py <token>            # 只算差异，不推
       python tools\推130.py <token> --push     # 真推
       python tools\推130.py <token> --push --release

github.com:443 这台机器连不上，只有 api.github.com 通，所以走 Git Data API：
blob -> tree -> commit -> 改 ref，一次提交，不靠 git 客户端。
"""
import base64
import hashlib
import json
import os
import sys
import urllib.error
import urllib.request

ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
OWNER, REPO = "lzm-Python", "bl-lang"
API = "https://api.github.com"
ZIP = os.path.join(ROOT, "BL-1.3.0-win64.zip")
TAG = "v1.3.0"

SKIP_DIRS = {".git", ".gitrepo", ".gitrepo9", ".gitrepo10", "out", "dist", "__pycache__", "system"}
SKIP_EXT = {".exe", ".o", ".obj", ".zip", ".launch", ".png"}

TOKEN = None


class KeepMethodRedirect(urllib.request.HTTPRedirectHandler):
    """urllib 默认只对 GET/HEAD 跟着 307 走，POST/PATCH 上来就抛错。
    GitHub 的资产上传会 307 到另一个主机，这里自己接住。"""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if code in (307, 308):
            new = urllib.request.Request(newurl, data=req.data, headers=dict(req.headers))
            new.method = req.get_method()
            return new
        return super().redirect_request(req, fp, code, msg, headers, newurl)


OPENER = urllib.request.build_opener(KeepMethodRedirect)


def req(method, url, data=None, raw=None, ctype="application/json"):
    body = raw if raw is not None else (json.dumps(data).encode() if data is not None else None)
    r = urllib.request.Request(url, data=body, method=method, headers={
        "Authorization": "Bearer " + TOKEN,
        "Accept": "application/vnd.github+json",
        "User-Agent": "bl-push",
        "Content-Type": ctype,
    })
    try:
        with OPENER.open(r, timeout=180) as f:
            txt = f.read().decode()
    except urllib.error.HTTPError as e:
        print("!! %s %s -> %s %s" % (method, url, e.code, e.read().decode()[:300]))
        raise
    return json.loads(txt) if txt.strip() else {}


def walk():
    for dirpath, dirnames, filenames in os.walk(ROOT):
        rel_dir = os.path.relpath(dirpath, ROOT).replace("\\", "/")
        dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS]
        if rel_dir.startswith("runtime"):
            dirnames[:] = [d for d in dirnames if d not in ("py3139", "jre21")]
        for f in sorted(filenames):
            if os.path.splitext(f)[1].lower() in SKIP_EXT:
                continue
            p = os.path.join(dirpath, f)
            rel = os.path.relpath(p, ROOT).replace("\\", "/")
            yield rel, p


def blob_sha(data):
    h = hashlib.sha1()
    h.update(b"blob %d\0" % len(data))
    h.update(data)
    return h.hexdigest()


def main():
    global TOKEN
    TOKEN = sys.argv[1]
    do_push = "--push" in sys.argv
    do_release = "--release" in sys.argv

    ref = req("GET", "%s/repos/%s/%s/git/ref/heads/main" % (API, OWNER, REPO))
    head = ref["object"]["sha"]
    commit = req("GET", "%s/repos/%s/%s/git/commits/%s" % (API, OWNER, REPO, head))
    base_tree = commit["tree"]["sha"]
    tree = req("GET", "%s/repos/%s/%s/git/trees/%s?recursive=1" % (API, OWNER, REPO, base_tree))
    remote = {e["path"]: e["sha"] for e in tree["tree"] if e["type"] == "blob"}
    print("远端 main =", head[:8], "文件数", len(remote))

    same = changed = added = 0
    entries = []
    for rel, p in walk():
        data = open(p, "rb").read()
        sha = blob_sha(data)
        if rel in remote and remote[rel] == sha:
            same += 1
            continue
        if rel in remote:
            changed += 1
            print("  改", rel)
        else:
            added += 1
            print("  新", rel)
        if do_push:
            b = req("POST", "%s/repos/%s/%s/git/blobs" % (API, OWNER, REPO),
                    {"content": base64.b64encode(data).decode(), "encoding": "base64"})
            sha = b["sha"]
        entries.append({"path": rel, "mode": "100644", "type": "blob", "sha": sha})

    gone = sorted(set(remote) - {rel for rel, _ in walk()})
    print("没变 %d，改 %d，新 %d，远端多出 %d" % (same, changed, added, len(gone)))
    if gone:
        print("远端有、本地没了（这次不删）:", gone[:10])

    if not do_push:
        print("只是看差异，没推。加 --push 才推。")
        return

    if not entries:
        print("没内容可推")
        return

    new_tree = req("POST", "%s/repos/%s/%s/git/trees" % (API, OWNER, REPO),
                   {"base_tree": base_tree, "tree": entries})
    msg = ("B.L. 1.3.0: language 0.4, ten natural-language keyword sets\n\n"
           "Keywords and all 62 builtins now have ja/ko/ru/fr/de/es/pt/ar spellings.\n"
           "Pick one with a first-line #!ja directive, bl -l ja, or BL_LANG=ja.\n"
           "Aliases are rewritten to the canonical Chinese name in the lexer, so the\n"
           "interpreter and blc-compiled exes share exactly one code path.\n"
           "Also: Windows argv is now read as UTF-16 and converted to UTF-8, so\n"
           "non-ASCII code and paths survive the 936 code page.\n"
           "New: bl -langs, bl -kw <code>, .lang in the REPL, examples\\lang\\*.")
    new_commit = req("POST", "%s/repos/%s/%s/git/commits" % (API, OWNER, REPO),
                     {"message": msg, "tree": new_tree["sha"], "parents": [head]})
    req("PATCH", "%s/repos/%s/%s/git/refs/heads/main" % (API, OWNER, REPO),
        {"sha": new_commit["sha"], "force": False})
    print("main 推到", new_commit["sha"])

    try:
        req("POST", "%s/repos/%s/%s/git/refs" % (API, OWNER, REPO),
            {"ref": "refs/tags/" + TAG, "sha": new_commit["sha"]})
        print("tag", TAG, "打好")
    except urllib.error.HTTPError as e:
        print("tag 出错（可能已存在）", e.code, e.read().decode()[:200])

    if do_release:
        body = open(os.path.join(ROOT, "发布说明-语言0.4.md"), encoding="utf-8").read()
        try:
            rel = req("POST", "%s/repos/%s/%s/releases" % (API, OWNER, REPO), {
                "tag_name": TAG, "target_commitish": "main",
                "name": "B.L. 1.3.0（语言 0.4：十种语言的写法）", "body": body,
                "draft": False, "prerelease": False,
            })
        except urllib.error.HTTPError as e:
            print("建 Release 出错", e.code, e.read().decode()[:300])
            rel = req("GET", "%s/repos/%s/%s/releases/tags/%s" % (API, OWNER, REPO, TAG))
        print("Release", rel["id"], rel["html_url"])
        name = os.path.basename(ZIP)
        for a in rel.get("assets", []):
            if a["name"] == name:
                req("DELETE", "%s/repos/%s/%s/releases/assets/%d" % (API, OWNER, REPO, a["id"]))
                print("旧资产删了", a["id"])
        data = open(ZIP, "rb").read()
        up = "https://uploads.github.com/repos/%s/%s/releases/%d/assets?name=%s" % (OWNER, REPO, rel["id"], name)
        try:
            a = req("POST", up, raw=data, ctype="application/zip")
            print("资产:", a.get("name"), a.get("size"), a.get("browser_download_url"))
        except urllib.error.HTTPError as e:
            print("传资产出错", e.code, e.read().decode()[:300])


if __name__ == "__main__":
    main()
