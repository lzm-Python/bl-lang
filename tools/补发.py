import json, os, sys, base64, urllib.request, urllib.parse
TOKEN = sys.argv[1]
OWNER, REPO = "lzm-Python", "bl-lang"
ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
API, UP = "https://api.github.com", "https://uploads.github.com"

def call(method, url, data=None, ctype="application/json"):
    r = urllib.request.Request(url, data=data, method=method)
    r.add_header("Authorization", "Bearer " + TOKEN)
    r.add_header("Accept", "application/vnd.github+json")
    r.add_header("User-Agent", "bl-build")
    if data is not None:
        r.add_header("Content-Type", ctype)
    try:
        with urllib.request.urlopen(r, timeout=600) as resp:
            return resp.status, json.loads(resp.read().decode() or "{}")
    except urllib.error.HTTPError as e:
        print("!! %s %s -> %d %s" % (method, url.split("?")[0], e.code, e.read().decode()[:300]))
        raise

# 1) 更新 release 正文
body = open(os.path.join(ROOT, "发布说明-0.5.0.md"), encoding="utf-8").read()
st, rel = call("GET", "%s/repos/%s/%s/releases/tags/v0.5.0" % (API, OWNER, REPO))
st, rel = call("PATCH", "%s/repos/%s/%s/releases/%d" % (API, OWNER, REPO, rel["id"]),
              json.dumps({"body": body}).encode())

# 2) 删掉旧资产，重传新的
for a in rel.get("assets", []):
    if a["name"] == "BL-0.5.0-win64.zip":
        print("删旧资产", call("DELETE", "%s/repos/%s/%s/releases/assets/%d" % (API, OWNER, REPO, a["id"]))[0])
url = rel["upload_url"].split("{")[0] + "?name=BL-0.5.0-win64.zip"
zp = os.path.join(ROOT, "dist", "B.L. 0.5.0 win64.zip")
data = open(zp, "rb").read()
st, d = call("POST", url, data, "application/octet-stream")
print("新资产 %s %d 字节 state=%s" % (d["name"], d["size"], d["state"]))
print(d["browser_download_url"])

# 3) 更新 lang.c 到仓库
src = os.path.join(ROOT, "blc-src", "lang.c")
st, cur = call("GET", "%s/repos/%s/%s/contents/blc-src/lang.c?ref=main" % (API, OWNER, REPO))
st, r = call("PUT", "%s/repos/%s/%s/contents/blc-src/lang.c" % (API, OWNER, REPO),
             json.dumps({"message": "java runner: force GBK stdout (Java 21 defaults to UTF-8, mojibake in cmd)",
                         "content": base64.b64encode(open(src, "rb").read()).decode(),
                         "sha": cur["sha"], "branch": "main"}).encode())
print("lang.c 更新", st)

