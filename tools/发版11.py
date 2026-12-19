# -*- coding: utf-8 -*-
"""建 v1.1.0 Release 并上传 BL-1.1.0-win64.zip"""
import json, os, urllib.request

OWNER, REPO = "lzm-Python", "quiddre-blc"
TOKEN = os.environ["BL_GH_TOKEN"]
ZIP = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2\BL-1.1.0-win64.zip"
API = "https://api.github.com"
TAG = "v1.1.0"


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
    body = """B.L. 1.1.0：语言本体升到 0.2，核心对准 Python（不含库）。

语言 0.2 新增
- 字典：{"a": 1} 字面量、d[k] 读写、键/值/项/取/删/清/复制、in 判键、for k, v 遍历、字典 + 合并
- 切片：a[1:3] / a[:3] / a[7:] / a[-3:]，列表与字符串都支持
- 方法写法：任何内置函数都能 x.f(...) 调用，等价于 f(x, ...)
- 增强赋值 += -= *= /= %= **=
- 幂运算 **，右结合
- 函数默认参数 func f(a, b = 2)
- 双变量遍历：字典给 键/值，列表给 序号/元素，字符串给 序号/字
- 内置函数 10 → 50（数学、字符串、列表、字典、随机、时间、枚举、拉链、格式），中英双名
- # 也当行注释，-> 也当点，新增 \\0 转义

编译器侧
- bl / blc / BLC Studio 版本 1.1.0，语言版本 0.2，bl -v 显示「B.L. 1.1.0（语言 0.2）」
- BLC Studio 的 .bl 关键字表补上 0.2 新关键字
- 安装目录换成 C:\\Users\\Administrator\\B.L\\1.1.0，PATH / 文件关联 / 快捷方式已切过来，旧目录删除

一致性与自测
- examples\\test02.bl、examples\\demo02.bl 在 bl 与 blc 下输出逐行相同
- hello.bl 等 1.0.0 老样例回归正常

还没做
- 类与异常（0.3）
- 生成器、模块 import、推导式、lambda、元组/集合（0.4）
- 切片的步长 a[::2]

详细见 发布说明-语言0.2.md 与 B.L.语法草案.md。"""
    try:
        rel = req("POST", "%s/repos/%s/%s/releases" % (API, OWNER, REPO), {
            "tag_name": TAG, "target_commitish": "main",
            "name": "B.L. 1.1.0（语言 0.2）", "body": body, "draft": False, "prerelease": False,
        })
    except urllib.error.HTTPError as e:
        print("建 Release 出错", e.code, e.read().decode()[:300])
        rel = req("GET", "%s/repos/%s/%s/releases/tags/%s" % (API, OWNER, REPO, TAG))
    print("Release id", rel["id"], rel["html_url"])

    asset_name = os.path.basename(ZIP)
    up = "https://uploads.github.com/repos/%s/%s/releases/%d/assets?name=%s" % (
        OWNER, REPO, rel["id"], asset_name)
    data = open(ZIP, "rb").read()
    a = req("POST", up, raw=data, ctype="application/zip")
    print("资产:", a.get("name"), a.get("size"), a.get("browser_download_url"))


if __name__ == "__main__":
    main()
