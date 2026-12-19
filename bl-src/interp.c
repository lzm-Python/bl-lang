/* B.L. 解释器
 * 拿着语法树直接跑：语句一条条执行，表达式边算边出值
 * 控制流用返回值状态表示：正常、return、break、continue、出错
 *
 * 语言 0.2：字典、切片、方法调用、成员判断、增强赋值、默认参数、双变量遍历，
 *           内置函数铺到 50 个左右，覆盖 Python 核心内建的主要能力（不含第三方库）
 */

#include "bl.h"
#include <time.h>
#include <wchar.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#endif

int g_ln_now = 0;   /* 正在执行的那一行，内置函数报错用 */

static Env *G;      /* 全局环境，内置函数放这里 */
static int depth;   /* 调用深度，防死递归把栈撑爆 */

/* ---------------- 环境 ---------------- */

Env *env_new(Env *up) {
    Env *e = xmalloc(sizeof(Env));
    e->b = NULL;
    e->up = up;
    return e;
}

void env_def(Env *e, const char *name, Value v) {
    Bind *b = xmalloc(sizeof(Bind));
    b->name = xstrdup2(name);
    b->v = v;
    b->next = e->b;
    e->b = b;
}

static Bind *find(Env *e, const char *name) {
    for (; e; e = e->up) {
        Bind *b;
        for (b = e->b; b; b = b->next)
            if (strcmp(b->name, name) == 0) return b;
    }
    return NULL;
}

int env_get(Env *e, const char *name, Value *out) {
    Bind *b = find(e, name);
    if (!b) return 0;
    *out = b->v;
    return 1;
}

int env_set(Env *e, const char *name, Value v) {
    Bind *b = find(e, name);
    if (!b) return 0;
    b->v = v;
    return 1;
}

/* ---------------- 小工具 ---------------- */

static int is_int(Value v) {
    return v.t == T_NUM && v.u.n == floor(v.u.n);
}

static Value need_num(Value v, const char *who) {
    if (v.t != T_NUM) {
        err_set(0, "%s 要的是数字，这个是%s", who, type_name_cn(v));
        return mk_null();
    }
    return v;
}

static Value need_list(Value v, const char *who) {
    if (v.t != T_LIST) {
        err_set(0, "%s 要的是列表，这个是%s", who, type_name_cn(v));
        return mk_null();
    }
    return v;
}

static Value need_str(Value v, const char *who) {
    if (v.t != T_STR) {
        err_set(0, "%s 要的是字符串，这个是%s", who, type_name_cn(v));
        return mk_null();
    }
    return v;
}

static Value need_dict(Value v, const char *who) {
    if (v.t != T_DICT) {
        err_set(0, "%s 要的是字典，这个是%s", who, type_name_cn(v));
        return mk_null();
    }
    return v;
}

/* 字符串比较，返回 -1/0/1 */
static int str_cmp(Str *a, Str *b) {
    int n = a->n < b->n ? a->n : b->n;
    int c = n > 0 ? memcmp(a->p, b->p, n) : 0;
    if (c != 0) return c < 0 ? -1 : 1;
    if (a->n == b->n) return 0;
    return a->n < b->n ? -1 : 1;
}

/* 通用比较：数字按大小，字符串按字典序 */
static int cmp_val(Value a, Value b, int *ok) {
    *ok = 1;
    if (a.t == T_NUM && b.t == T_NUM) {
        if (a.u.n < b.u.n) return -1;
        if (a.u.n > b.u.n) return 1;
        return 0;
    }
    if (a.t == T_STR && b.t == T_STR) return str_cmp(a.u.s, b.u.s);
    *ok = 0;
    return 0;
}

/* ---------------- 内置函数 ---------------- */

static Value bi_print(Value *a, int n) {
    int i;
    for (i = 0; i < n; i++) {
        if (i > 0) fputc(' ', stdout);
        print_value(stdout, a[i], 0);
    }
    fputc('\n', stdout);
    return mk_null();
}

static Value bi_input(Value *a, int n) {
    char buf[1024];
    int len;
    if (n > 0) {
        print_value(stdout, a[0], 0);
        fflush(stdout);
    }
    if (!fgets(buf, sizeof(buf), stdin)) return mk_str("", 0);
    len = (int)strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[len - 1] = 0;
        len--;
    }
    return mk_str(buf, len);
}

