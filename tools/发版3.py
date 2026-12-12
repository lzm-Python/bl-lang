import json, os, sys, urllib.request
TOKEN = sys.argv[1]
OWNER, REPO = "lzm-Python", "bl-lang"
ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
API = "https://api.github.com"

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
        body = e.read().decode()[:300]
        print("!! %s %s -> %d %s" % (method, url.split("?")[0], e.code, body))
        return e.code, {}

jobs = [
    ("v0.6.0", "B.L. 0.6.0", "发布说明-0.6.0.md", "dist/B.L. 0.6.0 win64.zip", "BL-0.6.0-win64.zip"),
    ("v0.7.0", "B.L. 0.7.0", "发布说明-0.7.0.md", "dist/B.L. 0.7.0 win64.zip", "BL-0.7.0-win64.zip"),
    ("v0.8.0", "B.L. 0.8.0", "发布说明-0.8.0.md", "dist/B.L. 0.8.0 win64.zip", "BL-0.8.0-win64.zip"),
]

for tag, title, notes, zrel, zname in jobs:
    body = open(os.path.join(ROOT, notes), encoding="utf-8").read()
    payload = json.dumps({"tag_name": tag, "name": title, "body": body,
                          "draft": False, "prerelease": False,
                          "target_commitish": "main"}).encode()
    st, rel = call("POST", "%s/repos/%s/%s/releases" % (API, OWNER, REPO), payload)
    if st not in (200, 201):
        st, rel = call("GET", "%s/repos/%s/%s/releases/tags/%s" % (API, OWNER, REPO, tag))
    print("release", tag, st, rel.get("html_url"))

    zpath = os.path.join(ROOT, zrel)
    for a in rel.get("assets", []):
        if a["name"] == zname:
            print("  删旧资产", call("DELETE", "%s/repos/%s/%s/releases/assets/%d" % (API, OWNER, REPO, a["id"]))[0])
    up = rel["upload_url"].split("{")[0] + "?name=" + zname
    st2, d = call("POST", up, open(zpath, "rb").read(), "application/octet-stream")
    print("  资产", d.get("name"), d.get("size"), d.get("state"))
    print("  " + d.get("browser_download_url", ""))
