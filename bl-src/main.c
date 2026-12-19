/* B.L. 命令行入口
 * bl 程序.bl      跑文件
 * bl              交互模式
 * bl -e "代码"    跑一段
 * bl -l ja 文件   用某门语言的关键字跑（也可以写在文件第一行 #!ja）
 * bl -langs       看支持哪些语言
 * bl -kw ja       看日语的关键字表和内置函数表
 * bl -v           版本
 */

#include "bl.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>

/* Windows 的命令行参数默认按系统代码页（简体中文是 936）转成窄字符，
 * 中文参数会变成 GBK 字节，词法分析按 UTF-8 一看就是乱码。
 * 这里绕开 CRT，直接拿 UTF-16 命令行，自己转成 UTF-8。 */
static char **utf8_argv(int *argc) {
    int n = 0;
    LPWSTR *w = CommandLineToArgvW(GetCommandLineW(), &n);
    char **v;
    int i;
    if (!w || n <= 0) return NULL;
    v = (char **)xmalloc(sizeof(char *) * (size_t)(n + 1));
    for (i = 0; i < n; i++) {
        int len = WideCharToMultiByte(CP_UTF8, 0, w[i], -1, NULL, 0, NULL, NULL);
        char *s = xmalloc((size_t)(len > 0 ? len : 1));
        if (len > 0) WideCharToMultiByte(CP_UTF8, 0, w[i], -1, s, len, NULL, NULL);
        else s[0] = 0;
        v[i] = s;
    }
    v[n] = NULL;
    LocalFree(w);
    *argc = n;
    return v;
}
#endif

