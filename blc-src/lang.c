/* 多语言入口（0.5.0 起）：B.L. 以外的 .c / .py / .js / .java
 * .c      直接交给 gcc，编成独立 exe（真编译，不依赖运行时）
 * .py/.js/.java  打包成启动器 exe，源码嵌在 exe 里，运行时调本机解释器
 */

#include "bl.h"
#include <stdarg.h>

/* 一个小字符串缓冲，codegen.c 里的那两个是 static 的，这里自己带一份 */
typedef struct {
    char *p;
    int n;
    int cap;
} Buf;

static void bgrow(Buf *b, int add) {
    if (b->n + add + 1 > b->cap) {
        int nc = b->cap ? b->cap * 2 : 4096;
        while (nc < b->n + add + 1) nc *= 2;
        b->p = xrealloc(b->p, (size_t)nc);
        b->cap = nc;
    }
}

static void bs(Buf *b, const char *s) {
    int n = (int)strlen(s);
    bgrow(b, n);
    memcpy(b->p + b->n, s, (size_t)n);
    b->n += n;
    b->p[b->n] = 0;
}

static void bf(Buf *b, const char *fmt, ...) {
    char tmp[2048];
    int n;
    va_list ap;
    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n >= (int)sizeof(tmp)) n = (int)sizeof(tmp) - 1;
    bgrow(b, n);
    memcpy(b->p + b->n, tmp, (size_t)n);
    b->n += n;
    b->p[b->n] = 0;
}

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

static void ext_of(const char *path, char *out, int cap) {
    const char *dot = strrchr(path, '.');
    int i = 0;
    out[0] = 0;
    if (!dot) return;
    dot++;
    while (*dot && i < cap - 1) {
        char c = *dot++;
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        out[i++] = c;
    }
    out[i] = 0;
}

static void quote_cc(const char *cc, char *out, int cap) {
    if (strchr(cc, ' ') || strchr(cc, '\t')) snprintf(out, (size_t)cap, "\"%s\"", cc);
    else snprintf(out, (size_t)cap, "%s", cc);
}

/* .c：直接调 gcc */
static int lang_c(const char *cc, const char *src, const char *exe) {
    char cmd[3000], ccq[600];
    quote_cc(cc, ccq, sizeof(ccq));
    snprintf(cmd, sizeof(cmd), "%s -std=c99 -O2 \"%s\" -o \"%s\"", ccq, src, exe);
    if (system(cmd) != 0) {
        fprintf(stderr, "gcc 编译失败了，上面是它的报错\n");
        return 1;
    }
    printf("编好了：%s\n", exe);
    return 0;
}

/* 运行时那几行，按语言分开写 */
static void emit_runner(Buf *b, const char *ext) {
    if (strcmp(ext, "py") == 0) {
        bs(b, "    if (system(\"python --version >nul 2>nul\") == 0)\n");
        bs(b, "        snprintf(cmd, sizeof(cmd), \"python -X utf8 \\\"%s\\\"\", path);\n");
        bs(b, "    else if (system(\"py -3 --version >nul 2>nul\") == 0)\n");
        bs(b, "        snprintf(cmd, sizeof(cmd), \"py -3 \\\"%s\\\"\", path);\n");
        bs(b, "    else {\n");
        bs(b, "        printf(\"本机没装 Python，跑不起来。装一个：winget install Python.Python.3.13\\n\");\n");
        bs(b, "        remove(path);\n        return 1;\n    }\n");
    } else if (strcmp(ext, "js") == 0) {
        bs(b, "    if (system(\"node --version >nul 2>nul\") == 0)\n");
        bs(b, "        snprintf(cmd, sizeof(cmd), \"node \\\"%s\\\"\", path);\n");
        bs(b, "    else {\n");
        bs(b, "        printf(\"本机没装 Node.js，跑不起来。装一个：winget install OpenJS.NodeJS\\n\");\n");
        bs(b, "        remove(path);\n        return 1;\n    }\n");
    } else {
        bs(b, "    if (system(\"java -version >nul 2>nul\") == 0)\n");
        bs(b, "        snprintf(cmd, sizeof(cmd), \"java -Dstdout.encoding=GBK -Dfile.encoding=GBK \\\"%s\\\"\", path);\n");
        bs(b, "    else {\n");
        bs(b, "        printf(\"本机没装 JDK，跑不起来（要 JDK 11 以上）。装一个：winget install Microsoft.OpenJDK.21\\n\");\n");
        bs(b, "        remove(path);\n        return 1;\n    }\n");
    }
}

