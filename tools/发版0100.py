import json, os, sys, urllib.request

TOKEN = sys.argv[1]
API = "https://api.github.com/repos/lzm-Python/bl-lang"
H = {"Authorization": "token " + TOKEN, "Accept": "application/vnd.github+json",
     "User-Agent": "bl-rel"}

body = """B.L. 0.10.0

blc 从 6 种语言扩到 14 种，全部实测通过。

新加八种：
- Rust .rs，rustc -O --edition 2021，约 130 KB，静态
- Fortran .f90/.f95/.f03/.f08/.f/.for/.ftn，gfortran -O2 -static
- 汇编 .asm，nasm -f win64 + gcc 链接
- C# .cs / VB.NET .vb / F# .fs，dotnet publish 单文件（目标机要 .NET 8 运行时）
- Go .go，go build -ldflags "-s -w"，约 1.6 MB
- HTML .html/.htm，新的 blhtml.exe 外壳，双击是 Edge 应用模式窗口，无地址栏、无黑框

BLC Studio 同步：
- 资源管理器列出新扩展名，新增八套关键字着色
- 注释规则按语言走（VB 用 '，Fortran 用 !，汇编用 ;，HTML 标签整段上色）
- 修好存盘两个坑：CR-only 换行（Go 直接拒绝）和 CRLF 缓冲区截断

包内已带 CPython 3.13 与 JRE 21 运行时，解压后把目录加进 PATH 即可用 bl / blc。
"""

req = urllib.request.Request(API + "/releases",
    data=json.dumps({"tag_name": "v0.10.0", "target_commitish": "main",
                     "name": "B.L. 0.10.0", "body": body}).encode(),
    headers=H, method="POST")
try:
    rel = json.loads(urllib.request.urlopen(req, timeout=60).read().decode())
except urllib.error.HTTPError as e:
    print("创建 Release 失败:", e.code, e.read().decode()[:300])
    if e.code == 422:
        r2 = urllib.request.Request(API + "/releases/tags/v0.10.0", headers=H)
        rel = json.loads(urllib.request.urlopen(r2, timeout=60).read().decode())
        print("已存在的 Release，直接传资产")
    else:
        raise
print("release id", rel["id"], rel["html_url"])

path = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2\BL-0.10.0-win64.zip"
data = open(path, "rb").read()
up = "https://uploads.github.com/repos/lzm-Python/bl-lang/releases/%d/assets?name=%s" % (rel["id"], "BL-0.10.0-win64.zip")
H2 = dict(H)
H2["Content-Type"] = "application/zip"
r = urllib.request.Request(up, data=data, headers=H2, method="POST")
try:
    a = json.loads(urllib.request.urlopen(r, timeout=600).read().decode())
    print("上传完成", a["name"], a["size"], a["browser_download_url"])
except urllib.error.HTTPError as e:
    print("上传失败:", e.code, e.read().decode()[:300])