static Value bi_len(Value *a, int n) {
    (void)n;
    if (a[0].t == T_STR) return mk_num(u8count(a[0].u.s->p, a[0].u.s->n));
    if (a[0].t == T_LIST) return mk_num(a[0].u.l->n);
    if (a[0].t == T_DICT) return mk_num(a[0].u.d->n);
    err_set(0, "长() 只能用在字符串、列表、字典上，这个是%s", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_range(Value *a, int n) {
    double s, e, st = 1;
    Value r = mk_list();
    int i, cnt;
    if (a[0].t != T_NUM || a[n - 1].t != T_NUM) {
        err_set(0, "范围() 的参数必须是数字");
        return mk_null();
    }
    if (n == 1) { s = 0; e = a[0].u.n; }
    else { s = a[0].u.n; e = a[1].u.n; }
    if (n == 3) {
        st = a[2].u.n;
        if (st == 0) {
            err_set(0, "范围() 的步长不能是 0");
            return mk_null();
        }
    }
    if (st > 0) cnt = (int)ceil((e - s) / st);
    else cnt = (int)ceil((s - e) / -st);
    if (cnt < 0) cnt = 0;
    if (cnt > 1000000) {
        err_set(0, "范围() 太大了，超过一百万个数");
        return mk_null();
    }
    for (i = 0; i < cnt; i++) list_push(r.u.l, mk_num(s + i * st));
    return r;
}

static Value bi_push(Value *a, int n) {
    int i;
    if (a[0].t != T_LIST) {
        err_set(0, "追加() 的第一个参数必须是列表，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    for (i = 1; i < n; i++) list_push(a[0].u.l, a[i]);
    return a[0];
}

static Value bi_pop(Value *a, int n) {
    List *l;
    if (a[0].t != T_LIST) {
        err_set(0, "弹出() 的参数必须是列表，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    l = a[0].u.l;
    if (l->n == 0) {
        err_set(0, "空列表没有东西可以弹出");
        return mk_null();
    }
    if (n >= 2) {
        int k = (int)a[1].u.n;
        Value v;
        if (k < 0) k = k + l->n;
        if (k < 0 || k >= l->n) {
            err_set(0, "弹出() 的下标越界了");
            return mk_null();
        }
        v = l->it[k];
        memmove(&l->it[k], &l->it[k + 1], sizeof(Value) * (size_t)(l->n - k - 1));
        l->n = l->n - 1;
        return v;
    }
    l->n = l->n - 1;
    return l->it[l->n];
}

static Value bi_num(Value *a, int n) {
    (void)n;
    if (a[0].t == T_NUM) return a[0];
    if (a[0].t == T_STR) {
        const char *p = a[0].u.s->p;
        char *end;
        double d = strtod(p, &end);
        while (*end == ' ') end++;
        if (end == p || *end != 0) {
            err_set(0, "%s 不是数字", a[0].u.s->p);
            return mk_null();
        }
        return mk_num(d);
    }
    err_set(0, "数() 不能把%s转成数字", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_str(Value *a, int n) {
    Str *s;
    (void)n;
    s = to_text(a[0], 0);
    return mk_str(s->p, s->n);
}

static Value bi_type(Value *a, int n) {
    (void)n;
    return mk_cstr(type_name_cn(a[0]));
}

static Value bi_abs(Value *a, int n) {
    (void)n;
    if (a[0].t != T_NUM) {
        err_set(0, "绝对值() 只能用在数字上，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    return mk_num(fabs(a[0].u.n));
}

/* 最小/最大：既可以 min(a, b, ...) 也可以 min(列表) */
static Value bi_min(Value *a, int n) {
    Value best;
    int i, ok;
    if (n == 1 && a[0].t == T_LIST) {
        if (a[0].u.l->n == 0) {
            err_set(0, "空列表没有最小值");
            return mk_null();
        }
        best = a[0].u.l->it[0];
        for (i = 1; i < a[0].u.l->n; i++) {
            if (cmp_val(a[0].u.l->it[i], best, &ok) < 0 && ok) best = a[0].u.l->it[i];
        }
        return best;
    }
    best = a[0];
    for (i = 1; i < n; i++)
        if (cmp_val(a[i], best, &ok) < 0 && ok) best = a[i];
    return best;
}

static Value bi_max(Value *a, int n) {
    Value best;
    int i, ok;
    if (n == 1 && a[0].t == T_LIST) {
        if (a[0].u.l->n == 0) {
            err_set(0, "空列表没有最大值");
            return mk_null();
        }
        best = a[0].u.l->it[0];
        for (i = 1; i < a[0].u.l->n; i++) {
            if (cmp_val(a[0].u.l->it[i], best, &ok) > 0 && ok) best = a[0].u.l->it[i];
        }
        return best;
    }
    best = a[0];
    for (i = 1; i < n; i++)
        if (cmp_val(a[i], best, &ok) > 0 && ok) best = a[i];
    return best;
}

static Value bi_sum(Value *a, int n) {
    double s = 0;
    int i;
    if (a[0].t != T_LIST) {
        err_set(0, "求和() 要的是列表，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    for (i = 0; i < a[0].u.l->n; i++) {
        if (a[0].u.l->it[i].t != T_NUM) {
            err_set(0, "求和() 的列表里只能放数字，第 %d 项是%s", i + 1, type_name_cn(a[0].u.l->it[i]));
            return mk_null();
        }
        s = s + a[0].u.l->it[i].u.n;
    }
    if (n >= 2 && a[1].t == T_NUM) s = s + a[1].u.n;
    return mk_num(s);
}

static Value bi_sorted(Value *a, int n) {
    Value r = mk_list();
    int i, j, ok;
    int desc = 0;
    if (a[0].t != T_LIST) {
        err_set(0, "排序() 要的是列表，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    if (n >= 2) desc = truth(a[1]);
    for (i = 0; i < a[0].u.l->n; i++) list_push(r.u.l, a[0].u.l->it[i]);
    for (i = 1; i < r.u.l->n; i++) {
        Value t = r.u.l->it[i];
        j = i - 1;
        while (j >= 0) {
            int c = cmp_val(r.u.l->it[j], t, &ok);
            if (!ok) {
                err_set(0, "排序() 里只能放同一类东西（全是数字或者全是字符串）");
                return mk_null();
            }
            if (desc ? (c < 0) : (c > 0)) {
                r.u.l->it[j + 1] = r.u.l->it[j];
                j--;
            } else break;
        }
        r.u.l->it[j + 1] = t;
    }
    return r;
}

static Value bi_reversed(Value *a, int n) {
    Value r;
    int i;
    (void)n;
    if (a[0].t == T_LIST) {
        r = mk_list();
        for (i = a[0].u.l->n - 1; i >= 0; i--) list_push(r.u.l, a[0].u.l->it[i]);
        return r;
    }
    if (a[0].t == T_STR) {
        int cnt = u8count(a[0].u.s->p, a[0].u.s->n);
        char *b = xmalloc(a[0].u.s->n + 1);
        int at2 = 0;
        for (i = cnt - 1; i >= 0; i--) {
            int o1 = u8off(a[0].u.s->p, a[0].u.s->n, i);
            int o2 = u8off(a[0].u.s->p, a[0].u.s->n, i + 1);
            memcpy(b + at2, a[0].u.s->p + o1, (size_t)(o2 - o1));
            at2 += o2 - o1;
        }
        b[at2] = 0;
        return mk_str(b, at2);
    }
    err_set(0, "倒序() 只能用在列表或字符串上，这个是%s", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_join(Value *a, int n) {
    Str *sep;
    Value list;
    int i;
    char *b;
    int bn = 0, cap;
    (void)n;
    if (a[0].t != T_STR) {
        err_set(0, "合并() 的第一个参数是分隔符，要字符串");
        return mk_null();
    }
    list = need_list(a[1], "合并()");
    if (g_err) return mk_null();
    sep = a[0].u.s;
    cap = 64;
    b = xmalloc(cap);
    b[0] = 0;
    for (i = 0; i < list.u.l->n; i++) {
        Str *s = to_text(list.u.l->it[i], 0);
        int need = bn + sep->n + s->n + 1;
        if (need > cap) {
            while (cap < need) cap = cap * 2;
            b = xrealloc(b, cap);
        }
        if (i > 0) {
            memcpy(b + bn, sep->p, (size_t)sep->n);
            bn += sep->n;
        }
        memcpy(b + bn, s->p, (size_t)s->n);
        bn += s->n;
        b[bn] = 0;
    }
    return mk_str(b, bn);
}

static Value bi_split(Value *a, int n) {
    Value r = mk_list();
    Str *s;
    if (a[0].t != T_STR) {
        err_set(0, "切分() 要的是字符串，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    s = a[0].u.s;
    if (n < 2 || a[1].t == T_NULL) {
        /* 不给分隔符：按空白切，连续空白算一个 */
        int i = 0;
        while (i < s->n) {
            int st;
            while (i < s->n && (s->p[i] == ' ' || s->p[i] == '\t' || s->p[i] == '\r' || s->p[i] == '\n')) i++;
            st = i;
            while (i < s->n && !(s->p[i] == ' ' || s->p[i] == '\t' || s->p[i] == '\r' || s->p[i] == '\n')) i++;
            if (i > st) list_push(r.u.l, mk_str(s->p + st, i - st));
        }
        return r;
    }
    {
        Str *sep = a[1].u.s;
        int i = 0, st = 0;
        if (sep->n == 0) {
            err_set(0, "切分() 的分隔符不能是空字符串");
            return mk_null();
        }
        while (i + sep->n <= s->n) {
            if (memcmp(s->p + i, sep->p, (size_t)sep->n) == 0) {
                list_push(r.u.l, mk_str(s->p + st, i - st));
                i += sep->n;
                st = i;
            } else i++;
        }
        list_push(r.u.l, mk_str(s->p + st, s->n - st));
        return r;
    }
}

static Value bi_replace(Value *a, int n) {
    Str *s, *x, *y;
    char *b;
    int bn = 0, cap, i = 0;
    (void)n;
    if (a[0].t != T_STR || a[1].t != T_STR || a[2].t != T_STR) {
        err_set(0, "替换() 三个参数都得是字符串");
        return mk_null();
    }
    s = a[0].u.s; x = a[1].u.s; y = a[2].u.s;
    if (x->n == 0) {
        err_set(0, "替换() 的旧内容不能是空字符串");
        return mk_null();
    }
    cap = s->n + 16;
    b = xmalloc(cap);
    while (i + x->n <= s->n) {
        if (memcmp(s->p + i, x->p, (size_t)x->n) == 0) {
            if (bn + y->n + 1 > cap) {
                while (cap < bn + y->n + 1) cap = cap * 2;
                b = xrealloc(b, cap);
            }
            memcpy(b + bn, y->p, (size_t)y->n);
            bn += y->n;
            i += x->n;
        } else {
            if (bn + 2 > cap) {
                cap = cap * 2;
                b = xrealloc(b, cap);
            }
            b[bn++] = s->p[i++];
        }
    }
    while (i < s->n) {
        if (bn + 2 > cap) {
            cap = cap * 2;
            b = xrealloc(b, cap);
        }
        b[bn++] = s->p[i++];
    }
    b[bn] = 0;
    return mk_str(b, bn);
}

static Value bi_find(Value *a, int n) {
    Str *s, *x;
    int i, cnt;
    (void)n;
    if (a[0].t != T_STR || a[1].t != T_STR) {
        err_set(0, "查找() 两个参数都得是字符串");
        return mk_null();
    }
    s = a[0].u.s;
    x = a[1].u.s;
    for (i = 0; i + x->n <= s->n; i++) {
        if (memcmp(s->p + i, x->p, (size_t)x->n) == 0) {
            return mk_num(u8count(s->p, i));
        }
    }
    cnt = 0;
    (void)cnt;
    return mk_num(-1);
}

static Value bi_strip(Value *a, int n) {
    Str *s;
    int st = 0, e;
    (void)n;
    s = need_str(a[0], "去空()").u.s;
    if (g_err) return mk_null();
    e = s->n;
    while (st < e && (s->p[st] == ' ' || s->p[st] == '\t' || s->p[st] == '\r' || s->p[st] == '\n')) st++;
    while (e > st && (s->p[e - 1] == ' ' || s->p[e - 1] == '\t' || s->p[e - 1] == '\r' || s->p[e - 1] == '\n')) e--;
    return mk_str(s->p + st, e - st);
}

static Value bi_upper(Value *a, int n) {
    Str *s;
    char *b;
    int i;
    (void)n;
    s = need_str(a[0], "大写()").u.s;
    if (g_err) return mk_null();
    b = xmalloc(s->n + 1);
    for (i = 0; i < s->n; i++) {
        char c = s->p[i];
        b[i] = (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
    }
    b[s->n] = 0;
    return mk_str(b, s->n);
}

static Value bi_lower(Value *a, int n) {
    Str *s;
    char *b;
    int i;
    (void)n;
    s = need_str(a[0], "小写()").u.s;
    if (g_err) return mk_null();
    b = xmalloc(s->n + 1);
    for (i = 0; i < s->n; i++) {
        char c = s->p[i];
        b[i] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
    }
    b[s->n] = 0;
    return mk_str(b, s->n);
}

static Value bi_startswith(Value *a, int n) {
    Str *s, *x;
    (void)n;
    if (a[0].t != T_STR || a[1].t != T_STR) {
        err_set(0, "开头() 两个参数都得是字符串");
        return mk_null();
    }
    s = a[0].u.s; x = a[1].u.s;
    if (x->n > s->n) return mk_num(0);
    return mk_num(memcmp(s->p, x->p, (size_t)x->n) == 0 ? 1 : 0);
}

static Value bi_endswith(Value *a, int n) {
    Str *s, *x;
    (void)n;
    if (a[0].t != T_STR || a[1].t != T_STR) {
        err_set(0, "结尾() 两个参数都得是字符串");
        return mk_null();
    }
    s = a[0].u.s; x = a[1].u.s;
    if (x->n > s->n) return mk_num(0);
    return mk_num(memcmp(s->p + s->n - x->n, x->p, (size_t)x->n) == 0 ? 1 : 0);
}

static Value bi_int(Value *a, int n) {
    (void)n;
    if (a[0].t == T_NUM) return mk_num(a[0].u.n < 0 ? ceil(a[0].u.n) : floor(a[0].u.n));
    if (a[0].t == T_STR) {
        double d = atof(a[0].u.s->p);
        return mk_num(d < 0 ? ceil(d) : floor(d));
    }
    err_set(0, "整数() 不能把%s转成数字", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_float(Value *a, int n) {
    (void)n;
    if (a[0].t == T_NUM) return a[0];
    if (a[0].t == T_STR) return mk_num(atof(a[0].u.s->p));
    err_set(0, "小数() 不能把%s转成数字", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_round(Value *a, int n) {
    double d, f;
    int k = 0;
    if (a[0].t != T_NUM) {
        err_set(0, "四舍五入() 要的是数字");
        return mk_null();
    }
    if (n >= 2) k = (int)a[1].u.n;
    f = pow(10, k);
    d = a[0].u.n * f;
    d = d < 0 ? -floor(-d + 0.5) : floor(d + 0.5);
    return mk_num(d / f);
}

static Value bi_sqrt(Value *a, int n) {
    (void)n;
    if (a[0].t != T_NUM || a[0].u.n < 0) {
        err_set(0, "根号() 要一个不小心的数字");
        return mk_null();
    }
    return mk_num(sqrt(a[0].u.n));
}

static Value bi_pow(Value *a, int n) {
    (void)n;
    if (a[0].t != T_NUM || a[1].t != T_NUM) {
        err_set(0, "幂() 两个参数都得是数字");
        return mk_null();
    }
    return mk_num(pow(a[0].u.n, a[1].u.n));
}

static Value bi_rand(Value *a, int n) {
    (void)a; (void)n;
    return mk_num((double)rand() / (double)RAND_MAX);
}

static Value bi_randint(Value *a, int n) {
    int lo, hi;
    (void)n;
    if (a[0].t != T_NUM || a[1].t != T_NUM) {
        err_set(0, "随机整数() 两个参数都得是数字");
        return mk_null();
    }
    lo = (int)a[0].u.n;
    hi = (int)a[1].u.n;
    if (hi < lo) {
        int t = lo; lo = hi; hi = t;
    }
    return mk_num(lo + rand() % (hi - lo + 1));
}

static Value bi_time(Value *a, int n) {
    (void)a; (void)n;
    return mk_num((double)time(NULL));
}

static Value bi_now(Value *a, int n) {
    time_t t = time(NULL);
    struct tm *tmv;
    char b[64];
    (void)a; (void)n;
    tmv = localtime(&t);
    snprintf(b, sizeof(b), "%04d-%02d-%02d %02d:%02d:%02d",
             tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
             tmv->tm_hour, tmv->tm_min, tmv->tm_sec);
    return mk_cstr(b);
}

static Value bi_enumerate(Value *a, int n) {
    Value r = mk_list();
    int i;
    (void)n;
    if (a[0].t == T_LIST) {
        for (i = 0; i < a[0].u.l->n; i++) {
            Value p = mk_list();
            list_push(p.u.l, mk_num(i));
            list_push(p.u.l, a[0].u.l->it[i]);
            list_push(r.u.l, p);
        }
        return r;
    }
    if (a[0].t == T_DICT) {
        for (i = 0; i < a[0].u.d->n; i++) {
            Value p = mk_list();
            list_push(p.u.l, mk_num(i));
            list_push(p.u.l, a[0].u.d->it[i].k);
            list_push(r.u.l, p);
        }
        return r;
    }
    err_set(0, "枚举() 只能用在列表或字典上");
    return mk_null();
}

static Value bi_zip(Value *a, int n) {
    Value r = mk_list();
    int i, cnt;
    if (a[0].t != T_LIST || a[1].t != T_LIST) {
        err_set(0, "拉链() 两个参数都得是列表");
        return mk_null();
    }
    cnt = a[0].u.l->n < a[1].u.l->n ? a[0].u.l->n : a[1].u.l->n;
    for (i = 0; i < cnt; i++) {
        Value p = mk_list();
        list_push(p.u.l, a[0].u.l->it[i]);
        list_push(p.u.l, a[1].u.l->it[i]);
        list_push(r.u.l, p);
    }
    (void)n;
    return r;
}

static Value bi_any(Value *a, int n) {
    int i;
    (void)n;
    if (a[0].t != T_LIST) {
        err_set(0, "任一() 要的是列表");
        return mk_null();
    }
    for (i = 0; i < a[0].u.l->n; i++)
        if (truth(a[0].u.l->it[i])) return mk_num(1);
    return mk_num(0);
}

static Value bi_all(Value *a, int n) {
    int i;
    (void)n;
    if (a[0].t != T_LIST) {
        err_set(0, "全部() 要的是列表");
        return mk_null();
    }
    for (i = 0; i < a[0].u.l->n; i++)
        if (!truth(a[0].u.l->it[i])) return mk_num(0);
    return mk_num(1);
}

/* 码点转 UTF-8 */
static Value bi_chr(Value *a, int n) {
    unsigned cp;
    char b[8];
    int bn = 0;
    (void)n;
    if (a[0].t != T_NUM) {
        err_set(0, "字符() 要的是数字（码点）");
        return mk_null();
    }
    cp = (unsigned)a[0].u.n;
    if (cp < 0x80) {
        b[bn++] = (char)cp;
    } else if (cp < 0x800) {
        b[bn++] = (char)(0xC0 | (cp >> 6));
        b[bn++] = (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        b[bn++] = (char)(0xE0 | (cp >> 12));
        b[bn++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        b[bn++] = (char)(0x80 | (cp & 0x3F));
    } else {
        b[bn++] = (char)(0xF0 | (cp >> 18));
        b[bn++] = (char)(0x80 | ((cp >> 12) & 0x3F));
        b[bn++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        b[bn++] = (char)(0x80 | (cp & 0x3F));
    }
    return mk_str(b, bn);
}

static Value bi_ord(Value *a, int n) {
    const unsigned char *p;
    int len;
    unsigned cp;
    (void)n;
    if (a[0].t != T_STR || a[0].u.s->n == 0) {
        err_set(0, "序号() 要一个非空字符串");
        return mk_null();
    }
    p = (const unsigned char *)a[0].u.s->p;
    len = u8len(p[0]);
    if (len == 1) cp = p[0];
    else if (len == 2) cp = ((unsigned)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    else if (len == 3) cp = ((unsigned)(p[0] & 0x0F) << 12) | ((unsigned)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
    else cp = ((unsigned)(p[0] & 0x07) << 18) | ((unsigned)(p[1] & 0x3F) << 12) |
              ((unsigned)(p[2] & 0x3F) << 6) | (p[3] & 0x3F);
    return mk_num((double)cp);
}

static Value bi_hex(Value *a, int n) {
    char b[64];
    (void)n;
    if (a[0].t != T_NUM) {
        err_set(0, "十六进制() 要的是数字");
        return mk_null();
    }
    snprintf(b, sizeof(b), "0x%llx", (unsigned long long)(long long)a[0].u.n);
    return mk_cstr(b);
}

static Value bi_bin(Value *a, int n) {
    char b[80];
    unsigned long long v;
    int i = 0;
    (void)n;
    if (a[0].t != T_NUM) {
        err_set(0, "二进制() 要的是数字");
        return mk_null();
    }
    v = (unsigned long long)(long long)a[0].u.n;
    if (v == 0) return mk_cstr("0b0");
    {
        char t[70];
        while (v && i < 63) {
            t[i++] = (char)('0' + (v & 1));
            v >>= 1;
        }
        b[0] = '0';
        b[1] = 'b';
        {
            int j;
            for (j = 0; j < i; j++) b[2 + j] = t[i - 1 - j];
            b[2 + i] = 0;
        }
    }
    return mk_cstr(b);
}

static Value bi_keys(Value *a, int n) {
    Value r = mk_list();
    int i;
    (void)n;
    if (a[0].t != T_DICT) {
        err_set(0, "键() 要的是字典，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    for (i = 0; i < a[0].u.d->n; i++) list_push(r.u.l, a[0].u.d->it[i].k);
    return r;
}

static Value bi_values(Value *a, int n) {
    Value r = mk_list();
    int i;
    (void)n;
    if (a[0].t != T_DICT) {
        err_set(0, "值() 要的是字典，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    for (i = 0; i < a[0].u.d->n; i++) list_push(r.u.l, a[0].u.d->it[i].v);
    return r;
}

static Value bi_items(Value *a, int n) {
    Value r = mk_list();
    int i;
    (void)n;
    if (a[0].t != T_DICT && a[0].t != T_LIST) {
        err_set(0, "项() 要的是字典或列表，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    if (a[0].t == T_DICT) {
        for (i = 0; i < a[0].u.d->n; i++) {
            Value p = mk_list();
            list_push(p.u.l, a[0].u.d->it[i].k);
            list_push(p.u.l, a[0].u.d->it[i].v);
            list_push(r.u.l, p);
        }
        return r;
    }
    for (i = 0; i < a[0].u.l->n; i++) {
        Value p = mk_list();
        list_push(p.u.l, mk_num(i));
        list_push(p.u.l, a[0].u.l->it[i]);
        list_push(r.u.l, p);
    }
    return r;
}

static Value bi_get(Value *a, int n) {
    int i;
    (void)n;
    if (a[0].t != T_DICT) {
        err_set(0, "取() 要的是字典，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    i = dict_find(a[0].u.d, a[1]);
    if (i < 0) return n >= 3 ? a[2] : mk_null();
    return a[0].u.d->it[i].v;
}

static Value bi_remove(Value *a, int n) {
    int i;
    (void)n;
    if (a[0].t == T_LIST) {
        for (i = 0; i < a[0].u.l->n; i++) {
            if (val_eq(a[0].u.l->it[i], a[1])) {
                memmove(&a[0].u.l->it[i], &a[0].u.l->it[i + 1],
                        sizeof(Value) * (size_t)(a[0].u.l->n - i - 1));
                a[0].u.l->n = a[0].u.l->n - 1;
                return mk_num(1);
            }
        }
        return mk_num(0);
    }
    if (a[0].t == T_DICT) return mk_num(dict_del(a[0].u.d, a[1]) ? 1 : 0);
    err_set(0, "删() 只能用在列表或字典上，这个是%s", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_insert(Value *a, int n) {
    int k;
    (void)n;
    if (a[0].t != T_LIST) {
        err_set(0, "插入() 的第一个参数必须是列表");
        return mk_null();
    }
    k = (int)a[1].u.n;
    if (k < 0) k = 0;
    if (k > a[0].u.l->n) k = a[0].u.l->n;
    list_push(a[0].u.l, mk_null());
    memmove(&a[0].u.l->it[k + 1], &a[0].u.l->it[k], sizeof(Value) * (size_t)(a[0].u.l->n - k - 1));
    a[0].u.l->it[k] = a[2];
    return a[0];
}

static Value bi_clear(Value *a, int n) {
    (void)n;
    if (a[0].t == T_LIST) {
        a[0].u.l->n = 0;
        return mk_null();
    }
    if (a[0].t == T_DICT) {
        dict_clear(a[0].u.d);
        return mk_null();
    }
    err_set(0, "清() 只能用在列表或字典上，这个是%s", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_copy(Value *a, int n) {
    int i;
    (void)n;
    if (a[0].t == T_LIST) {
        Value r = mk_list();
        for (i = 0; i < a[0].u.l->n; i++) list_push(r.u.l, a[0].u.l->it[i]);
        return r;
    }
    if (a[0].t == T_DICT) {
        Value r = mk_dict();
        for (i = 0; i < a[0].u.d->n; i++)
            dict_set(r.u.d, a[0].u.d->it[i].k, a[0].u.d->it[i].v);
        return r;
    }
    err_set(0, "复制() 只能用在列表或字典上，这个是%s", type_name_cn(a[0]));
    return mk_null();
}

/* 格式("你好，{}", 名字)：把 {} 依次换成参数 */
static Value bi_format(Value *a, int n) {
    Str *s;
    char *b;
    int bn = 0, cap, i = 0, ai = 1;
    if (a[0].t != T_STR) {
        err_set(0, "格式() 的第一个参数要是字符串");
        return mk_null();
    }
    s = a[0].u.s;
    cap = s->n + 64;
    b = xmalloc(cap);
    while (i < s->n) {
        if (s->p[i] == '{' && i + 1 < s->n && s->p[i + 1] == '}' && ai < n) {
            Str *t = to_text(a[ai], 0);
            if (bn + t->n + 1 > cap) {
                while (cap < bn + t->n + 1) cap = cap * 2;
                b = xrealloc(b, cap);
            }
            memcpy(b + bn, t->p, (size_t)t->n);
            bn += t->n;
            ai++;
            i += 2;
            continue;
        }
        if (bn + 2 > cap) {
            cap = cap * 2;
            b = xrealloc(b, cap);
        }
        b[bn++] = s->p[i++];
    }
    b[bn] = 0;
    return mk_str(b, bn);
}

/* ---------------- 文件 ---------------- */

/* 路径是 UTF-8，Windows 下要转成宽字符才能打开中文名文件 */
static FILE *blf_open(const char *path, const char *mode) {
#ifdef _WIN32
    wchar_t wp[1024], wm[16];
    if (MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, 1024) <= 0) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, mode, -1, wm, 16);
    return _wfopen(wp, wm);
#else
    return fopen(path, mode);
#endif
}

/* 整个文件读进来，顺便把 CRLF 压成 LF，返回堆上的字符串 */
static char *read_all(const char *path, int *outn) {
    FILE *f = blf_open(path, "rb");
    long sz;
    char *buf;
    int n, i, j;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return NULL; }
    buf = xmalloc((size_t)sz + 1);
    n = (int)fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (n < 0) n = 0;
    buf[n] = 0;
    for (i = 0, j = 0; i < n; i++) {
        if (buf[i] == '\r' && i + 1 < n && buf[i + 1] == '\n') continue;
        buf[j++] = buf[i];
    }
    buf[j] = 0;
    *outn = j;
    return buf;
}

static int arg_path(Value *a, int i, const char *who, const char **out) {
    if (a[i].t != T_STR) {
        err_set(g_ln_now, "%s的第一个参数要是路径（字符串），这个是%s", who, type_name_cn(a[i]));
        return 0;
    }
    *out = a[i].u.s->p;
    return 1;
}

static Value bi_readfile(Value *a, int n) {
    const char *p;
    char *b;
    int len = 0;
    (void)n;
    if (!arg_path(a, 0, "读文件() ", &p)) return mk_null();
    b = read_all(p, &len);
    if (!b) {
        err_set(g_ln_now, "打不开文件 %s（不存在，或者没有权限）", p);
        return mk_null();
    }
    return mk_str(b, len);
}

static Value write_bytes(const char *path, const char *data, int len, const char *mode, const char *who) {
    FILE *f = blf_open(path, mode);
    int w;
    if (!f) {
        err_set(g_ln_now, "%s打不开文件 %s（目录不存在，或者没权限）", who, path);
        return mk_null();
    }
    w = (int)fwrite(data, 1, (size_t)len, f);
    fclose(f);
    if (w != len) {
        err_set(g_ln_now, "%s只写进去 %d 个字节，本来要写 %d 个（磁盘满了？）", who, w, len);
        return mk_null();
    }
    return mk_num(len);
}

static Value bi_writefile(Value *a, int n) {
    const char *p;
    Str *t;
    (void)n;
    if (!arg_path(a, 0, "写文件() ", &p)) return mk_null();
    t = to_text(a[1], 0);
    return write_bytes(p, t->p, t->n, "wb", "写文件() ");
}

static Value bi_appendfile(Value *a, int n) {
    const char *p;
    Str *t;
    (void)n;
    if (!arg_path(a, 0, "追加文件() ", &p)) return mk_null();
    t = to_text(a[1], 0);
    return write_bytes(p, t->p, t->n, "ab", "追加文件() ");
}

/* 按行读，返回列表；末尾的空行不算一行 */
static Value bi_readlines(Value *a, int n) {
    const char *p;
    char *b;
    int len = 0, i, st = 0;
    Value r;
    (void)n;
    if (!arg_path(a, 0, "读行() ", &p)) return mk_null();
    b = read_all(p, &len);
    if (!b) {
        err_set(g_ln_now, "打不开文件 %s（不存在，或者没有权限）", p);
        return mk_null();
    }
    r = mk_list();
    for (i = 0; i <= len; i++) {
        if (i == len || b[i] == '\n') {
            if (i > st || i < len) list_push(r.u.l, mk_str(b + st, i - st));
            st = i + 1;
        }
    }
    return r;
}

/* 把一个列表按行写出去，每项后面补换行 */
static Value bi_writelines(Value *a, int n) {
    const char *p;
    FILE *f;
    int i;
    (void)n;
    if (!arg_path(a, 0, "写行() ", &p)) return mk_null();
    f = blf_open(p, "wb");
    if (!f) {
        err_set(g_ln_now, "写行() 打不开文件 %s", p);
        return mk_null();
    }
    if (a[1].t == T_LIST) {
        for (i = 0; i < a[1].u.l->n; i++) {
            Str *t = to_text(a[1].u.l->it[i], 0);
            fwrite(t->p, 1, (size_t)t->n, f);
            fputc('\n', f);
        }
        fclose(f);
        return mk_num(a[1].u.l->n);
    }
    {
        Str *t = to_text(a[1], 0);
        fwrite(t->p, 1, (size_t)t->n, f);
        fputc('\n', f);
    }
    fclose(f);
    return mk_num(1);
}

static Value bi_exists(Value *a, int n) {
    const char *p;
    (void)n;
    if (!arg_path(a, 0, "存在() ", &p)) return mk_null();
#ifdef _WIN32
    {
        wchar_t wp[1024];
        DWORD at;
        if (MultiByteToWideChar(CP_UTF8, 0, p, -1, wp, 1024) <= 0) return mk_num(0);
        at = GetFileAttributesW(wp);
        return mk_num(at != INVALID_FILE_ATTRIBUTES ? 1 : 0);
    }
#else
    return mk_num(access(p, 0) == 0 ? 1 : 0);
#endif
}

static Value bi_filedel(Value *a, int n) {
    const char *p;
    (void)n;
    if (!arg_path(a, 0, "删除文件() ", &p)) return mk_null();
#ifdef _WIN32
    {
        wchar_t wp[1024];
        if (MultiByteToWideChar(CP_UTF8, 0, p, -1, wp, 1024) <= 0) return mk_num(0);
        return mk_num(_wremove(wp) == 0 ? 1 : 0);
    }
#else
    return mk_num(remove(p) == 0 ? 1 : 0);
#endif
}

static Value bi_filesize(Value *a, int n) {
    const char *p;
    (void)n;
    if (!arg_path(a, 0, "大小() ", &p)) return mk_null();
#ifdef _WIN32
    {
        wchar_t wp[1024];
        WIN32_FILE_ATTRIBUTE_DATA d;
        if (MultiByteToWideChar(CP_UTF8, 0, p, -1, wp, 1024) <= 0) return mk_num(-1);
        if (!GetFileAttributesExW(wp, GetFileExInfoStandard, &d)) return mk_num(-1);
        return mk_num((double)((unsigned long long)d.nFileSizeHigh << 32 | d.nFileSizeLow));
    }
#else
    {
        struct stat st;
        if (stat(p, &st) != 0) return mk_num(-1);
        return mk_num((double)st.st_size);
    }
#endif
}

static Value bi_listdir(Value *a, int n) {
    const char *p;
    Value r = mk_list();
    (void)n;
    if (a[0].t != T_STR && a[0].t != T_NULL) {
        err_set(g_ln_now, "目录() 的参数要是路径（字符串）");
        return mk_null();
    }
    p = (a[0].t == T_STR) ? a[0].u.s->p : ".";
#ifdef _WIN32
    {
        wchar_t wp[1024], pat[1100];
        WIN32_FIND_DATAW fd;
        HANDLE h;
        if (MultiByteToWideChar(CP_UTF8, 0, p, -1, wp, 1024) <= 0) return r;
        wcscpy(pat, wp);
        if (wcslen(pat) && pat[wcslen(pat) - 1] != L'\\' && pat[wcslen(pat) - 1] != L'/')
            wcscat(pat, L"\\");
        wcscat(pat, L"*");
        h = FindFirstFileW(pat, &fd);
        if (h == INVALID_HANDLE_VALUE) {
            err_set(g_ln_now, "打不开目录 %s", p);
            return mk_null();
        }
        do {
            char u8[1024];
            int k;
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            k = WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, u8, 1024, NULL, NULL);
            if (k > 0) list_push(r.u.l, mk_str(u8, k - 1));
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
#else
    {
        DIR *d = opendir(p);
        struct dirent *de;
        if (!d) {
            err_set(g_ln_now, "打不开目录 %s", p);
            return mk_null();
        }
        while ((de = readdir(d))) {
            if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
            list_push(r.u.l, mk_str(de->d_name, (int)strlen(de->d_name)));
        }
        closedir(d);
    }
#endif
    return r;
}

static Value bi_mkdir(Value *a, int n) {
    const char *p;
    (void)n;
    if (!arg_path(a, 0, "建目录() ", &p)) return mk_null();
#ifdef _WIN32
    {
        wchar_t wp[1024];
        if (MultiByteToWideChar(CP_UTF8, 0, p, -1, wp, 1024) <= 0) return mk_num(0);
        if (_wmkdir(wp) == 0) return mk_num(1);
        {
            DWORD at = GetFileAttributesW(wp);
            return mk_num(at != INVALID_FILE_ATTRIBUTES ? 1 : 0);   /* 已经有了也算成功 */
        }
    }
#else
    if (mkdir(p, 0777) == 0) return mk_num(1);
    return mk_num(1);
#endif
}

static Value bi_cwd(Value *a, int n) {
    (void)a;
    (void)n;
#ifdef _WIN32
    {
        wchar_t wd[1024];
        char u8[4096];
        int k;
        if (!_wgetcwd(wd, 1024)) return mk_str(".", 1);
        k = WideCharToMultiByte(CP_UTF8, 0, wd, -1, u8, 4096, NULL, NULL);
        return mk_str(u8, k > 0 ? k - 1 : 1);
    }
#else
    {
        char b[4096];
        if (!getcwd(b, sizeof b)) return mk_str(".", 1);
        return mk_str(b, (int)strlen(b));
    }
#endif
}

/* 抛("文件格式不对")：主动扔一个异常出去，能被 捕获 接住 */
static Value bi_throw(Value *a, int n) {
    Str *t;
    if (n < 1) {
        err_set(g_ln_now, "抛() 要给它一句话，说明出了什么事");
        return mk_null();
    }
    t = to_text(a[0], 0);
    err_set(g_ln_now, "%s", t->p);
    return mk_null();
}

static Native NATS[] = {
    {"印", bi_print, 0, -1},        {"print", bi_print, 0, -1},
    {"读", bi_input, 0, 1},         {"input", bi_input, 0, 1},
    {"长", bi_len, 1, 1},           {"len", bi_len, 1, 1},
    {"范围", bi_range, 1, 3},       {"range", bi_range, 1, 3},
    {"追加", bi_push, 2, -1},       {"push", bi_push, 2, -1},
    {"append", bi_push, 2, -1},
    {"弹出", bi_pop, 1, 2},         {"pop", bi_pop, 1, 2},
    {"数", bi_num, 1, 1},           {"num", bi_num, 1, 1},
    {"字", bi_str, 1, 1},           {"str", bi_str, 1, 1},
    {"字符串", bi_str, 1, 1},
    {"类型", bi_type, 1, 1},        {"type", bi_type, 1, 1},
    {"绝对值", bi_abs, 1, 1},       {"abs", bi_abs, 1, 1},
    {"最小", bi_min, 1, -1},        {"min", bi_min, 1, -1},
    {"最大", bi_max, 1, -1},        {"max", bi_max, 1, -1},
    {"求和", bi_sum, 1, 2},         {"sum", bi_sum, 1, 2},
    {"排序", bi_sorted, 1, 2},      {"sorted", bi_sorted, 1, 2},
    {"倒序", bi_reversed, 1, 1},    {"reversed", bi_reversed, 1, 1},
    {"合并", bi_join, 2, 2},        {"join", bi_join, 2, 2},
    {"切分", bi_split, 1, 2},       {"split", bi_split, 1, 2},
    {"替换", bi_replace, 3, 3},     {"replace", bi_replace, 3, 3},
    {"查找", bi_find, 2, 2},        {"find", bi_find, 2, 2},
    {"去空", bi_strip, 1, 1},       {"strip", bi_strip, 1, 1},
    {"大写", bi_upper, 1, 1},       {"upper", bi_upper, 1, 1},
    {"小写", bi_lower, 1, 1},       {"lower", bi_lower, 1, 1},
    {"开头", bi_startswith, 2, 2},  {"startswith", bi_startswith, 2, 2},
    {"结尾", bi_endswith, 2, 2},    {"endswith", bi_endswith, 2, 2},
    {"整数", bi_int, 1, 1},         {"int", bi_int, 1, 1},
    {"小数", bi_float, 1, 1},       {"float", bi_float, 1, 1},
    {"四舍五入", bi_round, 1, 2},   {"round", bi_round, 1, 2},
    {"根号", bi_sqrt, 1, 1},        {"sqrt", bi_sqrt, 1, 1},
    {"幂", bi_pow, 2, 2},           {"pow", bi_pow, 2, 2},
    {"随机", bi_rand, 0, 0},        {"random", bi_rand, 0, 0},
    {"随机整数", bi_randint, 2, 2}, {"randint", bi_randint, 2, 2},
    {"时间", bi_time, 0, 0},        {"time", bi_time, 0, 0},
    {"现在", bi_now, 0, 0},         {"now", bi_now, 0, 0},
    {"枚举", bi_enumerate, 1, 1},   {"enumerate", bi_enumerate, 1, 1},
    {"拉链", bi_zip, 2, 2},         {"zip", bi_zip, 2, 2},
    {"任一", bi_any, 1, 1},         {"any", bi_any, 1, 1},
    {"全部", bi_all, 1, 1},         {"all", bi_all, 1, 1},
    {"字符", bi_chr, 1, 1},         {"chr", bi_chr, 1, 1},
    {"序号", bi_ord, 1, 1},         {"ord", bi_ord, 1, 1},
    {"十六进制", bi_hex, 1, 1},     {"hex", bi_hex, 1, 1},
    {"二进制", bi_bin, 1, 1},       {"bin", bi_bin, 1, 1},
    {"键", bi_keys, 1, 1},          {"keys", bi_keys, 1, 1},
    {"值", bi_values, 1, 1},        {"values", bi_values, 1, 1},
    {"项", bi_items, 1, 1},         {"items", bi_items, 1, 1},
    {"取", bi_get, 2, 3},           {"get", bi_get, 2, 3},
    {"删", bi_remove, 2, 2},        {"remove", bi_remove, 2, 2},
    {"插入", bi_insert, 3, 3},      {"insert", bi_insert, 3, 3},
    {"清", bi_clear, 1, 1},         {"clear", bi_clear, 1, 1},
    {"复制", bi_copy, 1, 1},        {"copy", bi_copy, 1, 1},
    {"格式", bi_format, 1, -1},     {"format", bi_format, 1, -1},
    {"读文件", bi_readfile, 1, 1},   {"readfile", bi_readfile, 1, 1},
    {"写文件", bi_writefile, 2, 2},  {"writefile", bi_writefile, 2, 2},
    {"追加文件", bi_appendfile, 2, 2}, {"appendfile", bi_appendfile, 2, 2},
    {"读行", bi_readlines, 1, 1},    {"readlines", bi_readlines, 1, 1},
    {"写行", bi_writelines, 2, 2},   {"writelines", bi_writelines, 2, 2},
    {"存在", bi_exists, 1, 1},       {"exists", bi_exists, 1, 1},
    {"删除文件", bi_filedel, 1, 1},  {"deletefile", bi_filedel, 1, 1},
    {"大小", bi_filesize, 1, 1},     {"filesize", bi_filesize, 1, 1},
    {"目录", bi_listdir, 1, 1},      {"listdir", bi_listdir, 1, 1},
    {"建目录", bi_mkdir, 1, 1},      {"mkdir", bi_mkdir, 1, 1},
    {"当前目录", bi_cwd, 0, 0},      {"getcwd", bi_cwd, 0, 0},
    {"抛", bi_throw, 1, 1},          {"throw", bi_throw, 1, 1},
    {"raise", bi_throw, 1, 1},
    {NULL, NULL, 0, 0}
};

static Native *native_find(const char *nm) {
    int i;
    for (i = 0; NATS[i].name; i++)
        if (strcmp(NATS[i].name, nm) == 0) return &NATS[i];
    return NULL;
}

Env *bl_global(void) {
    Env *e = env_new(NULL);
    int i;
    srand((unsigned)time(NULL));
    for (i = 0; NATS[i].name; i++)
        env_def(e, NATS[i].name, mk_native(&NATS[i]));
    G = e;
    return e;
}

/* ---------------- 执行 ---------------- */

static Status exec(Node *s, Env *e, Value *out);
static Value eval(Node *n, Env *e);

static Status exec_block(Node *b, Env *e, Value *out) {
    int i;
    for (i = 0; i < b->n; i++) {
        Status st = exec(b->v[i], e, out);
        if (st != S_OK) return st;
    }
    return S_OK;
}

/* 成员判断：列表看有没有这一项，字符串看有没有这段，字典看有没有这个键 */
static int contains(Value o, Value x) {
    int i;
    if (o.t == T_LIST) {
        for (i = 0; i < o.u.l->n; i++)
            if (val_eq(o.u.l->it[i], x)) return 1;
        return 0;
    }
    if (o.t == T_STR) {
        if (x.t != T_STR) return 0;
        if (x.u.s->n == 0) return 1;
        for (i = 0; i + x.u.s->n <= o.u.s->n; i++)
            if (memcmp(o.u.s->p + i, x.u.s->p, (size_t)x.u.s->n) == 0) return 1;
        return 0;
    }
    if (o.t == T_DICT) return dict_find(o.u.d, x) >= 0;
    return 0;
}

static Value eval_bin(Node *n, Env *e) {
    int op = n->op;
    Value a, b;

    /* 与、或：短路 */
    if (op == OP_AND) {
        a = eval(n->a, e);
        if (g_err) return mk_null();
        if (!truth(a)) return a;
        return eval(n->b, e);
    }
    if (op == OP_OR) {
        a = eval(n->a, e);
        if (g_err) return mk_null();
        if (truth(a)) return a;
        return eval(n->b, e);
    }

    a = eval(n->a, e);
    if (g_err) return mk_null();
    b = eval(n->b, e);
    if (g_err) return mk_null();

    switch (op) {
    case OP_ADD:
        if (a.t == T_NUM && b.t == T_NUM) return mk_num(a.u.n + b.u.n);
        if (a.t == T_LIST && b.t == T_LIST) {
            Value r = mk_list();
            int i;
            for (i = 0; i < a.u.l->n; i++) list_push(r.u.l, a.u.l->it[i]);
            for (i = 0; i < b.u.l->n; i++) list_push(r.u.l, b.u.l->it[i]);
            return r;
        }
        if (a.t == T_DICT && b.t == T_DICT) {
            Value r = mk_dict();
            int i;
            for (i = 0; i < a.u.d->n; i++) dict_set(r.u.d, a.u.d->it[i].k, a.u.d->it[i].v);
            for (i = 0; i < b.u.d->n; i++) dict_set(r.u.d, b.u.d->it[i].k, b.u.d->it[i].v);
            return r;
        }
        if (a.t == T_STR || b.t == T_STR) {
            Str *x = to_text(a, 0);
            Str *y = to_text(b, 0);
            char *p = xmalloc(x->n + y->n + 1);
            memcpy(p, x->p, x->n);
            memcpy(p + x->n, y->p, y->n);
            p[x->n + y->n] = 0;
            return mk_str(p, x->n + y->n);
        }
        err_set(n->ln, "%s和%s不能相加", type_name_cn(a), type_name_cn(b));
        return mk_null();

    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
    case OP_MOD:
    case OP_POW:
        if (a.t != T_NUM || b.t != T_NUM) {
            err_set(n->ln, "这个运算两边都得是数字，现在左边是%s，右边是%s",
                    type_name_cn(a), type_name_cn(b));
            return mk_null();
        }
        if (op == OP_SUB) return mk_num(a.u.n - b.u.n);
        if (op == OP_MUL) return mk_num(a.u.n * b.u.n);
        if (op == OP_POW) return mk_num(pow(a.u.n, b.u.n));
        if (b.u.n == 0) {
            err_set(n->ln, "除数不能是 0");
            return mk_null();
        }
        if (op == OP_DIV) return mk_num(a.u.n / b.u.n);
        return mk_num(fmod(a.u.n, b.u.n));

    case OP_EQ:
        return mk_num(val_eq(a, b) ? 1 : 0);
    case OP_NE:
        return mk_num(val_eq(a, b) ? 0 : 1);

    case OP_IN:
        return mk_num(contains(b, a) ? 1 : 0);

    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE: {
        int c, ok = 0;
        if (a.t == T_NUM && b.t == T_NUM) {
            if (a.u.n < b.u.n) c = -1;
            else if (a.u.n > b.u.n) c = 1;
            else c = 0;
            ok = 1;
        } else if (a.t == T_STR && b.t == T_STR) {
            c = str_cmp(a.u.s, b.u.s);
            ok = 1;
        }
        if (!ok) {
            err_set(n->ln, "%s和%s不能比大小", type_name_cn(a), type_name_cn(b));
            return mk_null();
        }
        if (op == OP_LT) return mk_num(c < 0 ? 1 : 0);
        if (op == OP_LE) return mk_num(c <= 0 ? 1 : 0);
        if (op == OP_GT) return mk_num(c > 0 ? 1 : 0);
        return mk_num(c >= 0 ? 1 : 0);
    }
    }
    err_set(n->ln, "内部错误：不认识的运算符");
    return mk_null();
}

static Value call_value(Value f, Value *args, int na, int ln) {
    g_ln_now = ln;
    if (f.t == T_NATIVE) {
        Native *nt = f.u.nat;
        if (na < nt->min || (nt->max >= 0 && na > nt->max)) {
            err_set(ln, "内置函数 %s 的参数个数不对：给了 %d 个", nt->name, na);
            return mk_null();
        }
        return nt->fn(args, na);
    }
    if (f.t == T_FUNC) {
        Func *fn = f.u.f;
        Env *e2;
        Value r = mk_null();
        Status st;
        int i;
        if (na < fn->nr || na > fn->np) {
            if (fn->nr == fn->np)
                err_set(ln, "函数 %s 要 %d 个参数，给了 %d 个", fn->name, fn->np, na);
            else
                err_set(ln, "函数 %s 要 %d 到 %d 个参数，给了 %d 个",
                        fn->name, fn->nr, fn->np, na);
            return mk_null();
        }
        if (depth >= 400) {
            err_set(ln, "递归太深了，可能是没有退出条件的死递归");
            return mk_null();
        }
        e2 = env_new(fn->env);
        for (i = 0; i < na; i++) env_def(e2, fn->ps[i], args[i]);
        /* 没给的那几个用默认值补上 */
        for (; i < fn->np; i++) {
            Value dv = mk_null();
            if (fn->ds[i]) {
                dv = eval(fn->ds[i], fn->env);
                if (g_err) return mk_null();
            }
            env_def(e2, fn->ps[i], dv);
        }
        depth = depth + 1;
        st = exec_block(fn->body, e2, &r);
        depth = depth - 1;
        if (st == S_ERR) return mk_null();
        if (st == S_BRK) {
            err_set(ln, "break 跑到函数外面去了");
            return mk_null();
        }
        if (st == S_CNT) {
            err_set(ln, "continue 跑到函数外面去了");
            return mk_null();
        }
        if (st == S_RET) return r;
        return mk_null();
    }
    err_set(ln, "%s不是函数，不能调用", type_name_cn(f));
    return mk_null();
}

/* 切片：a[起:止]，负数从后面数，越界就夹到边上 */
static Value do_slice(Node *n, Env *e) {
    Value o = eval(n->a, e);
    Value vs, ve;
    int cnt = 0;
    int s = 0, t = 0;
    if (g_err) return mk_null();
    if (o.t != T_LIST && o.t != T_STR) {
        err_set(n->ln, "%s不能切片", type_name_cn(o));
        return mk_null();
    }
    cnt = (o.t == T_LIST) ? o.u.l->n : u8count(o.u.s->p, o.u.s->n);
    if (n->b) {
        vs = eval(n->b, e);
        if (g_err) return mk_null();
        if (!is_int(vs)) {
            err_set(n->ln, "切片的起点必须是整数");
            return mk_null();
        }
        s = (int)vs.u.n;
        if (s < 0) s = s + cnt;
        if (s < 0) s = 0;
        if (s > cnt) s = cnt;
    }
    t = cnt;
    if (n->c) {
        ve = eval(n->c, e);
        if (g_err) return mk_null();
        if (!is_int(ve)) {
            err_set(n->ln, "切片的终点必须是整数");
            return mk_null();
        }
        t = (int)ve.u.n;
        if (t < 0) t = t + cnt;
        if (t < 0) t = 0;
        if (t > cnt) t = cnt;
    }
    if (t < s) t = s;
    if (o.t == T_LIST) {
        Value r = mk_list();
        int i;
        for (i = s; i < t; i++) list_push(r.u.l, o.u.l->it[i]);
        return r;
    }
    {
        int o1 = u8off(o.u.s->p, o.u.s->n, s);
        int o2 = u8off(o.u.s->p, o.u.s->n, t);
        return mk_str(o.u.s->p + o1, o2 - o1);
    }
}

static Value eval(Node *n, Env *e) {
    if (g_err || !n) return mk_null();

    switch (n->k) {
    case N_NUM:
        return mk_num(n->num);
    case N_STR:
        return mk_cstr(n->name);
    case N_NULL:
        return mk_null();

    case N_VAR:
        {
            Value v;
            if (!env_get(e, n->name, &v)) {
                err_set(n->ln, "变量 %s 还没定义，先用 let 定义", n->name);
                return mk_null();
            }
            return v;
        }

    case N_LIST:
        {
            Value r = mk_list();
            int i;
            for (i = 0; i < n->n; i++) {
                Value v = eval(n->v[i], e);
                if (g_err) return mk_null();
                list_push(r.u.l, v);
            }
            return r;
        }

    case N_DICT:
        {
            Value r = mk_dict();
            int i;
            for (i = 0; i + 1 < n->n; i += 2) {
                Value k = eval(n->v[i], e);
                Value v;
                if (g_err) return mk_null();
                if (k.t != T_STR && k.t != T_NUM) {
                    err_set(n->v[i]->ln, "字典的键只能是字符串或数字，这个是%s", type_name_cn(k));
                    return mk_null();
                }
                v = eval(n->v[i + 1], e);
                if (g_err) return mk_null();
                dict_set(r.u.d, k, v);
            }
            return r;
        }

    case N_UN:
        {
            Value v = eval(n->a, e);
            if (g_err) return mk_null();
            if (n->op == OP_NOT) return mk_num(truth(v) ? 0 : 1);
            if (v.t != T_NUM) {
                err_set(n->ln, "负号只能用在数字上，这个是%s", type_name_cn(v));
                return mk_null();
            }
            return mk_num(-v.u.n);
        }

    case N_BIN:
        return eval_bin(n, e);

    case N_SLICE:
        return do_slice(n, e);

    case N_INDEX:
        {
            Value o = eval(n->a, e);
            Value i;
            if (g_err) return mk_null();
            i = eval(n->b, e);
            if (g_err) return mk_null();
            if (o.t == T_DICT) {
                int k = dict_find(o.u.d, i);
                if (k < 0) {
                    Str *s = to_text(i, 0);
                    err_set(n->ln, "字典里没有键 %s", s->p);
                    return mk_null();
                }
                return o.u.d->it[k].v;
            }
            if (o.t != T_LIST && o.t != T_STR) {
                err_set(n->ln, "%s不能用下标取值", type_name_cn(o));
                return mk_null();
            }
            if (i.t != T_NUM) {
                err_set(n->ln, "下标必须是数字，这个是%s", type_name_cn(i));
                return mk_null();
            }
            if (i.u.n != floor(i.u.n)) {
                err_set(n->ln, "下标必须是整数");
                return mk_null();
            }
            if (o.t == T_LIST) {
                int len = o.u.l->n;
                int k = (int)i.u.n;
                if (k < 0) k = k + len;
                if (k < 0 || k >= len) {
                    err_set(n->ln, "下标 %d 越界了，这个列表只有 %d 项", (int)i.u.n, len);
                    return mk_null();
                }
                return o.u.l->it[k];
            } else {
                int cnt = u8count(o.u.s->p, o.u.s->n);
                int k = (int)i.u.n;
                int off, off2;
                if (k < 0) k = k + cnt;
                if (k < 0 || k >= cnt) {
                    err_set(n->ln, "下标 %d 越界了，这个字符串只有 %d 个字", (int)i.u.n, cnt);
                    return mk_null();
                }
                off = u8off(o.u.s->p, o.u.s->n, k);
                off2 = u8off(o.u.s->p, o.u.s->n, k + 1);
                return mk_str(o.u.s->p + off, off2 - off);
            }
        }

    case N_CALL:
        {
            Value f = eval(n->a, e);
            Value *args;
            Value r;
            int i;
            if (g_err) return mk_null();
            args = xmalloc(sizeof(Value) * (n->n ? n->n : 1));
            for (i = 0; i < n->n; i++) {
                args[i] = eval(n->v[i], e);
                if (g_err) return mk_null();
            }
            r = call_value(f, args, n->n, n->ln);
            free(args);
            return r;
        }

    case N_METHOD:
        {
            /* 方法调用：接收者当第一个参数，交给同名内置函数 */
            Value recv = eval(n->a, e);
            Value *args;
            Value r;
            Native *nt;
            int i;
            if (g_err) return mk_null();
            nt = native_find(n->name);
            if (!nt) {
                err_set(n->ln, "没有叫 %s 的方法（0.2 的方法都是内置函数改个写法）", n->name);
                return mk_null();
            }
            args = xmalloc(sizeof(Value) * (size_t)(n->n + 1));
            args[0] = recv;
            for (i = 0; i < n->n; i++) {
                args[i + 1] = eval(n->v[i], e);
                if (g_err) return mk_null();
            }
            r = call_value(mk_native(nt), args, n->n + 1, n->ln);
            free(args);
            return r;
        }

    default:
        err_set(n->ln, "内部错误：这个表达式跑不了");
        return mk_null();
    }
}

static Status exec(Node *s, Env *e, Value *out) {
    if (g_err) return S_ERR;

    switch (s->k) {
    case N_LET:
        {
            Value v = eval(s->a, e);
            if (g_err) return S_ERR;
            env_def(e, s->name, v);
            return S_OK;
        }

    case N_SET:
        {
            Value v = eval(s->a, e);
            if (g_err) return S_ERR;
            if (!env_set(e, s->name, v)) {
                err_set(s->ln, "变量 %s 还没定义，先用 let 定义", s->name);
                return S_ERR;
            }
            return S_OK;
        }

    case N_EXPR:
        eval(s->a, e);
        return g_err ? S_ERR : S_OK;

    case N_IF:
        {
            Value c = eval(s->a, e);
            if (g_err) return S_ERR;
            if (truth(c)) return exec_block(s->b, e, out);
            if (s->c) {
                if (s->c->k == N_BLOCK) return exec_block(s->c, e, out);
                return exec(s->c, e, out);
            }
            return S_OK;
        }

    case N_WHILE:
        for (;;) {
            Value c = eval(s->a, e);
            Status st;
            if (g_err) return S_ERR;
            if (!truth(c)) break;
            st = exec_block(s->b, e, out);
            if (st == S_BRK) break;
            if (st == S_CNT) continue;
            if (st != S_OK) return st;
        }
        return S_OK;

    case N_FOR:
        {
            Value seq = eval(s->a, e);
            int i, cnt;
            if (g_err) return S_ERR;
            if (seq.t != T_LIST && seq.t != T_STR && seq.t != T_DICT) {
                err_set(s->ln, "for 只能遍历列表、字符串、字典，这个是%s", type_name_cn(seq));
                return S_ERR;
            }
            cnt = (seq.t == T_LIST) ? seq.u.l->n
                : (seq.t == T_DICT) ? seq.u.d->n
                : u8count(seq.u.s->p, seq.u.s->n);
            for (i = 0; i < cnt; i++) {
                Value one, two;
                Status st;
                if (seq.t == T_LIST) {
                    one = seq.u.l->it[i];
                    two = mk_num(i);
                } else if (seq.t == T_DICT) {
                    one = seq.u.d->it[i].k;
                    two = seq.u.d->it[i].v;
                } else {
                    int o1 = u8off(seq.u.s->p, seq.u.s->n, i);
                    int o2 = u8off(seq.u.s->p, seq.u.s->n, i + 1);
                    one = mk_str(seq.u.s->p + o1, o2 - o1);
                    two = mk_num(i);
                }
                if (s->name2) {
                    /* 双变量：字典是 键/值，列表是 序号/元素，字符串是 序号/字 */
                    if (seq.t == T_LIST) {
                        env_def(e, s->name, mk_num(i));
                        env_def(e, s->name2, one);
                    } else {
                        env_def(e, s->name, one);
                        env_def(e, s->name2, two);
                    }
                } else {
                    env_def(e, s->name, one);
                }
                st = exec_block(s->b, e, out);
                if (st == S_BRK) break;
                if (st == S_CNT) continue;
                if (st != S_OK) return st;
            }
            return S_OK;
        }

    case N_FUNC:
        {
            Func *f = xmalloc(sizeof(Func));
            int i, nr = 0;
            f->name = s->name;
            f->np = s->n;
            f->ps = xmalloc(sizeof(char *) * (s->n ? s->n : 1));
            f->ds = xmalloc(sizeof(Node *) * (s->n ? s->n : 1));
            for (i = 0; i < s->n; i++) {
                f->ps[i] = s->v[i]->name;
                f->ds[i] = s->v[i]->a;
                if (!s->v[i]->a) nr = i + 1;
            }
            f->nr = nr;
            f->body = s->b;
            f->env = e;
            env_def(e, s->name, mk_func(f));
            return S_OK;
        }

    case N_RETURN:
        if (s->a) {
            *out = eval(s->a, e);
            if (g_err) return S_ERR;
        } else {
            *out = mk_null();
        }
        return S_RET;

    case N_BREAK:
        return S_BRK;
    case N_CONTINUE:
        return S_CNT;

    case N_SETIDX:
        {
            Value o = eval(s->a, e);
            Value i;
            Value v;
            if (g_err) return S_ERR;
            i = eval(s->b, e);
            if (g_err) return S_ERR;
            v = eval(s->c, e);
            if (g_err) return S_ERR;
            if (o.t == T_DICT) {
                if (i.t != T_STR && i.t != T_NUM) {
                    err_set(s->ln, "字典的键只能是字符串或数字，这个是%s", type_name_cn(i));
                    return S_ERR;
                }
                dict_set(o.u.d, i, v);
                return S_OK;
            }
            if (o.t != T_LIST) {
                err_set(s->ln, "%s不能用下标赋值", type_name_cn(o));
                return S_ERR;
            }
            if (i.t != T_NUM || i.u.n != floor(i.u.n)) {
                err_set(s->ln, "下标必须是整数");
                return S_ERR;
            }
            {
                int len = o.u.l->n;
                int k = (int)i.u.n;
                if (k < 0) k = k + len;
                if (k < 0 || k >= len) {
                    err_set(s->ln, "下标 %d 越界了，这个列表只有 %d 项", (int)i.u.n, len);
                    return S_ERR;
                }
                o.u.l->it[k] = v;
            }
            return S_OK;
        }

    case N_TRY:
        {
            Status st;
            int failed = 0;
            char keep[520];
            Value dummy = mk_null();
            keep[0] = 0;
            g_err = 0;
            g_msg[0] = 0;
            st = exec_block(s->a, e, out);
            if (st == S_ERR || g_err) {
                failed = 1;
                snprintf(keep, sizeof keep, "%s", g_msg);
                g_err = 0;
                g_msg[0] = 0;
                st = S_OK;
            }
            if (failed && s->name) {
                /* 捕获：异常文字塞进变量，行号前缀去掉，只留大白话 */
                const char *plain = keep;
                const char *p = strstr(keep, "行：");
                if (p) plain = p + strlen("行：");
                env_def(e, s->name, mk_str(plain, (int)strlen(plain)));
                st = exec_block(s->b, e, out);
            }
            if (s->c) {
                Status f = exec_block(s->c, e, &dummy);
                if (st == S_OK) st = f;
            }
            if (failed && !s->name && st == S_OK) {
                /* 只有 最后 没有 捕获：跑完继续往外抛 */
                g_err = 1;
                snprintf(g_msg, sizeof g_msg, "%s", keep);
                return S_ERR;
            }
            return st;
        }

    case N_BLOCK:
        return exec_block(s, e, out);

    default:
        err_set(s->ln, "内部错误：这条语句跑不了");
        return S_ERR;
    }
}

/* ---------------- 跑一段源码 ---------------- */

int bl_run(const char *src, Env *e, int echo) {
    Tok *ts;
    int nt = 0;
    Node *p;
    Value v;
    Status st;

    g_err = 0;
    depth = 0;

    ts = tokens(src, &nt);
    if (g_err) return 1;

    p = parse_program(ts, nt);
    if (g_err || !p) return 1;

    /* 交互模式里，单独一句表达式直接把值打出来 */
    if (echo && p->n == 1 && p->v[0]->k == N_EXPR) {
        v = eval(p->v[0]->a, e);
        if (g_err) return 1;
        print_value(stdout, v, 0);
        printf("\n");
        return 0;
    }

    v = mk_null();
    st = exec_block(p, e, &v);
    if (st == S_RET) { err_set(0, "return 只能写在函数里面"); return 1; }
    if (st == S_BRK) { err_set(0, "break 只能写在循环里面"); return 1; }
    if (st == S_CNT) { err_set(0, "continue 只能写在循环里面"); return 1; }
    if (st == S_ERR || g_err) return 1;
    return 0;
}