/* .py / .js / .java：生成启动器 exe */
static int lang_wrap(const char *cc, const char *src, const char *exe, const char *ext) {
    char *code = read_all(src);
    char cmd[3000], ccq[600];
    char outc[700];
    Buf b;
    FILE *f;
    long n, i;
    int rc;

    if (!code) {
        fprintf(stderr, "打不开文件：%s\n", src);
        return 1;
    }
    n = (long)strlen(code);

    memset(&b, 0, sizeof(b));
    bs(&b, "/* B.L. 打包出来的启动器，别手改 */\n");
    bs(&b, "#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <time.h>\n\n");
    bs(&b, "static const unsigned char SRC[] = {");
    for (i = 0; i < n; i++) {
        bf(&b, "%s%s%d", (i == 0) ? "" : ",", (i % 16 == 0) ? "\n    " : " ",
           (int)(unsigned char)code[i]);
    }
    bs(&b, "\n};\n");
    bf(&b, "static const long SRCN = %ld;\n\n", n);

    bs(&b, "int main(int argc, char **argv) {\n");
    bs(&b, "    char path[600], cmd[1200];\n");
    bs(&b, "    const char *tmp = getenv(\"TEMP\");\n");
    bs(&b, "    FILE *f;\n");
    bs(&b, "    int rc;\n");
    bs(&b, "    (void)argc; (void)argv;\n");
    bf(&b, "    const char *ext = \"%s\";\n", ext);
    bs(&b, "    if (!tmp || !tmp[0]) tmp = getenv(\"TMP\");\n");
    bs(&b, "    if (!tmp || !tmp[0]) tmp = \".\";\n");
    bs(&b, "    snprintf(path, sizeof(path), \"%s\\\\blrun_%lu_%lu.%s\", tmp,\n");
    bs(&b, "             (unsigned long)time(NULL), (unsigned long)clock(), ext);\n");
    bs(&b, "    f = fopen(path, \"wb\");\n");
    bs(&b, "    if (!f) { printf(\"临时文件都写不了，没法跑。\\n\"); return 1; }\n");
    bs(&b, "    fwrite(SRC, 1, (size_t)SRCN, f);\n");
    bs(&b, "    fclose(f);\n");
    emit_runner(&b, ext);
    bs(&b, "    rc = system(cmd);\n");
    bs(&b, "    remove(path);\n");
    bs(&b, "    return rc == 0 ? 0 : 1;\n}\n");

    snprintf(outc, sizeof(outc), "%s.launch.c", exe);
    f = fopen(outc, "wb");
    if (!f) {
        fprintf(stderr, "写不了文件：%s\n", outc);
        return 1;
    }
    fwrite(b.p, 1, (size_t)b.n, f);
    fclose(f);

    quote_cc(cc, ccq, sizeof(ccq));
    snprintf(cmd, sizeof(cmd), "%s -std=c99 -O2 \"%s\" -o \"%s\"", ccq, outc, exe);
    rc = system(cmd);
    if (rc != 0) {
        fprintf(stderr, "启动器编译失败了，上面是 gcc 的报错\n");
        return 1;
    }
    remove(outc);
    printf("打包好了：%s（源码在 exe 里，跑的时候用本机的 %s）\n",
           exe, strcmp(ext, "py") == 0 ? "Python" : strcmp(ext, "js") == 0 ? "Node.js" : "JDK");
    return 0;
}

int lang_build(const char *cc, const char *src, const char *exe, const char *ext) {
    if (strcmp(ext, "c") == 0) return lang_c(cc, src, exe);
    if (strcmp(ext, "py") == 0 || strcmp(ext, "js") == 0 || strcmp(ext, "java") == 0)
        return lang_wrap(cc, src, exe, ext);
    fprintf(stderr, "不认识的语言：.%s\n", ext);
    fprintf(stderr, "B.L. 编译器吃这些：.bl  .c  .py  .js  .java\n");
    return 1;
}

int lang_ext(const char *src, char *out, int cap) {
    ext_of(src, out, cap);
    return out[0] != 0;
}
