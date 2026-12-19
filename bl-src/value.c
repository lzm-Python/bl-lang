/* B.L. 值系统
 * 负责：内存分配、值的构造、打印、相等判断、真假判断、类型名
 * 语言 0.2 加了字典（键只能是数字或字符串），以及全项目共用的 UTF-8 小工具
 */

#include "bl.h"
#include <stdarg.h>

/* 全局错误状态：0 正常，1 有错。第一个错误留下，后面的不覆盖 */
int g_err = 0;
char g_msg[520];

void err_set(int ln, const char *fmt, ...) {
    va_list ap;
    char b[460];
    if (g_err) return;
    va_start(ap, fmt);
    vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    if (ln > 0)
        snprintf(g_msg, sizeof(g_msg), "第 %d 行：%s", ln, b);
    else
        snprintf(g_msg, sizeof(g_msg), "%s", b);
    g_err = 1;
}

/* ---------------- 内存 ---------------- */

void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) {
        fprintf(stderr, "内存不够了\n");
        exit(1);
    }
    return p;
}

void *xrealloc(void *p, size_t n) {
    void *q = realloc(p, n ? n : 1);
    if (!q) {
        fprintf(stderr, "内存不够了\n");
        exit(1);
    }
    return q;
}

char *xstrdup2(const char *p) {
    int n = (int)strlen(p);
    char *q = xmalloc(n + 1);
    memcpy(q, p, n + 1);
    return q;
}

/* ---------------- UTF-8 ---------------- */

