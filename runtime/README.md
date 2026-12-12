# runtime 目录怎么自己造

这两个目录里是第三方运行时，体积大，所以不进 git，只在发行包的 zip 里。想从源码自己复现，按下面做。

## runtime\py3139 —— CPython 3.13.9 可嵌入运行时（约 7.7 MB）

从 python.org 下载官方的 embeddable 包：

```
https://www.python.org/ftp/python/3.13.9/python-3.13.9-embed-amd64.zip
```

（国内慢就用镜像 `https://mirrors.huaweicloud.com/python/3.13.9/python-3.13.9-embed-amd64.zip`）

解压后只留这六个文件，放在 `runtime\py3139\`：

```
python.exe
python313.dll
python313.zip
python313._pth
vcruntime140.dll
vcruntime140_1.dll
```

其余 .pyd 是可选扩展（socket、ssl、sqlite 之类），B.L. 打 .py 用不到，留着只会让产物变大。

## runtime\jre21 —— jlink 裁出来的最小 JRE（约 30 MB）

JDK 21 自带 jlink，一条命令：

```
jlink --add-modules java.base ^
      --strip-debug --no-man-pages --no-header-files ^
      --compress=zip-6 --output runtime\jre21
```

只有 `java.base` 一个模块，够跑普通 Java 程序；用到 java.sql、java.desktop 之类要自己加模块。

## 版权

- CPython：PSF License，见 https://docs.python.org/3/license.html
- OpenJDK：GPLv2 + Classpath Exception

这两个目录只是原样分发官方运行库，没有改动。
