/* B.L. 编译版运行时实现
 * 跟解释器共用同一套语义：值只有五种，数字只有一种，真就是 1、假就是 0
 */

#include "blrt.h"
#include <stdarg.h>

int bl_ln = 0;

/* ---------------- 报错 ---------------- */

void bl_fail(int ln, const char *fmt, ...) {
    va_list ap;
    char b[460];
    va_start(ap, fmt);
    vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    fflush(stdout);
    if (ln > 0)
        fprintf(stderr, "错误：第 %d 行：%s\n", ln, b);
    else
        fprintf(stderr, "错误：%s\n", b);
    exit(1);
}

/* ---------------- 内存 ---------------- */

static void *m_alloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) {
        fprintf(stderr, "内存不够了\n");
        exit(1);
    }
    return p;
}

static void *m_realloc(void *p, size_t n) {
    void *q = realloc(p, n ? n : 1);
    if (!q) {
        fprintf(stderr, "内存不够了\n");
        exit(1);
    }
    return q;
}

/* ---------------- 构造 ---------------- */

BVal bl_null(void) {
    BVal v;
    v.t = BT_NULL;
    v.u.n = 0;
    return v;
}

BVal bl_num(double d) {
    BVal v;
    v.t = BT_NUM;
    v.u.n = d;
    return v;
}

BVal bl_str(const char *p, int n) {
    BVal v;
    BStr *s = m_alloc(sizeof(BStr));
    s->p = m_alloc((size_t)n + 1);
    if (n > 0) memcpy(s->p, p, (size_t)n);
    s->p[n] = 0;
    s->n = n;
    v.t = BT_STR;
    v.u.s = s;
    return v;
}

BVal bl_newlist(void) {
    BVal v;
    BList *l = m_alloc(sizeof(BList));
    l->n = 0;
    l->cap = 4;
    l->it = m_alloc(sizeof(BVal) * 4);
    v.t = BT_LIST;
    v.u.l = l;
    return v;
}

void bl_list_add(BVal v, BVal item) {
    BList *l;
    if (v.t != BT_LIST) bl_fail(bl_ln, "内部错误：往非列表里塞元素");
    l = v.u.l;
    if (l->n == l->cap) {
        l->cap = l->cap * 2;
        l->it = m_realloc(l->it, sizeof(BVal) * (size_t)l->cap);
    }
    l->it[l->n] = item;
    l->n = l->n + 1;
}

BVal bl_makefunc(BFnPtr fn, const char *name, int np) {
    BVal v;
    BFn *f = m_alloc(sizeof(BFn));
    int n = (int)strlen(name);
    f->fn = fn;
    f->name = m_alloc((size_t)n + 1);
    memcpy(f->name, name, (size_t)n + 1);
    f->np = np;
    v.t = BT_FUNC;
    v.u.f = f;
    return v;
}

/* ---------------- 判断与打印 ---------------- */

int bl_truth(BVal v) {
    if (v.t == BT_NULL) return 0;
    if (v.t == BT_NUM) return v.u.n != 0;
    if (v.t == BT_STR) return v.u.s->n > 0;
    if (v.t == BT_LIST) return v.u.l->n > 0;
    return 1;
}

int bl_eq(BVal a, BVal b) {
    if (a.t != b.t) return 0;
    switch (a.t) {
    case BT_NULL: return 1;
    case BT_NUM: return a.u.n == b.u.n;
    case BT_STR:
        return a.u.s->n == b.u.s->n && memcmp(a.u.s->p, b.u.s->p, (size_t)a.u.s->n) == 0;
    case BT_LIST: {
        int i;
        if (a.u.l->n != b.u.l->n) return 0;
        for (i = 0; i < a.u.l->n; i++)
            if (!bl_eq(a.u.l->it[i], b.u.l->it[i])) return 0;
        return 1;
    }
    case BT_FUNC: return a.u.f == b.u.f;
    case BT_NATIVE: return a.u.nat == b.u.nat;
    }
    return 0;
}

