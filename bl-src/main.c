/* B.L. 命令行入口
 * bl 程序.bl     跑文件
 * bl             交互模式
 * bl -e "代码"   跑一段
 * bl -v          版本
 */

#include "bl.h"

#ifdef _WIN32
#include <windows.h>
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
    printf("  bl -v              看版本\n");
}

/* ---------------- 交互模式 ---------------- */

static int repl(void) {
    char line[4096];
    char *buf = NULL;
    int bn = 0;
    Env *e = bl_global();

    printf("B.L. %s（语言 %s）  交互模式，输入 退出 结束\n", BL_VERSION, BL_LANG_VERSION);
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
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    if (argc < 2) return repl();

    if (strcmp(argv[1], "-v") == 0 || strcmp(argv[1], "--version") == 0) {
        printf("B.L. %s（语言 %s）\n", BL_VERSION, BL_LANG_VERSION);
        return 0;
    }

    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
        usage();
        return 0;
    }

    if (strcmp(argv[1], "-e") == 0) {
        Env *e;
        if (argc < 3) {
            usage();
            return 1;
        }
        e = bl_global();
        if (bl_run(argv[2], e, 0)) {
            fprintf(stderr, "错误：%s\n", g_msg);
            return 1;
        }
        return 0;
    }

    {
        char *src = read_file(argv[1]);
        Env *e;
        if (!src) {
            fprintf(stderr, "打不开文件：%s\n", argv[1]);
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
