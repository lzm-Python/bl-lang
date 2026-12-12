/* B.L. 解释器
 * 拿着语法树直接跑：语句一条条执行，表达式边算边出值
 * 控制流用返回值状态表示：正常、return、break、continue、出错
 */

#include "bl.h"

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

/* ---------------- UTF-8 小工具 ---------------- */

static int u8len(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

/* 一共几个字符 */
static int u8count(const char *p, int n) {
    int i = 0, c = 0;
    while (i < n) {
        int k = u8len((unsigned char)p[i]);
        i += k;
        c++;
    }
    return c;
}

/* 第 ci 个字符的字节位置 */
static int u8off(const char *p, int n, int ci) {
    int i = 0, c = 0;
    while (i < n && c < ci) {
        i += u8len((unsigned char)p[i]);
        c++;
    }
    return i;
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
    err_set(0, "长() 只能用在字符串或列表上，这个是%s", type_name_cn(a[0]));
    return mk_null();
}

static Value bi_range(Value *a, int n) {
    double s, e, st = 1;
    Value r = mk_list();
    int i, cnt;
    if (n == 1) { s = 0; e = a[0].u.n; }
    else { s = a[0].u.n; e = a[1].u.n; }
    if (a[0].t != T_NUM || a[n - 1].t != T_NUM) {
        err_set(0, "范围() 的参数必须是数字");
        return mk_null();
    }
    if (e <= s) return r;
    cnt = (int)(e - s);
    if (cnt > 1000000) {
        err_set(0, "范围() 太大了，超过一百万个数");
        return mk_null();
    }
    for (i = 0; i < cnt; i++) list_push(r.u.l, mk_num(s + i * st));
    return r;
}

static Value bi_push(Value *a, int n) {
    (void)n;
    if (a[0].t != T_LIST) {
        err_set(0, "追加() 的第一个参数必须是列表，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    list_push(a[0].u.l, a[1]);
    return a[0];
}

static Value bi_pop(Value *a, int n) {
    List *l;
    (void)n;
    if (a[0].t != T_LIST) {
        err_set(0, "弹出() 的参数必须是列表，这个是%s", type_name_cn(a[0]));
        return mk_null();
    }
    l = a[0].u.l;
    if (l->n == 0) {
        err_set(0, "空列表没有东西可以弹出");
        return mk_null();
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

static Native NATS[] = {
    {"印", bi_print, 0, -1},        {"print", bi_print, 0, -1},
    {"读", bi_input, 0, 1},         {"input", bi_input, 0, 1},
    {"长", bi_len, 1, 1},           {"len", bi_len, 1, 1},
    {"范围", bi_range, 1, 2},       {"range", bi_range, 1, 2},
    {"追加", bi_push, 2, 2},        {"push", bi_push, 2, 2},
    {"弹出", bi_pop, 1, 1},         {"pop", bi_pop, 1, 1},
    {"数", bi_num, 1, 1},           {"num", bi_num, 1, 1},
    {"字", bi_str, 1, 1},           {"str", bi_str, 1, 1},
    {"类型", bi_type, 1, 1},        {"type", bi_type, 1, 1},
    {"绝对值", bi_abs, 1, 1},       {"abs", bi_abs, 1, 1},
};

Env *bl_global(void) {
    Env *e = env_new(NULL);
    int i;
    for (i = 0; i < (int)(sizeof(NATS) / sizeof(NATS[0])); i++)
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
        if (a.t != T_NUM || b.t != T_NUM) {
            err_set(n->ln, "这个运算两边都得是数字，现在左边是%s，右边是%s",
                    type_name_cn(a), type_name_cn(b));
            return mk_null();
        }
        if (op == OP_SUB) return mk_num(a.u.n - b.u.n);
        if (op == OP_MUL) return mk_num(a.u.n * b.u.n);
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

    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE: {
        int c;
        if (a.t == T_NUM && b.t == T_NUM) {
            if (a.u.n < b.u.n) c = -1;
            else if (a.u.n > b.u.n) c = 1;
            else c = 0;
        } else if (a.t == T_STR && b.t == T_STR) {
            c = strcmp(a.u.s->p, b.u.s->p);
            c = c < 0 ? -1 : (c > 0 ? 1 : 0);
        } else {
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
    if (f.t == T_NATIVE) {
        Native *nt = f.u.nat;
        if (na < nt->min || (nt->max >= 0 && na > nt->max)) {
            err_set(ln, "内置函数 %s 的参数个数不对", nt->name);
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
        if (na != fn->np) {
            err_set(ln, "函数 %s 要 %d 个参数，给了 %d 个", fn->name, fn->np, na);
            return mk_null();
        }
        if (depth >= 400) {
            err_set(ln, "递归太深了，可能是没有退出条件的死递归");
            return mk_null();
        }
        e2 = env_new(fn->env);
        for (i = 0; i < na; i++) env_def(e2, fn->ps[i], args[i]);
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

    case N_INDEX:
        {
            Value o = eval(n->a, e);
            Value i;
            if (g_err) return mk_null();
            i = eval(n->b, e);
            if (g_err) return mk_null();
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
            if (g_err) return S_ERR;
            if (seq.t == T_LIST) {
                int i;
                for (i = 0; i < seq.u.l->n; i++) {
                    Status st;
                    env_def(e, s->name, seq.u.l->it[i]);
                    st = exec_block(s->b, e, out);
                    if (st == S_BRK) break;
                    if (st == S_CNT) continue;
                    if (st != S_OK) return st;
                }
                return S_OK;
            }
            if (seq.t == T_STR) {
                int cnt = u8count(seq.u.s->p, seq.u.s->n);
                int k;
                for (k = 0; k < cnt; k++) {
                    int o1 = u8off(seq.u.s->p, seq.u.s->n, k);
                    int o2 = u8off(seq.u.s->p, seq.u.s->n, k + 1);
                    Status st;
                    env_def(e, s->name, mk_str(seq.u.s->p + o1, o2 - o1));
                    st = exec_block(s->b, e, out);
                    if (st == S_BRK) break;
                    if (st == S_CNT) continue;
                    if (st != S_OK) return st;
                }
                return S_OK;
            }
            err_set(s->ln, "for 只能遍历列表或字符串，这个是%s", type_name_cn(seq));
            return S_ERR;
        }

    case N_FUNC:
        {
            Func *f = xmalloc(sizeof(Func));
            int i;
            f->name = s->name;
            f->np = s->n;
            f->ps = xmalloc(sizeof(char *) * (s->n ? s->n : 1));
            for (i = 0; i < s->n; i++) f->ps[i] = s->v[i]->name;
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