const char *bl_typename(BVal v) {
    switch (v.t) {
    case BT_NULL: return "空";
    case BT_NUM: return "数字";
    case BT_STR: return "字符串";
    case BT_LIST: return "列表";
    case BT_FUNC: return "函数";
    case BT_NATIVE: return "函数";
    }
    return "未知";
}

typedef struct {
    char *p;
    int n;
    int cap;
} Buf;

static void bput(Buf *b, const char *s, int n) {
    if (b->n + n + 1 > b->cap) {
        int cap = b->cap ? b->cap : 64;
        while (cap < b->n + n + 1) cap = cap * 2;
        b->p = m_realloc(b->p, (size_t)cap);
        b->cap = cap;
    }
    memcpy(b->p + b->n, s, (size_t)n);
    b->n = b->n + n;
    b->p[b->n] = 0;
}

static void bputs(Buf *b, const char *s) {
    bput(b, s, (int)strlen(s));
}

static void bputc(Buf *b, char c) {
    bput(b, &c, 1);
}

static void num_text(char *out, int cap, double d) {
    if (d != d) {
        snprintf(out, (size_t)cap, "非数字");
        return;
    }
    if (d == 0) d = fabs(d);
    if (d == floor(d) && fabs(d) < 1e15)
        snprintf(out, (size_t)cap, "%.0f", d);
    else
        snprintf(out, (size_t)cap, "%.15g", d);
}

static BStr *bl_text(BVal v, int quote) {
    Buf b;
    char tmp[40];
    int i;
    b.p = NULL;
    b.n = 0;
    b.cap = 0;
    switch (v.t) {
    case BT_NULL:
        bputs(&b, "空");
        break;
    case BT_NUM:
        num_text(tmp, (int)sizeof(tmp), v.u.n);
        bputs(&b, tmp);
        break;
    case BT_STR:
        if (quote) bputc(&b, '"');
        bput(&b, v.u.s->p, v.u.s->n);
        if (quote) bputc(&b, '"');
        break;
    case BT_LIST:
        bputc(&b, '[');
        for (i = 0; i < v.u.l->n; i++) {
            BStr *s;
            if (i > 0) bputs(&b, ", ");
            s = bl_text(v.u.l->it[i], 1);
            bput(&b, s->p, s->n);
        }
        bputc(&b, ']');
        break;
    case BT_FUNC:
        bputs(&b, "<函数 ");
        bputs(&b, v.u.f->name);
        bputc(&b, '>');
        break;
    case BT_NATIVE:
        bputs(&b, "<内置函数 ");
        bputs(&b, v.u.nat->name);
        bputc(&b, '>');
        break;
    }
    if (!b.p) return bl_str("", 0).u.s;
    return bl_str(b.p, b.n).u.s;
}

void bl_print_val(BVal v, int quote) {
    BStr *s = bl_text(v, quote);
    fwrite(s->p, 1, (size_t)s->n, stdout);
}

/* ---------------- UTF-8 工具 ---------------- */

