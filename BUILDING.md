# B.L. 源码仓库

B.L. 是一门用 C99 手搓的小语言，带解释器 `bl` 和编译器 `blc`。`blc` 同时是多语言入口，吃 `.bl` `.c` `.py` `.js` `.java` 五种源文件。

## 版本三档

同一份源码，用 `-DBL_STAGE=1/2/3` 编出三档：

- 1 → 0.6.0：.bl / .c / .py
- 2 → 0.7.0：加 .js
- 3 → 0.8.0：加 .java

`tools\构建三档.bat` 一条命令全出。

## 目录

```
bl-src\      解释器源码：lexer.c parser.c interp.c value.c main.c bl.h
blc-src\     编译器源码：codegen.c lang.c pack.c js.c blrt.c main.c
blc-src\third_party\quickjs\   QuickJS 2025-09-13 头文件 + 静态库 + MIT LICENSE
examples\    示例：B.L. 程序、对照用的 .c / .py / .js / .java
tools\       图标脚本、三档构建脚本、打包脚本、发版脚本
runtime\     第三方运行时（不进 git，见 runtime\README.md 自己造）
dist\        打好的发行包（不进 git）
```

## 自己编

需要 MinGW-w64（gcc 16.x 可用）和 `windres`。图标资源先编一次：

```
windres bl.rc -o bl-res.o
windres blc.rc -o blc-res.o
```

然后 `tools\构建三档.bat`。产物在 `out\v060`、`out\v070`、`out\v080`。

打 `.py` 还需要 `runtime\py3139`，打 `.java -b` 还需要 `runtime\jre21`，造法见 `runtime\README.md`。

## 许可

B.L. 本体 MIT，见 LICENSE。QuickJS 是 Fabrice Bellard 的 MIT 项目，许可证在 `blc-src\third_party\quickjs\LICENSE`。CPython 是 PSF 许可，OpenJDK 是 GPLv2+CE。