int u8len(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

int u8count(const char *p, int n) {
    int i = 0, c = 0;
    while (i < n) {
        i += u8len((unsigned char)p[i]);
        c++;
    }
    return c;
}

int u8off(const char *p, int n, int ci) {
    int i = 0, c = 0;
    while (i < n && c < ci) {
        i += u8len((unsigned char)p[i]);
        c++;
    }
    return i;
}

/* ---------------- 构造 ---------------- */

Str *str_new(const char *p, int n) {
    Str *s = xmalloc(sizeof(Str));
    s->p = xmalloc(n + 1);
    if (n > 0) memcpy(s->p, p, n);
    s->p[n] = 0;
    s->n = n;
    return s;
}

Value mk_null(void) {
    Value v;
    v.t = T_NULL;
    v.u.n = 0;
    return v;
}

Value mk_num(double d) {
    Value v;
    v.t = T_NUM;
    v.u.n = d;
    return v;
}

Value mk_str(const char *p, int n) {
    Value v;
    v.t = T_STR;
    v.u.s = str_new(p, n);
    return v;
}

Value mk_cstr(const char *p) {
    return mk_str(p, (int)strlen(p));
}

List *list_new(void) {
    List *l = xmalloc(sizeof(List));
    l->n = 0;
    l->cap = 4;
    l->it = xmalloc(sizeof(Value) * l->cap);
    return l;
}

Value mk_list(void) {
    Value v;
    v.t = T_LIST;
    v.u.l = list_new();
    return v;
}

Value mk_dict(void) {
    Value v;
    Dict *d = xmalloc(sizeof(Dict));
    d->n = 0;
    d->cap = 4;
    d->it = xmalloc(sizeof(Pair) * d->cap);
    v.t = T_DICT;
    v.u.d = d;
    return v;
}

void list_push(List *l, Value v) {
    if (l->n == l->cap) {
        l->cap = l->cap * 2;
        l->it = xrealloc(l->it, sizeof(Value) * l->cap);
    }
    l->it[l->n] = v;
    l->n = l->n + 1;
}

/* ---------------- 字典 ---------------- */

/* 找键，返回下标，没有返回 -1。键只认数字和字符串 */
int dict_find(Dict *d, Value k) {
    int i;
    for (i = 0; i < d->n; i++)
        if (val_eq(d->it[i].k, k)) return i;
    return -1;
}

void dict_set(Dict *d, Value k, Value v) {
    int i = dict_find(d, k);
    if (i >= 0) {
        d->it[i].v = v;
        return;
    }
    if (d->n == d->cap) {
        d->cap = d->cap * 2;
        d->it = xrealloc(d->it, sizeof(Pair) * d->cap);
    }
    d->it[d->n].k = k;
    d->it[d->n].v = v;
    d->n = d->n + 1;
}

int dict_del(Dict *d, Value k) {
    int i = dict_find(d, k);
    if (i < 0) return 0;
    memmove(&d->it[i], &d->it[i + 1], sizeof(Pair) * (size_t)(d->n - i - 1));
    d->n = d->n - 1;
    return 1;
}

void dict_clear(Dict *d) {
    d->n = 0;
}

Value mk_func(Func *f) {
    Value v;
    v.t = T_FUNC;
    v.u.f = f;
    return v;
}

Value mk_native(Native *nt) {
    Value v;
    v.t = T_NATIVE;
    v.u.nat = nt;
    return v;
}

/* ---------------- 判断 ---------------- */

int is_num(Value v) {
    return v.t == T_NUM;
}

double as_num(Value v) {
    return v.u.n;
}

/* 真假：0、空串、空列表、空字典、空 都是假 */
int truth(Value v) {
    if (v.t == T_NULL) return 0;
    if (v.t == T_NUM) return v.u.n != 0;
    if (v.t == T_STR) return v.u.s->n > 0;
    if (v.t == T_LIST) return v.u.l->n > 0;
    if (v.t == T_DICT) return v.u.d->n > 0;
    return 1;
}

int val_eq(Value a, Value b) {
    if (a.t != b.t) return 0;
    switch (a.t) {
    case T_NULL:
        return 1;
    case T_NUM:
        return a.u.n == b.u.n;
    case T_STR:
        return a.u.s->n == b.u.s->n && memcmp(a.u.s->p, b.u.s->p, a.u.s->n) == 0;
    case T_LIST: {
        int i;
        if (a.u.l->n != b.u.l->n) return 0;
        for (i = 0; i < a.u.l->n; i++)
            if (!val_eq(a.u.l->it[i], b.u.l->it[i])) return 0;
        return 1;
    }
    case T_DICT: {
        int i;
        if (a.u.d->n != b.u.d->n) return 0;
        for (i = 0; i < a.u.d->n; i++) {
            int j = dict_find(b.u.d, a.u.d->it[i].k);
            if (j < 0 || !val_eq(a.u.d->it[i].v, b.u.d->it[j].v)) return 0;
        }
        return 1;
    }
    case T_FUNC:
        return a.u.f == b.u.f;
    case T_NATIVE:
        return a.u.nat == b.u.nat;
    }
    return 0;
}

const char *type_name_cn(Value v) {
    switch (v.t) {
    case T_NULL:   return "空";
    case T_NUM:    return "数字";
    case T_STR:    return "字符串";
    case T_LIST:   return "列表";
    case T_DICT:   return "字典";
    case T_FUNC:   return "函数";
    case T_NATIVE: return "函数";
    }
    return "未知";
}

/* ---------------- 转文字 ---------------- */

typedef struct {
    char *p;
    int n;
    int cap;
} Buf;

static void bput(Buf *b, const char *s, int n) {
    if (b->n + n + 1 > b->cap) {
        int cap = b->cap ? b->cap : 64;
        while (cap < b->n + n + 1) cap = cap * 2;
        b->p = xrealloc(b->p, cap);
        b->cap = cap;
    }
    memcpy(b->p + b->n, s, n);
    b->n = b->n + n;
    b->p[b->n] = 0;
}

static void bputs(Buf *b, const char *s) {
    bput(b, s, (int)strlen(s));
}

static void bputc(Buf *b, char c) {
    bput(b, &c, 1);
}

/* 数字转文字：整数不带小数点 */
static void num_text(char *out, int cap, double d) {
    if (d != d) {
        snprintf(out, cap, "非数字");
        return;
    }
    if (d == 0) d = fabs(d);
    if (d == floor(d) && fabs(d) < 1e15)
        snprintf(out, cap, "%.0f", d);
    else
        snprintf(out, cap, "%.15g", d);
}

Str *to_text(Value v, int quote) {
    Buf b;
    char tmp[40];
    int i;
    b.p = NULL;
    b.n = 0;
    b.cap = 0;
    switch (v.t) {
    case T_NULL:
        bputs(&b, "空");
        break;
    case T_NUM:
        num_text(tmp, sizeof(tmp), v.u.n);
        bputs(&b, tmp);
        break;
    case T_STR:
        if (quote) bputc(&b, '"');
        bput(&b, v.u.s->p, v.u.s->n);
        if (quote) bputc(&b, '"');
        break;
    case T_LIST:
        bputc(&b, '[');
        for (i = 0; i < v.u.l->n; i++) {
            Str *s;
            if (i > 0) bputs(&b, ", ");
            s = to_text(v.u.l->it[i], 1);
            bput(&b, s->p, s->n);
        }
        bputc(&b, ']');
        break;
    case T_DICT:
        bputc(&b, '{');
        for (i = 0; i < v.u.d->n; i++) {
            Str *ks, *vs;
            if (i > 0) bputs(&b, ", ");
            ks = to_text(v.u.d->it[i].k, 1);
            bput(&b, ks->p, ks->n);
            bputs(&b, ": ");
            vs = to_text(v.u.d->it[i].v, 1);
            bput(&b, vs->p, vs->n);
        }
        bputc(&b, '}');
        break;
    case T_FUNC:
        bputs(&b, "<函数 ");
        bputs(&b, v.u.f->name);
        bputc(&b, '>');
        break;
    case T_NATIVE:
        bputs(&b, "<内置函数 ");
        bputs(&b, v.u.nat->name);
        bputc(&b, '>');
        break;
    }
    if (!b.p) return str_new("", 0);
    return str_new(b.p, b.n);
}

void print_value(FILE *f, Value v, int quote) {
    Str *s = to_text(v, quote);
    fwrite(s->p, 1, s->n, f);
}