static int u8len(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

static int u8count(const char *p, int n) {
    int i = 0, c = 0;
    while (i < n) {
        i += u8len((unsigned char)p[i]);
        c++;
    }
    return c;
}

static int u8off(const char *p, int n, int ci) {
    int i = 0, c = 0;
    while (i < n && c < ci) {
        i += u8len((unsigned char)p[i]);
        c++;
    }
    return i;
}

/* ---------------- 运算 ---------------- */

BVal bl_op(int op, BVal a, BVal b, int ln) {
    switch (op) {
    case BOP_ADD:
        if (a.t == BT_NUM && b.t == BT_NUM) return bl_num(a.u.n + b.u.n);
        if (a.t == BT_LIST && b.t == BT_LIST) {
            BVal r = bl_newlist();
            int i;
            for (i = 0; i < a.u.l->n; i++) bl_list_add(r, a.u.l->it[i]);
            for (i = 0; i < b.u.l->n; i++) bl_list_add(r, b.u.l->it[i]);
            return r;
        }
        if (a.t == BT_STR || b.t == BT_STR) {
            BStr *x = bl_text(a, 0);
            BStr *y = bl_text(b, 0);
            char *p = m_alloc((size_t)x->n + (size_t)y->n + 1);
            memcpy(p, x->p, (size_t)x->n);
            memcpy(p + x->n, y->p, (size_t)y->n);
            p[x->n + y->n] = 0;
            return bl_str(p, x->n + y->n);
        }
        bl_fail(ln, "%s和%s不能相加", bl_typename(a), bl_typename(b));

    case BOP_SUB:
    case BOP_MUL:
    case BOP_DIV:
    case BOP_MOD:
        if (a.t != BT_NUM || b.t != BT_NUM)
            bl_fail(ln, "这个运算两边都得是数字，现在左边是%s，右边是%s",
                    bl_typename(a), bl_typename(b));
        if (op == BOP_SUB) return bl_num(a.u.n - b.u.n);
        if (op == BOP_MUL) return bl_num(a.u.n * b.u.n);
        if (b.u.n == 0) bl_fail(ln, "除数不能是 0");
        if (op == BOP_DIV) return bl_num(a.u.n / b.u.n);
        return bl_num(fmod(a.u.n, b.u.n));

    case BOP_EQ: return bl_num(bl_eq(a, b) ? 1 : 0);
    case BOP_NE: return bl_num(bl_eq(a, b) ? 0 : 1);

    case BOP_LT:
    case BOP_LE:
    case BOP_GT:
    case BOP_GE: {
        int c;
        double x = 0, y = 0;
        if (a.t == BT_NUM && b.t == BT_NUM) {
            x = a.u.n;
            y = b.u.n;
        } else if (a.t == BT_STR && b.t == BT_STR) {
            int r = strcmp(a.u.s->p, b.u.s->p);
            x = r < 0 ? -1 : (r > 0 ? 1 : 0);
            y = 0;
        } else {
            bl_fail(ln, "%s和%s不能比大小", bl_typename(a), bl_typename(b));
        }
        if (x < y) c = -1;
        else if (x > y) c = 1;
        else c = 0;
        if (op == BOP_LT) return bl_num(c < 0 ? 1 : 0);
        if (op == BOP_LE) return bl_num(c <= 0 ? 1 : 0);
        if (op == BOP_GT) return bl_num(c > 0 ? 1 : 0);
        return bl_num(c >= 0 ? 1 : 0);
    }
    }
    bl_fail(ln, "内部错误：不认识的运算符");
    return bl_null();
}

BVal bl_un(int op, BVal a, int ln) {
    if (op == BOP_NOT) return bl_num(bl_truth(a) ? 0 : 1);
    if (a.t != BT_NUM) bl_fail(ln, "负号只能用在数字上，这个是%s", bl_typename(a));
    return bl_num(-a.u.n);
}

/* ---------------- 下标 ---------------- */

BVal bl_index(BVal o, BVal i, int ln) {
    if (o.t != BT_LIST && o.t != BT_STR)
        bl_fail(ln, "%s不能用下标取值", bl_typename(o));
    if (i.t != BT_NUM) bl_fail(ln, "下标必须是数字，这个是%s", bl_typename(i));
    if (i.u.n != floor(i.u.n)) bl_fail(ln, "下标必须是整数");
    if (o.t == BT_LIST) {
        int len = o.u.l->n;
        int k = (int)i.u.n;
        if (k < 0) k = k + len;
        if (k < 0 || k >= len) bl_fail(ln, "下标 %d 越界了，这个列表只有 %d 项", (int)i.u.n, len);
        return o.u.l->it[k];
    } else {
        int cnt = u8count(o.u.s->p, o.u.s->n);
        int k = (int)i.u.n;
        int off, off2;
        if (k < 0) k = k + cnt;
        if (k < 0 || k >= cnt) bl_fail(ln, "下标 %d 越界了，这个字符串只有 %d 个字", (int)i.u.n, cnt);
        off = u8off(o.u.s->p, o.u.s->n, k);
        off2 = u8off(o.u.s->p, o.u.s->n, k + 1);
        return bl_str(o.u.s->p + off, off2 - off);
    }
}

void bl_setindex(BVal o, BVal i, BVal v, int ln) {
    int len, k;
    if (o.t != BT_LIST) bl_fail(ln, "%s不能用下标赋值", bl_typename(o));
    if (i.t != BT_NUM || i.u.n != floor(i.u.n)) bl_fail(ln, "下标必须是整数");
    len = o.u.l->n;
    k = (int)i.u.n;
    if (k < 0) k = k + len;
    if (k < 0 || k >= len) bl_fail(ln, "下标 %d 越界了，这个列表只有 %d 项", (int)i.u.n, len);
    o.u.l->it[k] = v;
}

int bl_iter_count(BVal v, int ln) {
    if (v.t == BT_LIST) return v.u.l->n;
    if (v.t == BT_STR) return u8count(v.u.s->p, v.u.s->n);
    bl_fail(ln, "for 只能遍历列表或字符串，这个是%s", bl_typename(v));
    return 0;
}

BVal bl_iter_at(BVal v, int i, int ln) {
    (void)ln;
    if (v.t == BT_LIST) return v.u.l->it[i];
    {
        int o1 = u8off(v.u.s->p, v.u.s->n, i);
        int o2 = u8off(v.u.s->p, v.u.s->n, i + 1);
        return bl_str(v.u.s->p + o1, o2 - o1);
    }
}

/* ---------------- 内置函数 ---------------- */

static int arity(int ln, BNat *nt, int n) {
    if (n < nt->min || (nt->max >= 0 && n > nt->max))
        bl_fail(ln, "内置函数 %s 的参数个数不对", nt->name);
    return 1;
}

static BVal n_print(BVal *a, int n) {
    int i;
    for (i = 0; i < n; i++) {
        if (i > 0) fputc(' ', stdout);
        bl_print_val(a[i], 0);
    }
    fputc('\n', stdout);
    return bl_null();
}

static BVal n_input(BVal *a, int n) {
    char buf[1024];
    int len;
    if (n > 0) {
        bl_print_val(a[0], 0);
        fflush(stdout);
    }
    if (!fgets(buf, sizeof(buf), stdin)) return bl_str("", 0);
    len = (int)strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[len - 1] = 0;
        len--;
    }
    return bl_str(buf, len);
}

