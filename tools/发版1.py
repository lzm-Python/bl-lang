# -*- coding: utf-8 -*-
"""建 v1.0.0 Release 并上传 BL-1.0.0-win64.zip"""
import json, os, urllib.request

OWNER, REPO = "lzm-Python", "bl-lang"
TOKEN = os.environ["BL_GH_TOKEN"]
ZIP = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2\BL-1.0.0-win64.zip"
API = "https://api.github.com"


def req(method, url, data=None, raw=None, ctype="application/json"):
    body = raw if raw is not None else (json.dumps(data).encode() if data is not None else None)
    r = urllib.request.Request(url, data=body, method=method, headers={
        "Authorization": "Bearer " + TOKEN,
        "Accept": "application/vnd.github+json",
        "User-Agent": "bl-release",
        "Content-Type": ctype,
    })
    with urllib.request.urlopen(r, timeout=180) as f:
        txt = f.read().decode()
    return json.loads(txt) if txt.strip() else {}


def main():
    body = """B.L. 1.0.0：给 0.10.0 收口，14 种语言固定下来。

- 版本号 bl / blc / BLC Studio 统一 1.0.0
- 支持 .bl .c .cpp/.cc/.cxx .rs .f90 家族 .asm .cs .vb .fs .go .py .js .java .html/.htm
- 安装目录固定 C:\\Users\\Administrator\\B.L\\1.0.0，PATH 只指这一个目录
- BLC Studio 源码编辑器：14 种语言着色、树过滤、右键编译、输出面板、无黑框
- 扩展名默认打开方式归 BLC Studio
- examples 全量 27 个样例

详细见 发布说明-1.0.0.md。"""
    try:
        rel = req("POST", "%s/repos/%s/%s/releases" % (API, OWNER, REPO), {
            "tag_name": "v1.0.0", "target_commitish": "main",
            "name": "B.L. 1.0.0", "body": body, "draft": False, "prerelease": False,
        })
    except urllib.error.HTTPError as e:
        print("建 Release 出错", e.code, e.read().decode()[:300])
        rel = req("GET", "%s/repos/%s/%s/releases/tags/v1.0.0" % (API, OWNER, REPO))
    print("Release id", rel["id"], rel["html_url"])

    asset_name = os.path.basename(ZIP)
    up = "https://uploads.github.com/repos/%s/%s/releases/%d/assets?name=%s" % (
        OWNER, REPO, rel["id"], asset_name)
    data = open(ZIP, "rb").read()
    a = req("POST", up, raw=data, ctype="application/zip")
    print("资产:", a.get("name"), a.get("size"), a.get("browser_download_url"))


if __name__ == "__main__":
    main()
