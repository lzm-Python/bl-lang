import json, os, sys, urllib.request

TOKEN = sys.argv[1]
OWNER, REPO = "lzm-Python", "bl-lang"
ROOT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
API = "https://api.github.com"
UP = "https://uploads.github.com"

def req(method, url, data=None, ctype="application/json"):
    r = urllib.request.Request(url, data=data, method=method)
    r.add_header("Authorization", "Bearer " + TOKEN)
    r.add_header("Accept", "application/vnd.github+json")
    r.add_header("User-Agent", "bl-build")
    if data is not None:
        r.add_header("Content-Type", ctype)
    with urllib.request.urlopen(r, timeout=300) as resp:
        return resp.status, json.loads(resp.read().decode("utf-8"))

def make_release(tag, title, body_path):
    body = open(body_path, encoding="utf-8").read()
    payload = json.dumps({"tag_name": tag, "name": title, "body": body,
                          "draft": False, "prerelease": False,
                          "target_commitish": "main"}).encode("utf-8")
    try:
        st, d = req("POST", "%s/repos/%s/%s/releases" % (API, OWNER, REPO), payload)
    except urllib.error.HTTPError as e:
        d = json.loads(e.read().decode("utf-8"))
        if "already_exists" in json.dumps(d):
            st, d = req("GET", "%s/repos/%s/%s/releases/tags/%s" % (API, OWNER, REPO, tag))
        else:
            raise
    print("release %s -> %s %s" % (tag, st, d.get("html_url")))
    return d

def upload(rel, path, name):
    url = rel["upload_url"].split("{")[0] + "?name=" + name
    data = open(path, "rb").read()
    st, d = req("POST", url, data, "application/octet-stream")
    print("  资产 %s %d 字节 state=%s" % (d.get("name"), d.get("size"), d.get("state")))
    print("  " + d.get("browser_download_url", ""))
    return d

jobs = [
    ("v0.1.0", "B.L. 0.1.0", os.path.join(ROOT, "发布说明-0.1.0.md"),
     os.path.join(ROOT, "dist", "B.L. 0.1.0 win64.zip"), "BL-0.1.0-win64.zip"),
    ("v0.5.0", "B.L. 0.5.0", os.path.join(ROOT, "发布说明-0.5.0.md"),
     os.path.join(ROOT, "dist", "B.L. 0.5.0 win64.zip"), "BL-0.5.0-win64.zip"),
]
for tag, title, body, zpath, zname in jobs:
    rel = make_release(tag, title, body)
    upload(rel, zpath, zname)