static BVal n_len(BVal *a, int n) {
    (void)n;
    if (a[0].t == BT_STR) return bl_num(u8count(a[0].u.s->p, a[0].u.s->n));
    if (a[0].t == BT_LIST) return bl_num(a[0].u.l->n);
    bl_fail(bl_ln, "长() 只能用在字符串或列表上，这个是%s", bl_typename(a[0]));
    return bl_null();
}

static BVal n_range(BVal *a, int n) {
    double s, e;
    int i, cnt;
    BVal r;
    if (a[0].t != BT_NUM || a[n - 1].t != BT_NUM)
        bl_fail(bl_ln, "范围() 的参数必须是数字");
    s = n == 1 ? 0 : a[0].u.n;
    e = n == 1 ? a[0].u.n : a[1].u.n;
    r = bl_newlist();
    if (e <= s) return r;
    cnt = (int)(e - s);
    if (cnt > 1000000) bl_fail(bl_ln, "范围() 太大了，超过一百万个数");
    for (i = 0; i < cnt; i++) bl_list_add(r, bl_num(s + i));
    return r;
}

static BVal n_push(BVal *a, int n) {
    (void)n;
    if (a[0].t != BT_LIST)
        bl_fail(bl_ln, "追加() 的第一个参数必须是列表，这个是%s", bl_typename(a[0]));
    bl_list_add(a[0], a[1]);
    return a[0];
}

