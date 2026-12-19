/* 多语言入口（0.6.0 起）
 * .c            直接交给 gcc，真编译
 * .py           把 CPython 整套运行时打进 exe（0.6.0）
 * .js           把 QuickJS 链进 exe 本体，源码追加在尾部（0.7.0）
 * .java         javac 编 class，再打成 exe（0.8.0）
 */

#include "bl.h"
#include "pack.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ITEM 4096

static char *read_all(const char *path) {
    FILE *f = fopen(path, "rb");
    long n;
    char *p;
    size_t got;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    p = xmalloc((size_t)n + 1);
    got = fread(p, 1, (size_t)n, f);
    p[got] = 0;
    fclose(f);
    return p;
}

static int has_file(const char *p) {
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

static void write_tmp(const char *path, const char *data, long n) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fwrite(data, 1, (size_t)n, f);
    fclose(f);
}

static void join(char *out, size_t cap, const char *a, const char *b) {
    if (b && b[0]) snprintf(out, cap, "%s\\%s", a, b);
    else snprintf(out, cap, "%s", a);
}

static void mkdir1(const char *p) {
#ifdef _WIN32
    CreateDirectoryA(p, NULL);
#else
    (void)p;
#endif
}

static int copy_tree_collect(const char *dir, const char *prefix,
                             char **names, char **paths, int *n, int max) {
#ifdef _WIN32
    WIN32_FIND_DATAA fd;
    HANDLE h;
    char pat[1200];
    snprintf(pat, sizeof(pat), "%s\\*", dir);
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        char full[1200], nm[400];
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (fd.cFileName[0] == '.') continue;
            snprintf(full, sizeof(full), "%s\\%s", dir, fd.cFileName);
            snprintf(nm, sizeof(nm), "%s%s/", prefix, fd.cFileName);
            copy_tree_collect(full, nm, names, paths, n, max);
        } else {
            snprintf(full, sizeof(full), "%s\\%s", dir, fd.cFileName);
            snprintf(nm, sizeof(nm), "%s%s", prefix, fd.cFileName);
            if (*n < max) {
                names[*n] = xstrdup2(nm);
                paths[*n] = xstrdup2(full);
                (*n)++;
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return 1;
#else
    (void)dir; (void)prefix; (void)names; (void)paths; (void)n; (void)max;
    return 0;
#endif
}

static void list_free(char **a, int n) {
    int i;
    for (i = 0; i < n; i++) free(a[i]);
}

static void quote_cc(const char *cc, char *out, int cap) {
    if (strchr(cc, ' ') || strchr(cc, '\t')) snprintf(out, (size_t)cap, "\"%s\"", cc);
    else snprintf(out, (size_t)cap, "%s", cc);
}

/* ---------------- .c ---------------- */

static int lang_c(const char *cc, const char *src, const char *exe) {
    char cmd[3000], ccq[600];
    quote_cc(cc, ccq, sizeof(ccq));
    snprintf(cmd, sizeof(cmd), "%s -std=c99 -O2 -static \"%s\" -o \"%s\"", ccq, src, exe);
    if (system(cmd) != 0) {
        fprintf(stderr, "gcc 编译失败了，上面是它的报错\n");
        return 1;
    }
    printf("编好了：%s\n", exe);
    return 0;
}

/* ---------------- .cpp / .cc / .cxx：交给 g++ ---------------- */

/* 从 gcc 的路径推出 g++，推不出来就让系统 PATH 找 */
static void cxx_from_cc(const char *cc, char *out, int cap) {
    const char *p;
    char tail[600];
    if (!cc || !cc[0]) {
        snprintf(out, (size_t)cap, "%s", "g++");
        return;
    }
    snprintf(out, (size_t)cap, "%s", cc);
    p = strstr(out, "gcc");
    if (!p) {
        snprintf(out, (size_t)cap, "%s", "g++");
        return;
    }
    snprintf(tail, sizeof(tail), "%s", p + 3);
    out[p - out] = 0;
    snprintf(out + strlen(out), (size_t)cap - strlen(out), "g++%s", tail);
    if (!has_file(out)) snprintf(out, (size_t)cap, "%s", "g++");
}

static int lang_cpp(const char *cc, const char *src, const char *exe, const char *std_) {
    char cmd[3000], cq[700];
    char outq[700];
    cxx_from_cc(cc, cq, sizeof(cq));
    {
        char quoted[700];
        quote_cc(cq, quoted, sizeof(quoted));
        snprintf(cq, sizeof(cq), "%s", quoted);
    }
    quote_cc(exe, outq, sizeof(outq));
    snprintf(cmd, sizeof(cmd), "%s -std=%s -O2 -static \"%s\" -o %s", cq, std_, src, outq);
    if (system(cmd) != 0) {
        fprintf(stderr, "g++ 编译失败了，上面是它的报错（要么代码有错，要么本机没装 g++）\n");
        return 1;
    }
    printf("编好了：%s\n", exe);
    printf("  → C++ 走 g++ 静态链接，libstdc++ 全塞进 exe，别人机器不装 MinGW 也能跑\n");
    return 0;
}

/* ---------------- .py：CPython 打进去 ---------------- */

static int lang_py(const char *self, const char *src, const char *exe, const char *rtroot) {
    char pyexe[1200], pyapp[1200], mainpy[1200];
    char *names[MAX_ITEM], *paths[MAX_ITEM];
    int n = 0, rc, i;
    char *code;
    static const char *need[] = {
        "python.exe", "python.exe",
        "python313.dll", "python313.dll",
        "python313.zip", "python313.zip",
        "vcruntime140.dll", "vcruntime140.dll",
        "vcruntime140_1.dll", "vcruntime140_1.dll",
        "python313._pth", "python313._pth"
    };

    join(pyapp, sizeof(pyapp), rtroot, "runtime\\py3139");
    join(pyexe, sizeof(pyexe), pyapp, "python.exe");
    if (!has_file(pyexe)) {
        fprintf(stderr, "缺 CPython 运行时：%s\n", pyapp);
        fprintf(stderr, "发行包里应该有 runtime\\py3139 这个目录，少了就重下一份\n");
        return 1;
    }

    for (i = 0; i < 6; i++) {
        char full[1200];
        join(full, sizeof(full), pyapp, need[i * 2]);
        if (!has_file(full)) {
            fprintf(stderr, "运行时缺文件：%s\n", full);
            return 1;
        }
        names[n] = xstrdup2(need[i * 2]);
        paths[n] = xstrdup2(full);
        n++;
    }

    code = read_all(src);
    if (!code) {
        fprintf(stderr, "打不开：%s\n", src);
        return 1;
    }
    snprintf(mainpy, sizeof(mainpy), "%s.main.py", exe);
    write_tmp(mainpy, code, (long)strlen(code));
    names[n] = xstrdup2("main.py");
    paths[n] = xstrdup2(mainpy);
    n++;

    rc = pack_build(self, exe, PK_PY, (const char **)names, (const char **)paths, n);

    list_free(names, n);
    list_free(paths, n);
    free(code);
    remove(mainpy);
    if (rc == 0) printf("  → 这个 exe 里带着 CPython 3.13，别人机器上不装 Python 也能跑\n");
    return rc;
}

/* ---------------- .js：QuickJS 就在 exe 里 ---------------- */

static int lang_js(const char *self, const char *src, const char *exe) {
    char mainjs[1200];
    char *names[2], *paths[2];
    char *code;
    int rc;

    code = read_all(src);
    if (!code) {
        fprintf(stderr, "打不开：%s\n", src);
        return 1;
    }
    snprintf(mainjs, sizeof(mainjs), "%s.main.js", exe);
    write_tmp(mainjs, code, (long)strlen(code));

    names[0] = xstrdup2("main.js");
    paths[0] = xstrdup2(mainjs);
    rc = pack_build(self, exe, PK_JS, (const char **)names, (const char **)paths, 1);

    list_free(names, 1);
    list_free(paths, 1);
    free(code);
    remove(mainjs);
    if (rc == 0) printf("  → QuickJS 引擎链在 exe 里，不装 Node.js 也能跑\n");
    return rc;
}

/* ---------------- .java ---------------- */

static void base_of(const char *path, char *out, int cap) {
    const char *dot = strrchr(path, '.');
    const char *s1 = strrchr(path, '/');
    const char *s2 = strrchr(path, '\\');
    const char *s = s1 > s2 ? s1 : s2;
    int n;
    if (!dot || (s && dot < s)) {
        snprintf(out, (size_t)cap, "%s", s ? s + 1 : path);
        return;
    }
    n = (int)(dot - (s ? s + 1 : path));
    if (n >= cap) n = cap - 1;
    memcpy(out, s ? s + 1 : path, (size_t)n);
    out[n] = 0;
}

static int lang_java(const char *self, const char *src, const char *exe,
                     const char *rtroot, int bundle, const char *javac) {
    char tmp[1200], classes[1300], cmd[3000];
    char cls[400];
    char *names[MAX_ITEM], *paths[MAX_ITEM];
    int n = 0, rc, i;

    base_of(src, cls, sizeof(cls));

    snprintf(tmp, sizeof(tmp), "%s\\bl_java_%lu", getenv("TEMP") ? getenv("TEMP") : ".", (unsigned long)GetCurrentProcessId());
    mkdir1(tmp);
    join(classes, sizeof(classes), tmp, "classes");
    mkdir1(classes);

    {
        char jq[600];
        quote_cc(javac, jq, sizeof(jq));
        snprintf(cmd, sizeof(cmd), "%s -encoding UTF-8 -d \"%s\" \"%s\"", jq, classes, src);
        if (system(cmd) != 0) {
            fprintf(stderr, "javac 编译失败了，上面是它的报错（要么代码有错，要么本机没装 JDK）\n");
            return 1;
        }
    }

    copy_tree_collect(classes, "classes/", names, paths, &n, MAX_ITEM);

    if (bundle) {
        char jre[1200], javaexe[1300];
        join(jre, sizeof(jre), rtroot, "runtime\\jre21");
        join(javaexe, sizeof(javaexe), jre, "bin\\java.exe");
        if (!has_file(javaexe)) {
            fprintf(stderr, "缺 JRE 运行时：%s\n", jre);
            fprintf(stderr, "打 -b 需要在发行包的 runtime\\jre21 目录，缺了就去下完整版\n");
            return 1;
        }
        copy_tree_collect(jre, "", names, paths, &n, MAX_ITEM);
    }

    /* 主类名塞成一项，跑的时候按它启动 */
    {
        char mainf[1200];
        snprintf(mainf, sizeof(mainf), "%s\\_mainclass.txt", tmp);
        write_tmp(mainf, cls, (long)strlen(cls));
        names[n] = xstrdup2("_mainclass");
        paths[n] = xstrdup2(mainf);
        n++;
    }

    rc = pack_build(self, exe, bundle ? PK_JAVA_BUNDLE : PK_JAVA_SYS,
                    (const char **)names, (const char **)paths, n);

    for (i = 0; i < n; i++) {
        free(names[i]);
        free(paths[i]);
    }
    /* 清掉临时目录 */
    {
        char c[1400];
        snprintf(c, sizeof(c), "cmd /c rmdir /s /q \"%s\" >nul 2>nul", tmp);
        system(c);
    }
    if (rc == 0) {
        if (bundle) printf("  → JRE 也打进 exe 了，别人机器上不装 JDK 也能跑（第一次启动要解包，慢几秒）\n");
        else printf("  → 打出来的 exe 跑的时候要本机有 JDK 11+；想连 JRE 一起打，加 -b\n");
    }
    return rc;
}

/* ---------------- 入口 ---------------- */

int lang_build(const char *cc, const char *src, const char *exe, const char *ext,
               const char *self, const char *rtroot, int bundle, const char *javac) {
    if (strcmp(ext, "c") == 0) return lang_c(cc, src, exe);
    if (strcmp(ext, "py") == 0) return lang_py(self, src, exe, rtroot);
#if BL_STAGE >= 2
    if (strcmp(ext, "js") == 0) return lang_js(self, src, exe);
#endif
#if BL_STAGE >= 3
    if (strcmp(ext, "java") == 0) return lang_java(self, src, exe, rtroot, bundle, javac);
#endif
#if BL_STAGE >= 4
    if (strcmp(ext, "cpp") == 0 || strcmp(ext, "cc") == 0 ||
        strcmp(ext, "cxx") == 0 || strcmp(ext, "c++") == 0)
        return lang_cpp(cc, src, exe, "c++17");
    if (strcmp(ext, "h") == 0 || strcmp(ext, "hpp") == 0 || strcmp(ext, "hxx") == 0) {
        fprintf(stderr, ".%s 是头文件，单独编不出 exe。\n", ext);
        fprintf(stderr, "把它的实现写在 .c / .cpp 里一起编，比如 blc 主程序.cpp\n");
        return 1;
    }
#endif
    if (strcmp(ext, "js") == 0) {
        fprintf(stderr, "这个 blc 是 0.6.0 的，.js 要到 0.7.0 才支持\n");
        return 1;
    }
    if (strcmp(ext, "java") == 0) {
        fprintf(stderr, "这个 blc 还没到 0.8.0，.java 要到 0.8.0 才支持\n");
        return 1;
    }
    if (strcmp(ext, "cpp") == 0 || strcmp(ext, "cc") == 0 ||
        strcmp(ext, "cxx") == 0 || strcmp(ext, "c++") == 0) {
        fprintf(stderr, "这个 blc 还没到 0.9.0，C++ 要到 0.9.0 才支持\n");
        return 1;
    }
    fprintf(stderr, "不认识的语言：.%s\n", ext);
    fprintf(stderr, "B.L. 编译器吃这些：.bl  .c  .cpp  .py  .js  .java\n");
    return 1;
}

int lang_ext(const char *src, char *out, int cap) {
    const char *dot = strrchr(src, '.');
    int i = 0;
    out[0] = 0;
    if (!dot) return 0;
    dot++;
    while (*dot && i < cap - 1) {
        char c = *dot++;
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        out[i++] = c;
    }
    out[i] = 0;
    return out[0] != 0;
}

