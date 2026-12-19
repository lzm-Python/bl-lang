/* B.L. 词法分析
 * 输入一段源码，输出一串词（token）
 * 汉字按 UTF-8 多字节处理：所有 >= 0x80 的字节都算标识符的一部分
 *
 * 语言 0.2 新增：冒号 :（字典、切片）、点 .（方法调用）、幂 **、
 *               增强赋值 += -= *= /= %=（K_OPASSIGN，op 记着是哪种运算）
 */

#include "bl.h"

/* 关键字表，中英文并列 */
static const struct {
    const char *w;
    KTag k;
    int op;
} KW[] = {
    {"if", K_IF, 0},          {"若", K_IF, 0},          {"如果", K_IF, 0},
    {"else", K_ELSE, 0},      {"否", K_ELSE, 0},        {"否则", K_ELSE, 0},
    {"while", K_WHILE, 0},    {"当", K_WHILE, 0},
    {"for", K_FOR, 0},        {"遍", K_FOR, 0},
    {"in", K_IN, 0},          {"于", K_IN, 0},          {"在", K_IN, 0},
    {"return", K_RETURN, 0},  {"返", K_RETURN, 0},      {"返回", K_RETURN, 0},
    {"break", K_BREAK, 0},    {"断", K_BREAK, 0},       {"中断", K_BREAK, 0},
    {"continue", K_CONTINUE, 0}, {"续", K_CONTINUE, 0}, {"继续", K_CONTINUE, 0},
    {"func", K_FUNC, 0},      {"函", K_FUNC, 0},        {"函数", K_FUNC, 0},
    {"def", K_FUNC, 0},       {"定义", K_FUNC, 0},
    {"let", K_LET, 0},        {"设", K_LET, 0},         {"让", K_LET, 0},
    {"var", K_LET, 0},        {"变量", K_LET, 0},
    {"true", K_TRUE, 0},      {"真", K_TRUE, 0},
    {"false", K_FALSE, 0},    {"假", K_FALSE, 0},
    {"null", K_NULL, 0},      {"空", K_NULL, 0},
    {"None", K_NULL, 0},      {"nil", K_NULL, 0},
    {"and", K_AND, 0},        {"且", K_AND, 0},
    {"or", K_OR, 0},          {"或", K_OR, 0},
    {"not", K_NOT, 0},        {"非", K_NOT, 0},
    {"try", K_TRY, 0},        {"试", K_TRY, 0},        {"尝试", K_TRY, 0},
    {"catch", K_CATCH, 0},    {"捕", K_CATCH, 0},      {"捕获", K_CATCH, 0},
    {"finally", K_FINALLY, 0}, {"终", K_FINALLY, 0},   {"最后", K_FINALLY, 0},
    {NULL, K_EOF, 0}
};

typedef struct {
    Tok *t;
    int n;
    int cap;
    int ln;
} LX;

static void add(LX *x, KTag k, const char *s, double num) {
    Tok *t;
    if (x->n == x->cap) {
        x->cap = x->cap ? x->cap * 2 : 64;
        x->t = xrealloc(x->t, sizeof(Tok) * x->cap);
    }
    t = &x->t[x->n];
    x->n = x->n + 1;
    t->k = k;
    t->op = 0;
    t->s = (char *)s;
    t->num = num;
    t->ln = x->ln;
}

/* 是标识符的一部分吗（包括汉字字节） */
static int idchar(unsigned char c) {
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return 1;
    if (c >= '0' && c <= '9') return 1;
    if (c == '_') return 1;
    if (c >= 0x80) return 1;
    return 0;
}

static int idstart(unsigned char c) {
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return 1;
    if (c == '_') return 1;
    if (c >= 0x80) return 1;
    return 0;
}

/* 查关键字，返回 1 表示命中，结果写进 *k */
static int lookup(const char *p, int n, KTag *k) {
    int i;
    for (i = 0; KW[i].w; i++) {
        if ((int)strlen(KW[i].w) == n && memcmp(KW[i].w, p, n) == 0) {
            *k = KW[i].k;
            return 1;
        }
    }
    return 0;
}