static BVal n_pop(BVal *a, int n) {
    (void)n;
    if (a[0].t != BT_LIST)
        bl_fail(bl_ln, "弹出() 的参数必须是列表，这个是%s", bl_typename(a[0]));
    if (a[0].u.l->n == 0) bl_fail(bl_ln, "空列表没有东西可以弹出");
    a[0].u.l->n = a[0].u.l->n - 1;
    return a[0].u.l->it[a[0].u.l->n];
}

static BVal n_num(BVal *a, int n) {
    (void)n;
    if (a[0].t == BT_NUM) return a[0];
    if (a[0].t == BT_STR) {
        const char *p = a[0].u.s->p;
        char *end;
        double d = strtod(p, &end);
        while (*end == ' ') end++;
        if (end == p || *end != 0) bl_fail(bl_ln, "%s 不是数字", p);
        return bl_num(d);
    }
    bl_fail(bl_ln, "数() 不能把%s转成数字", bl_typename(a[0]));
    return bl_null();
}

static BVal n_str(BVal *a, int n) {
    BStr *s;
    (void)n;
    s = bl_text(a[0], 0);
    return bl_str(s->p, s->n);
}

static BVal n_type(BVal *a, int n) {
    (void)n;
    return bl_str(bl_typename(a[0]), (int)strlen(bl_typename(a[0])));
}

static BVal n_abs(BVal *a, int n) {
    (void)n;
    if (a[0].t != BT_NUM) bl_fail(bl_ln, "绝对值() 只能用在数字上，这个是%s", bl_typename(a[0]));
    return bl_num(fabs(a[0].u.n));
}

static BNat NAT[] = {
    {"印", n_print, 0, -1}, {"print", n_print, 0, -1},
    {"读", n_input, 0, 1}, {"input", n_input, 0, 1},
    {"长", n_len, 1, 1}, {"len", n_len, 1, 1},
    {"范围", n_range, 1, 2}, {"range", n_range, 1, 2},
    {"追加", n_push, 2, 2}, {"push", n_push, 2, 2},
    {"弹出", n_pop, 1, 1}, {"pop", n_pop, 1, 1},
    {"数", n_num, 1, 1}, {"num", n_num, 1, 1},
    {"字", n_str, 1, 1}, {"str", n_str, 1, 1},
    {"类型", n_type, 1, 1}, {"type", n_type, 1, 1},
    {"绝对值", n_abs, 1, 1}, {"abs", n_abs, 1, 1},
    {NULL, NULL, 0, 0}
};

BVal bl_getnative(const char *name) {
    int i;
    BVal v;
    for (i = 0; NAT[i].name; i++) {
        if (strcmp(NAT[i].name, name) == 0) {
            v.t = BT_NATIVE;
            v.u.nat = &NAT[i];
            return v;
        }
    }
    bl_fail(bl_ln, "变量 %s 还没定义，先用 let 定义", name);
    return bl_null();
}

/* ---------------- 调用 ---------------- */

BVal bl_call(BVal f, BVal *a, int n, int ln) {
    if (f.t == BT_NATIVE) {
        arity(ln, f.u.nat, n);
        return f.u.nat->fn(a, n);
    }
    if (f.t == BT_FUNC) {
        BFn *fn = f.u.f;
        if (n != fn->np)
            bl_fail(ln, "函数 %s 要 %d 个参数，给了 %d 个", fn->name, fn->np, n);
        return fn->fn(a, n);
    }
    bl_fail(ln, "%s不是函数，不能调用", bl_typename(f));
    return bl_null();
}