static char *read_file(const char *path) {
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

/* 括号是否配平，用来判断交互模式里这行写完了没有 */
static int balanced(const char *s) {
    int sp = 0;
    int i = 0;
    char q = 0;
    int n = (int)strlen(s);
    while (i < n) {
        char c = s[i];
        if (q) {
            if (c == '\\') { i += 2; continue; }
            if (c == q) q = 0;
            i++;
            continue;
        }
        if (c == '"' || c == '\'') { q = c; i++; continue; }
        if (c == '(' || c == '[' || c == '{') {
            sp++;
            i++;
            continue;
        }
        if (c == ')' || c == ']' || c == '}') {
            if (sp > 0) sp--;
            i++;
            continue;
        }
        i++;
    }
    return sp == 0 && q == 0;
}

static void usage(void) {
    printf("B.L. %s（语言 %s）  一门比 Python 还简单的小语言\n", BL_VERSION, BL_LANG_VERSION);
    printf("用法：\n");
    printf("  bl 程序.bl         跑一个文件\n");
    printf("  bl                 进交互模式，输入 退出 结束\n");
    printf("  bl -e \"印(1+2)\"    直接跑一段代码\n");
    printf("  bl -l ja 程序.bl   按日语关键字跑（也可在文件第一行写 #!ja）\n");
    printf("  bl -langs          看支持哪些语言\n");
    printf("  bl -kw ja          看日语的关键字表和内置函数表\n");
    printf("  bl -v              看版本\n");
    printf("\n现在默认：%s。中英关键字永远能用，别的语言按需开。\n", bl_lang_default_name());
}

static void print_langs(void) {
    int i;
    printf("B.L. 语言 %s 认这些写法：\n\n", BL_LANG_VERSION);
    printf("  %-4s %-12s %s\n", "代号", "名字", "怎么开");
    for (i = 0; i < bl_lang_count(); i++) {
        printf("  %-4s %-12s %s\n", bl_lang_code(i), bl_lang_name(i),
               i < 2 ? "一直可用"
                     : (i == bl_lang_default() ? "当前默认"
                                               : "文件第一行 #!xx 或 bl -l xx"));
    }
    printf("  %-4s %-12s %s\n", "all", "全部", "所有语言的关键字一起认，容易撞名，只建议试");
    printf("\n也可以设环境变量 BL_LANG=ja。\n");
}

/* ---------------- 交互模式 ---------------- */

static int repl(void) {
    char line[4096];
    char *buf = NULL;
    int bn = 0;
    Env *e = bl_global();

    printf("B.L. %s（语言 %s）  交互模式，输入 退出 结束\n", BL_VERSION, BL_LANG_VERSION);
    printf("默认写法：%s。想换：.lang ja，看清单：.langs\n", bl_lang_default_name());
    for (;;) {
        printf("%s", bn > 0 ? "... " : "bl> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            printf("\n");
            break;
        }
        if (bn == 0) {
            char *t = line;
            while (*t == ' ' || *t == '\t') t++;
            if (strncmp(t, "退出", 6) == 0 || strncmp(t, "exit", 4) == 0 || strncmp(t, "quit", 4) == 0)
                break;
            /* .lang ja / .langs：交互模式里换写法 */
            if (strncmp(t, ".lang", 5) == 0) {
                char *a = t + 5;
                int n;
                while (*a == ' ' || *a == '\t') a++;
                n = (int)strcspn(a, " \t\r\n");
                if (n == 0) {
                    printf("现在默认：%s\n", bl_lang_default_name());
                } else if (n < 32) {
                    char code[32];
                    memcpy(code, a, (size_t)n);
                    code[n] = 0;
                    if (bl_lang_set(code) == 0)
                        printf("换成：%s（从下一行起生效）\n", bl_lang_default_name());
                    else
                        printf("没有这门：%s（.langs 看清单）\n", code);
                } else {
                    printf("语言代号太长了\n");
                }
                continue;
            }
            if (strncmp(t, ".langs", 6) == 0) {
                print_langs();
                continue;
            }
        }
        {
            int add = (int)strlen(line);
            buf = xrealloc(buf, bn + add + 1);
            memcpy(buf + bn, line, add);
            bn += add;
            buf[bn] = 0;
        }
        if (!balanced(buf)) continue;
        if (bl_run(buf, e, 1)) {
            printf("错误：%s\n", g_msg);
        }
        bn = 0;
        buf[0] = 0;
    }
    return 0;
}

int main(int argc, char **argv) {
    const char *file = NULL;
    const char *code = NULL;
    const char *kw = NULL;
    int i;

#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    {
        char **wv = utf8_argv(&argc);
        if (wv) argv = wv;
    }
#endif

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "-l") == 0 || strcmp(a, "--lang") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-l 后面要跟语言代号，比如 -l ja\n");
                return 1;
            }
            if (bl_lang_set(argv[++i]) != 0) {
                fprintf(stderr, "不认识的语言：%s（bl -langs 看清单）\n", argv[i]);
                return 1;
            }
        } else if (strcmp(a, "-langs") == 0 || strcmp(a, "--languages") == 0) {
            print_langs();
            return 0;
        } else if (strcmp(a, "-kw") == 0 || strcmp(a, "--keywords") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-kw 后面要跟语言代号，比如 -kw ja，或者 -kw all\n");
                return 1;
            }
            kw = argv[++i];
        } else if (strcmp(a, "-v") == 0 || strcmp(a, "--version") == 0) {
            printf("B.L. %s（语言 %s）\n", BL_VERSION, BL_LANG_VERSION);
            return 0;
        } else if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            usage();
            return 0;
        } else if (strcmp(a, "-e") == 0) {
            if (i + 1 >= argc) {
                usage();
                return 1;
            }
            code = argv[++i];
        } else if (a[0] == '-') {
            fprintf(stderr, "看不懂的选项：%s（bl -h 看用法）\n", a);
            return 1;
        } else {
            file = a;
        }
    }

    if (kw) {
        int k = bl_lang_index(kw);
        if (k == -1) {
            int j;
            for (j = 0; j < bl_lang_count(); j++) bl_lang_report(stdout, j);
        } else if (k >= 0) {
            bl_lang_report(stdout, k);
        } else {
            fprintf(stderr, "不认识的语言：%s（bl -langs 看清单）\n", kw);
            return 1;
        }
        return 0;
    }

    if (!file && !code) return repl();

    if (code) {
        Env *e = bl_global();
        if (bl_run(code, e, 0)) {
            fprintf(stderr, "错误：%s\n", g_msg);
            return 1;
        }
        return 0;
    }

    {
        char *src = read_file(file);
        Env *e;
        if (!src) {
            fprintf(stderr, "打不开文件：%s\n", file);
            return 1;
        }
        e = bl_global();
        if (bl_run(src, e, 0)) {
            fprintf(stderr, "错误：%s\n", g_msg);
            return 1;
        }
    }
    return 0;
}
