/* B.L. 语言公共头文件
 * 这里放所有数据结构定义和函数声明，五个 .c 文件都靠它对齐
 */

#ifndef BL_H
#define BL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* 版本按阶段切：
 * 1=0.6.0（只到 py）2=0.7.0（加 js）3=0.8.0（加 java）4=0.9.0（加 c++）
 * 5=0.10.0（加 rust/fortran/汇编/c#/vb/f#/go/html）6=1.0.0（收口版） */
#ifndef BL_STAGE
#define BL_STAGE 3
#endif

#if BL_STAGE == 1
#define BL_VERSION "0.6.0"
#elif BL_STAGE == 2
#define BL_VERSION "0.7.0"
#elif BL_STAGE == 3
#define BL_VERSION "0.8.0"
#elif BL_STAGE == 4
#define BL_VERSION "0.9.0"
#elif BL_STAGE == 5
#define BL_VERSION "0.10.0"
#else
#define BL_VERSION "1.0.0"
#endif

/* ---------------- 值 ---------------- */

typedef struct Value Value;
typedef struct Str Str;
typedef struct List List;
typedef struct Func Func;
typedef struct Native Native;
typedef struct Env Env;
typedef struct Node Node;
typedef struct Tok Tok;

typedef enum {
    T_NULL,     /* 空 */
    T_NUM,      /* 数字 */
    T_STR,      /* 字符串 */
    T_LIST,     /* 列表 */
    T_FUNC,     /* 自己写的函数 */
    T_NATIVE    /* 内置函数 */
} TTag;

struct Str {
    char *p;    /* 内容，末尾补 0，方便当 C 字符串用 */
    int n;      /* 字节长度 */
};

struct List {
    int n;      /* 用了几格 */
    int cap;    /* 一共几格 */
    Value *it;
};

struct Value {
    TTag t;
    union {
        double n;
        Str *s;
        List *l;
        Func *f;
        Native *nat;
    } u;
};

struct Func {
    char *name;
    int np;         /* 参数个数 */
    char **ps;      /* 参数名 */
    Node *body;     /* 函数体，是个 N_BLOCK */
    Env *env;       /* 定义时所在的环境 */
};

typedef Value (*NativeFn)(Value *a, int n);

struct Native {
    const char *name;
    NativeFn fn;
    int min;        /* 最少几个参数 */
    int max;        /* 最多几个参数，-1 表示不限 */
};

/* ---------------- 变量表 ---------------- */

typedef struct Bind {
    char *name;
    Value v;
    struct Bind *next;
} Bind;

struct Env {
    Bind *b;
    Env *up;
};

/* ---------------- 语法树 ---------------- */

typedef enum {
    N_NUM, N_STR, N_NULL, N_VAR,
    N_LIST, N_UN, N_BIN, N_CALL, N_INDEX,
    N_LET, N_SET, N_SETIDX, N_EXPR,
    N_IF, N_WHILE, N_FOR, N_FUNC,
    N_RETURN, N_BREAK, N_CONTINUE, N_BLOCK
} NKind;

/* 运算符编码 */
enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_EQ, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE,
    OP_AND, OP_OR, OP_NEG, OP_NOT
};

struct Node {
    NKind k;
    int ln;         /* 行号，报错用 */
    double num;     /* N_NUM 的数字 */
    char *name;     /* 变量名、字符串、函数名 */
    int op;         /* 运算符 */
    Node *a, *b, *c;
    Node **v;       /* 子节点数组 */
    int n;
};

/* ---------------- 词 ---------------- */

typedef enum {
    K_EOF, K_NL, K_NUM, K_STR, K_NAME,
    K_OP, K_LP, K_RP, K_LB, K_RB, K_LC, K_RC,
    K_COMMA, K_SEMI, K_ASSIGN,
    K_LET, K_FUNC, K_IF, K_ELSE, K_WHILE, K_FOR, K_IN,
    K_RETURN, K_BREAK, K_CONTINUE, K_TRUE, K_FALSE, K_NULL,
    K_AND, K_OR, K_NOT
} KTag;

struct Tok {
    KTag k;
    int op;
    double num;
    char *s;
    int ln;
};

/* ---------------- 执行状态 ---------------- */

typedef enum {
    S_OK, S_RET, S_BRK, S_CNT, S_ERR
} Status;

/* ---------------- 报错 ---------------- */

extern int g_err;
extern char g_msg[520];
void err_set(int ln, const char *fmt, ...);

/* ---------------- 内存 ---------------- */

void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
char *xstrdup2(const char *p);

/* ---------------- 值操作 ---------------- */

Str *str_new(const char *p, int n);
Value mk_null(void);
Value mk_num(double d);
Value mk_str(const char *p, int n);
Value mk_cstr(const char *p);
Value mk_list(void);
Value mk_func(Func *f);
Value mk_native(Native *nt);
List *list_new(void);
void list_push(List *l, Value v);
int is_num(Value v);
double as_num(Value v);
int truth(Value v);
int val_eq(Value a, Value b);
const char *type_name_cn(Value v);
Str *to_text(Value v, int quote);
void print_value(FILE *f, Value v, int quote);

/* ---------------- 词法 ---------------- */

Tok *tokens(const char *src, int *ntok);

/* ---------------- 语法 ---------------- */

Node *parse_program(Tok *ts, int nt);

/* ---------------- 解释 ---------------- */

Env *env_new(Env *up);
void env_def(Env *e, const char *name, Value v);
int env_get(Env *e, const char *name, Value *out);
int env_set(Env *e, const char *name, Value v);
Env *bl_global(void);
int bl_run(const char *src, Env *e, int echo);

#endif
