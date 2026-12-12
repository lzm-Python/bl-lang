import json, os, sys, urllib.request
TOKEN = sys.argv[1]
OWNER, REPO = "lzm-Python", "bl-lang"
ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"

def call(method, url, data=None):
    r = urllib.request.Request(url, data=data, method=method)
    r.add_header("Authorization", "Bearer " + TOKEN)
    r.add_header("Accept", "application/vnd.github+json")
    r.add_header("User-Agent", "bl-build")
    if data is not None:
        r.add_header("Content-Type", "application/json")
    try:
        with urllib.request.urlopen(r, timeout=120) as resp:
            return resp.status, json.loads(resp.read().decode() or "{}")
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read().decode() or "{}")

# 1) 删掉两张 PNG 预览
for p in ["bl-预览.png", "blc-预览.png"]:
    st, d = call("GET", "https://api.github.com/repos/%s/%s/contents/%s?ref=main" % (OWNER, REPO, urllib.parse.quote(p)))
    if st == 200:
        body = json.dumps({"message": "drop png preview", "sha": d["sha"], "branch": "main"}).encode()
        st2, d2 = call("DELETE", "https://api.github.com/repos/%s/%s/contents/%s" % (OWNER, REPO, urllib.parse.quote(p)), body)
        print("删除", p, st2)
    else:
        print("仓库里没有", p, st)

# 2) 校验两个资产的真实大小
for v, n, want in [("v0.1.0", "BL-0.1.0-win64.zip", 576820), ("v0.5.0", "BL-0.5.0-win64.zip", 853804)]:
    url = "https://github.com/lzm-Python/bl-lang/releases/download/%s/%s" % (v, n)
    r = urllib.request.Request(url, method="GET")
    r.add_header("Range", "bytes=0-0")
    r.add_header("User-Agent", "bl-build")
    with urllib.request.urlopen(r, timeout=120) as resp:
        cr = resp.headers.get("Content-Range", "")
        total = int(cr.split("/")[-1]) if "/" in cr else -1
    print("%s 线上大小=%d 本地=%d 一致=%s" % (n, total, want, total == want))