Tok *tokens(const char *src, int *ntok) {
    LX x;
    const unsigned char *s = (const unsigned char *)src;
    int n = (int)strlen(src);
    int i = 0;

    x.t = NULL;
    x.n = 0;
    x.cap = 0;
    x.ln = 1;

    /* 跳过 UTF-8 BOM */
    if (n >= 3 && s[0] == 0xEF && s[1] == 0xBB && s[2] == 0xBF) i = 3;

    while (i < n && !g_err) {
        unsigned char c = s[i];

        if (c == ' ' || c == '\t' || c == '\r') {
            i = i + 1;
            continue;
        }

        if (c == '\n') {
            add(&x, K_NL, "\n", 0);
            x.ln = x.ln + 1;
            i = i + 1;
            continue;
        }

        /* 注释 */
        if (c == '/' && i + 1 < n && s[i + 1] == '/') {
            while (i < n && s[i] != '\n') i = i + 1;
            continue;
        }
        /* # 也当行注释，跟 Python 保持一致 */
        if (c == '#') {
            while (i < n && s[i] != '\n') i = i + 1;
            continue;
        }
        if (c == '/' && i + 1 < n && s[i + 1] == '*') {
            i = i + 2;
            while (i + 1 < n && !(s[i] == '*' && s[i + 1] == '/')) {
                if (s[i] == '\n') x.ln = x.ln + 1;
                i = i + 1;
            }
            if (i + 1 >= n) {
                err_set(x.ln, "块注释没有闭合，缺一个 */");
                break;
            }
            i = i + 2;
            continue;
        }

        /* 数字 */
        if (c >= '0' && c <= '9') {
            int st = i;
            char tmp[64];
            int len;
            while (i < n && s[i] >= '0' && s[i] <= '9') i = i + 1;
            if (i + 1 < n && s[i] == '.' && s[i + 1] >= '0' && s[i + 1] <= '9') {
                i = i + 1;
                while (i < n && s[i] >= '0' && s[i] <= '9') i = i + 1;
            }
            len = i - st;
            if (len > 60) len = 60;
            memcpy(tmp, s + st, len);
            tmp[len] = 0;
            add(&x, K_NUM, NULL, atof(tmp));
            continue;
        }

        /* 字符串 */
        if (c == '"' || c == '\'') {
            unsigned char q = c;
            int st = x.ln;
            int bcap = 32;
            int bn = 0;
            char *b = xmalloc(bcap);
            i = i + 1;
            while (!g_err) {
                unsigned char ch;
                if (i >= n) {
                    err_set(st, "字符串的引号没有闭合");
                    break;
                }
                ch = s[i];
                if (ch == '\\') {
                    unsigned char e;
                    i = i + 1;
                    if (i >= n) {
                        err_set(st, "反斜杠后面没有东西");
                        break;
                    }
                    e = s[i];
                    if (bn + 2 > bcap) { bcap = bcap * 2; b = xrealloc(b, bcap); }
                    if (e == 'n') b[bn++] = '\n';
                    else if (e == 't') b[bn++] = '\t';
                    else if (e == 'r') b[bn++] = '\r';
                    else if (e == '\\') b[bn++] = '\\';
                    else if (e == '"') b[bn++] = '"';
                    else if (e == '\'') b[bn++] = '\'';
                    else if (e == '0') b[bn++] = '\0';
                    else { b[bn++] = '\\'; b[bn++] = (char)e; }
                    i = i + 1;
                    continue;
                }
                if (ch == q) {
                    i = i + 1;
                    break;
                }
                if (bn + 2 > bcap) { bcap = bcap * 2; b = xrealloc(b, bcap); }
                if (ch == '\n') x.ln = x.ln + 1;
                b[bn++] = (char)ch;
                i = i + 1;
            }
            b[bn] = 0;
            if (!g_err) {
                Tok *t;
                add(&x, K_STR, NULL, 0);
                t = &x.t[x.n - 1];
                t->s = b;
                t->ln = st;
            }
            continue;
        }

        /* 标识符或关键字 */
        if (idstart(c)) {
            int st = i;
            KTag k;
            while (i < n && idchar(s[i])) i = i + 1;
            if (lookup((const char *)s + st, i - st, &k)) {
                add(&x, k, NULL, 0);
            } else {
                char *w = xmalloc(i - st + 1);
                memcpy(w, s + st, i - st);
                w[i - st] = 0;
                add(&x, K_NAME, w, 0);
            }
            continue;
        }

        /* 三个字符的符号 **= */
        if (i + 2 < n && s[i] == '*' && s[i + 1] == '*' && s[i + 2] == '=') {
            add(&x, K_OPASSIGN, "**=", 0);
            x.t[x.n - 1].op = OP_POW;
            i += 3;
            continue;
        }

        /* 两个字符的符号 */
        if (i + 1 < n) {
            char a = (char)s[i];
            char b = (char)s[i + 1];
            if (a == '=' && b == '=') { add(&x, K_OP, "==", 0); x.t[x.n - 1].op = OP_EQ; i += 2; continue; }
            if (a == '!' && b == '=') { add(&x, K_OP, "!=", 0); x.t[x.n - 1].op = OP_NE; i += 2; continue; }
            if (a == '<' && b == '=') { add(&x, K_OP, "<=", 0); x.t[x.n - 1].op = OP_LE; i += 2; continue; }
            if (a == '>' && b == '=') { add(&x, K_OP, ">=", 0); x.t[x.n - 1].op = OP_GE; i += 2; continue; }
            if (a == '&' && b == '&') { add(&x, K_AND, "&&", 0); i += 2; continue; }
            if (a == '|' && b == '|') { add(&x, K_OR, "||", 0); i += 2; continue; }
            if (a == '*' && b == '*') { add(&x, K_OP, "**", 0); x.t[x.n - 1].op = OP_POW; i += 2; continue; }
            if (a == '+' && b == '=') { add(&x, K_OPASSIGN, "+=", 0); x.t[x.n - 1].op = OP_ADD; i += 2; continue; }
            if (a == '-' && b == '=') { add(&x, K_OPASSIGN, "-=", 0); x.t[x.n - 1].op = OP_SUB; i += 2; continue; }
            if (a == '*' && b == '=') { add(&x, K_OPASSIGN, "*=", 0); x.t[x.n - 1].op = OP_MUL; i += 2; continue; }
            if (a == '/' && b == '=') { add(&x, K_OPASSIGN, "/=", 0); x.t[x.n - 1].op = OP_DIV; i += 2; continue; }
            if (a == '%' && b == '=') { add(&x, K_OPASSIGN, "%=", 0); x.t[x.n - 1].op = OP_MOD; i += 2; continue; }
            if (a == '-' && b == '>') { add(&x, K_DOT, "->", 0); i += 2; continue; }
        }

        /* 一个字符的符号 */
        switch (c) {
        case '+': add(&x, K_OP, "+", 0); x.t[x.n - 1].op = OP_ADD; i++; break;
        case '-': add(&x, K_OP, "-", 0); x.t[x.n - 1].op = OP_SUB; i++; break;
        case '*': add(&x, K_OP, "*", 0); x.t[x.n - 1].op = OP_MUL; i++; break;
        case '/': add(&x, K_OP, "/", 0); x.t[x.n - 1].op = OP_DIV; i++; break;
        case '%': add(&x, K_OP, "%", 0); x.t[x.n - 1].op = OP_MOD; i++; break;
        case '<': add(&x, K_OP, "<", 0); x.t[x.n - 1].op = OP_LT; i++; break;
        case '>': add(&x, K_OP, ">", 0); x.t[x.n - 1].op = OP_GT; i++; break;
        case '=': add(&x, K_ASSIGN, "=", 0); i++; break;
        case '!': add(&x, K_NOT, "!", 0); i++; break;
        case '(': add(&x, K_LP, "(", 0); i++; break;
        case ')': add(&x, K_RP, ")", 0); i++; break;
        case '[': add(&x, K_LB, "[", 0); i++; break;
        case ']': add(&x, K_RB, "]", 0); i++; break;
        case '{': add(&x, K_LC, "{", 0); i++; break;
        case '}': add(&x, K_RC, "}", 0); i++; break;
        case ',': add(&x, K_COMMA, ",", 0); i++; break;
        case ';': add(&x, K_SEMI, ";", 0); i++; break;
        case ':': add(&x, K_COLON, ":", 0); i++; break;
        case '.': add(&x, K_DOT, ".", 0); i++; break;
        default:
            err_set(x.ln, "看不懂的字符 %c", c);
            break;
        }
    }

    add(&x, K_EOF, "<文件结束>", 0);
    *ntok = x.n;
    return x.t;
}
