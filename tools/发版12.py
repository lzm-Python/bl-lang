# -*- coding: utf-8 -*-
"""建 v1.2.0 Release 并上传 BL-1.2.0-win64.zip"""
import json, os, urllib.request

OWNER, REPO = "lzm-Python", "quiddre-blc"
TOKEN = os.environ["BL_GH_TOKEN"]
ZIP = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2\BL-1.2.0-win64.zip"
API = "https://api.github.com"
TAG = "v1.2.0"


def req(method, url, data=None, raw=None, ctype="application/json"):
    body = raw if raw is not None else (json.dumps(data).encode() if data is not None else None)
    r = urllib.request.Request(url, data=body, method=method, headers={
        "Authorization": "Bearer " + TOKEN,
        "Accept": "application/vnd.github+json",
        "User-Agent": "bl-release",
        "Content-Type": ctype,
    })
    with urllib.request.urlopen(r, timeout=300) as f:
        txt = f.read().decode()
    return json.loads(txt) if txt.strip() else {}


def main():
    body = """B.L. 1.2.0：语言升到 0.3，能读文件、能写文件、能接住错误。

文件读写（12 个内置函数）
- 读文件 / 写文件 / 追加文件 / 读行 / 写行
- 存在 / 删除文件 / 大小 / 目录 / 建目录 / 当前目录
- 路径按 UTF-8，中文文件名、中文目录名直接能用（Windows 内部转宽字符）
- CRLF 自动压成 LF；打不开、写不进一律抛异常，不静默返回空值

异常处理 试 / 捕 / 终（try / catch / finally）
- 试 块里所有运行时错误都能接：文件错、越界、除零、类型错、变量没定义、抛() 主动扔的
- 捕获变量是字符串，行号前缀去掉
- 终 一定执行，包括 试 里 return 之前
- 只有 终 没有 捕：跑完 终 继续往外抛，外层还能接
- 没接住：打印 错误：第 N 行：...，退出码 1

顺手补齐的中文关键字
- 让 / 如果 / 否则 / 函数 / 返回 / 在 / 中断 / 继续

自测
- examples\\test03.bl 全特性（文件、越界、函数内抛、无错不进捕获、只有 finally、return 先跑 finally、目录）
- examples\\demo03.bl 日志统计小工具：读日志、按级别计数、写报告、兜底
- 两个样例 + 0.2 的 test02/demo02 在 bl 与 blc 编出的 exe 上输出逐行相同

一个取舍
- blc 编译 .bl 改用 -O0：试 块用 setjmp/longjmp 实现，-O1/-O2 下局部变量跨 setjmp 可能被寄存器化，实测跳转后会崩。降 -O0 换稳定。

还没做
- 类与对象 class（0.4）
- 生成器、模块 import、推导式、lambda、元组/集合（0.5）
- 文件对象式读写（当前是路径式一次性读写）

详细见 发布说明-语言0.3.md 与 B.L.语法草案.md。"""
    try:
        rel = req("POST", "%s/repos/%s/%s/releases" % (API, OWNER, REPO), {
            "tag_name": TAG, "target_commitish": "main",
            "name": "B.L. 1.2.0（语言 0.3：文件 + 异常）", "body": body,
            "draft": False, "prerelease": False,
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
