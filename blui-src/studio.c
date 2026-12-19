/* BLC Studio —— blc 的图形化前端，VS Code 风格
 * 纯 Win32 + C99，静态链接，无第三方库
 * 左侧资源管理器、中间多标签编辑器（行号 + 语法着色）、底部输出/问题面板
 */

#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <richedit.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <process.h>
#include <wchar.h>

/* ---------------- 主题 ---------------- */
#define C_EDIT      RGB(30, 30, 30)
#define C_SIDE      RGB(37, 37, 38)
#define C_TITLE     RGB(50, 50, 51)
#define C_TAB       RGB(37, 37, 38)
#define C_TABACT    RGB(30, 30, 30)
#define C_STATUS    RGB(0, 122, 204)
#define C_ACT       RGB(51, 51, 51)
#define C_TEXT      RGB(212, 212, 212)
#define C_DIM       RGB(133, 133, 133)
#define C_DIMMER    RGB(90, 90, 95)
#define C_ACCENT    RGB(0, 120, 212)
#define C_LINE      RGB(45, 45, 45)
#define C_BORDER    RGB(60, 60, 60)

/* 语法色 */
#define K_KEY   RGB(86, 156, 214)
#define K_STR   RGB(206, 145, 120)
#define K_CMT   RGB(106, 153, 85)
#define K_NUM   RGB(181, 206, 168)
#define K_PRE   RGB(197, 134, 192)

#define MENU_H   30
#define TAB_H    34
#define STATUS_H 22
#define ACT_W    46

#define MAXDOC 12
#define IDM_BASE 40000

enum {
    IDM_OPENFILE = IDM_BASE + 1, IDM_OPENFOLDER, IDM_NEW, IDM_SAVE, IDM_SAVEAS,
    IDM_EXIT, IDM_UNDO, IDM_REDO, IDM_CUT, IDM_COPY, IDM_PASTE, IDM_SELALL,
    IDM_BUILD, IDM_RUN, IDM_OUTDIR, IDM_ABOUT, IDM_CLOSETAB, IDM_FIND
};

#define WM_APP_LOG  (WM_APP + 1)

typedef struct {
    WCHAR path[MAX_PATH];
    WCHAR name[128];
    HWND ed;
    HWND ln;
    int mod;
} Doc;

static Doc g_doc[MAXDOC];
static int g_nd = 0, g_cur = -1;

static HWND g_tree, g_out;
static HFONT g_ui, g_mono, g_small, g_title;
static HBRUSH bEdit, bSide, bTitle, bTab, bTabAct, bStatus, bAct, bLine;
static WNDPROC g_oldEdit;

static int g_sideW = 250, g_panelH = 170, g_panelTab = 0;
static int g_drag = 0;              /* 1=侧栏 2=面板 */
static int g_hoverMenu = -1;
static int g_actSel = 0;
static WCHAR g_exeDir[MAX_PATH];
static WCHAR g_root[MAX_PATH];
static WCHAR g_rootName[128];
static WCHAR g_lastExe[MAX_PATH];
static int g_busy = 0;
static int g_loading = 0;
static int g_hasBom = 0;
static HWND g_hwnd, g_accelOwner;

/* 菜单项 */
static const WCHAR *g_menus[] = { L"文件", L"编辑", L"编译", L"帮助" };

typedef struct { int x, w; } MenuHit;
static MenuHit g_menuHit[4];

/* ---------------- 小工具 ---------------- */

static void dir_of(const WCHAR *p, WCHAR *out)
{
    WCHAR *s;
    wcscpy(out, p);
    s = wcsrchr(out, L'\\');
    if (s) *s = 0; else out[0] = 0;
}

static const WCHAR *base_of(const WCHAR *p)
{
    const WCHAR *s = wcsrchr(p, L'\\');
    return s ? s + 1 : p;
}

static void no_ext(const WCHAR *in, WCHAR *out)
{
    WCHAR *d;
    wcscpy(out, in);
    d = wcsrchr(out, L'.');
    if (d && d != out) *d = 0;
}

static int ext_is(const WCHAR *p, const WCHAR *e)
{
    const WCHAR *d = wcsrchr(p, L'.');
    return d && _wcsicmp(d, e) == 0;
}

static HFONT mkfont(const WCHAR *face, int pt, int bold)
{
    HDC dc = GetDC(NULL);
    int h = -MulDiv(pt, GetDeviceCaps(dc, LOGPIXELSY), 72);
    ReleaseDC(NULL, dc);
    return CreateFontW(h, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, 0, 0, 0,
                       DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

static int text_w(HDC dc, HFONT f, const WCHAR *s, int n)
{
    SIZE sz;
    HFONT old = (HFONT)SelectObject(dc, f);
    GetTextExtentPoint32W(dc, s, n, &sz);
    SelectObject(dc, old);
    return sz.cx;
}

/* ---------------- 文件读写 ---------------- */

static WCHAR *read_text(const WCHAR *path, int *had_bom)
{
    HANDLE h;
    DWORD size, got = 0;
    char *raw;
    int need;
    WCHAR *w;
    *had_bom = 0;
    h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    size = GetFileSize(h, NULL);
    raw = (char *)malloc(size + 4);
    if (!raw) { CloseHandle(h); return NULL; }
    while (got < size) {
        DWORD n = 0;
        if (!ReadFile(h, raw + got, size - got, &n, NULL) || n == 0) break;
        got += n;
    }
    raw[got] = 0;
    CloseHandle(h);
    {
        /* UTF-16 BOM */
        if (got >= 2 && (unsigned char)raw[0] == 0xFF && (unsigned char)raw[1] == 0xFE) {
            int cn = (int)(got - 2) / 2;
            w = (WCHAR *)malloc((cn + 1) * sizeof(WCHAR));
            memcpy(w, raw + 2, (size_t)cn * 2);
            w[cn] = 0;
            free(raw);
            *had_bom = 2;
            return w;
        }
        if (got >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB &&
            (unsigned char)raw[2] == 0xBF) {
            *had_bom = 1;
            need = MultiByteToWideChar(CP_UTF8, 0, raw + 3, (int)got - 3, NULL, 0);
            w = (WCHAR *)malloc((need + 1) * sizeof(WCHAR));
            MultiByteToWideChar(CP_UTF8, 0, raw + 3, (int)got - 3, w, need);
            w[need] = 0;
            free(raw);
            return w;
        }
    }
    need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw, (int)got, NULL, 0);
    if (need <= 0) need = MultiByteToWideChar(CP_ACP, 0, raw, (int)got, NULL, 0);
    w = (WCHAR *)malloc((need + 1) * sizeof(WCHAR));
    if (need > 0) {
        int used = MultiByteToWideChar(CP_UTF8, 0, raw, (int)got, w, need);
        if (used <= 0) used = MultiByteToWideChar(CP_ACP, 0, raw, (int)got, w, need);
        w[used] = 0;
    } else {
        w[0] = 0;
    }
    free(raw);
    return w;
}

static int write_text(const WCHAR *path, const WCHAR *text, int bom)
{
    int n;
    char *buf;
    HANDLE h;
    DWORD wrote = 0, total;
    int head = (bom == 1) ? 3 : 0;
    n = WideCharToMultiByte(CP_UTF8, 0, text, -1, NULL, 0, NULL, NULL);
    if (n <= 1) n = 1;
    buf = (char *)malloc((size_t)n + 4);
    if (head == 3) { buf[0] = (char)0xEF; buf[1] = (char)0xBB; buf[2] = (char)0xBF; }
    WideCharToMultiByte(CP_UTF8, 0, text, -1, buf + head, n, NULL, NULL);
    total = (DWORD)(n - 1 + head);
    h = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) { free(buf); return 0; }
    WriteFile(h, buf, total, &wrote, NULL);
    CloseHandle(h);
    free(buf);
    return 1;
}

/* ---------------- 编辑器 ---------------- */

static void sync_ln(int i)
{
    int first, cur;
    if (i < 0 || i >= g_nd) return;
    first = (int)SendMessageW(g_doc[i].ed, EM_GETFIRSTVISIBLELINE, 0, 0);
    cur = (int)SendMessageW(g_doc[i].ln, EM_GETFIRSTVISIBLELINE, 0, 0);
    if (first != cur) SendMessageW(g_doc[i].ln, EM_LINESCROLL, 0, first - cur);
}

static void fill_ln(int i)
{
    int lines, j;
    size_t cap;
    WCHAR *buf, *p;
    if (i < 0 || i >= g_nd) return;
    lines = (int)SendMessageW(g_doc[i].ed, EM_GETLINECOUNT, 0, 0);
    if (lines < 1) lines = 1;
    cap = (size_t)lines * 12 + 32;
    buf = (WCHAR *)malloc(cap * sizeof(WCHAR));
    p = buf;
    for (j = 1; j <= lines; j++) {
        p += wsprintfW(p, L"%d\r\n", j);
    }
    *p = 0;
    SendMessageW(g_doc[i].ln, WM_SETTEXT, 0, (LPARAM)buf);
    {
        PARAFORMAT2 pf;
        ZeroMemory(&pf, sizeof(pf));
        pf.cbSize = sizeof(pf);
        pf.dwMask = PFM_ALIGNMENT;
        pf.wAlignment = PFA_RIGHT;
        SendMessageW(g_doc[i].ln, EM_SETSEL, 0, -1);
        SendMessageW(g_doc[i].ln, EM_SETPARAFORMAT, 0, (LPARAM)&pf);
        SendMessageW(g_doc[i].ln, EM_SETSEL, 0, 0);
    }
    free(buf);
    sync_ln(i);
}

static const WCHAR *kw_bl[] = {
    L"让", L"印", L"如果", L"否则", L"当", L"对", L"在", L"函数", L"返回",
    L"真", L"假", L"空", L"且", L"或", L"不", L"中断", L"继续", L"输入", L"试", L"捕", L"终", L"抛", L"返回", L"函数", L"如果", L"让",
    L"let", L"def", L"var", L"func", L"if", L"elif", L"else", L"while", L"for",
    L"in", L"return", L"break", L"continue", L"and", L"or", L"not",
    L"true", L"false", L"null", L"None", L"nil", L"try", L"catch", L"finally", L"throw", NULL
};
static const WCHAR *kw_c[] = {
    L"int", L"char", L"float", L"double", L"void", L"long", L"short", L"unsigned",
    L"signed", L"if", L"else", L"while", L"for", L"return", L"break", L"continue",
    L"struct", L"union", L"enum", L"typedef", L"static", L"const", L"sizeof",
    L"switch", L"case", L"default", L"goto", L"extern", L"inline", L"volatile", NULL
};
static const WCHAR *kw_cpp[] = {
    L"class", L"public", L"private", L"protected", L"virtual", L"override", L"new",
    L"delete", L"namespace", L"using", L"template", L"typename", L"try", L"catch",
    L"throw", L"nullptr", L"auto", L"bool", L"true", L"false", L"this", L"operator",
    L"friend", L"explicit", L"constexpr", L"noexcept", NULL
};
static const WCHAR *kw_py[] = {
    L"def", L"class", L"if", L"elif", L"else", L"while", L"for", L"in", L"return",
    L"import", L"from", L"as", L"try", L"except", L"finally", L"with", L"pass",
    L"break", L"continue", L"lambda", L"None", L"True", L"False", L"and", L"or",
    L"not", L"global", L"yield", L"raise", L"assert", NULL
};
static const WCHAR *kw_js[] = {
    L"function", L"var", L"let", L"const", L"if", L"else", L"for", L"while", L"do",
    L"return", L"class", L"new", L"this", L"try", L"catch", L"finally", L"throw",
    L"typeof", L"instanceof", L"switch", L"case", L"break", L"continue", L"null",
    L"undefined", L"true", L"false", L"async", L"await", L"of", L"in", NULL
};
static const WCHAR *kw_java[] = {
    L"public", L"private", L"protected", L"class", L"interface", L"extends",
    L"implements", L"static", L"final", L"void", L"int", L"long", L"double",
    L"float", L"char", L"boolean", L"String", L"new", L"return", L"if", L"else",
    L"for", L"while", L"do", L"switch", L"case", L"break", L"continue", L"try",
    L"catch", L"finally", L"throw", L"throws", L"import", L"package", L"this",
    L"super", L"null", L"true", L"false", L"abstract", NULL
};
static const WCHAR *kw_rs[] = {
    L"fn", L"let", L"mut", L"const", L"static", L"struct", L"enum", L"trait",
    L"impl", L"use", L"mod", L"pub", L"crate", L"self", L"Self", L"super", L"match",
    L"if", L"else", L"loop", L"while", L"for", L"in", L"return", L"break", L"continue",
    L"move", L"ref", L"as", L"where", L"dyn", L"async", L"await", L"unsafe", L"true",
    L"false", L"Some", L"None", L"Ok", L"Err", L"String", L"Vec", L"println", NULL
};
static const WCHAR *kw_go[] = {
    L"package", L"import", L"func", L"var", L"const", L"type", L"struct", L"interface",
    L"map", L"chan", L"go", L"defer", L"select", L"switch", L"case", L"default",
    L"if", L"else", L"for", L"range", L"return", L"break", L"continue", L"goto",
    L"fallthrough", L"nil", L"true", L"false", L"string", L"int", L"int64", L"byte",
    L"rune", L"float64", L"bool", L"error", L"fmt", L"make", L"append", NULL
};
static const WCHAR *kw_cs[] = {
    L"using", L"namespace", L"class", L"struct", L"interface", L"enum", L"public",
    L"private", L"protected", L"internal", L"static", L"readonly", L"const", L"void",
    L"int", L"long", L"double", L"float", L"decimal", L"string", L"bool", L"char",
    L"object", L"var", L"new", L"return", L"if", L"else", L"for", L"foreach", L"while",
    L"do", L"switch", L"case", L"default", L"break", L"continue", L"try", L"catch",
    L"finally", L"throw", L"async", L"await", L"null", L"true", L"false", L"this",
    L"base", L"override", L"virtual", L"abstract", L"in", L"out", L"ref", NULL
};
static const WCHAR *kw_fs[] = {
    L"let", L"mutable", L"module", L"open", L"namespace", L"type", L"member", L"match",
    L"with", L"function", L"fun", L"rec", L"if", L"then", L"else", L"elif", L"for",
    L"to", L"downto", L"while", L"do", L"done", L"try", L"finally", L"raise", L"return",
    L"yield", L"printfn", L"printf", L"sprintf", L"List", L"Array", L"Seq", L"Some",
    L"None", L"true", L"false", L"null", NULL
};
static const WCHAR *kw_vb[] = {
    L"Module", L"Sub", L"Function", L"Dim", L"As", L"Integer", L"Long", L"Double",
    L"String", L"Boolean", L"If", L"Then", L"Else", L"ElseIf", L"End", L"For", L"To",
    L"Next", L"While", L"Do", L"Loop", L"Return", L"Select", L"Case", L"Try", L"Catch",
    L"Finally", L"Throw", L"New", L"Nothing", L"True", L"False", L"Console", L"Imports",
    L"Namespace", L"Class", L"Public", L"Private", L"Shared", L"ByVal", L"ByRef", NULL
};
static const WCHAR *kw_ftn[] = {
    L"program", L"end", L"integer", L"real", L"double", L"precision", L"character",
    L"logical", L"complex", L"dimension", L"allocatable", L"subroutine", L"function",
    L"module", L"contains", L"use", L"implicit", L"none", L"do", L"if", L"then", L"else",
    L"elseif", L"endif", L"print", L"write", L"read", L"open", L"close", L"call",
    L"return", L"stop", L"select", L"case", L"where", L"forall", L"intent", L"parameter",
    L"save", L"data", L"common", L"external", L"interface", L"type", L"cycle", L"exit",
    NULL
};
static const WCHAR *kw_asm[] = {
    L"section", L"global", L"extern", L"default", L"rel", L"abs", L"bits", L"align",
    L"db", L"dw", L"dd", L"dq", L"times", L"resb", L"resw", L"resd", L"resq", L"equ",
    L"mov", L"lea", L"push", L"pop", L"add", L"sub", L"mul", L"imul", L"div", L"idiv",
    L"inc", L"dec", L"and", L"or", L"xor", L"not", L"shl", L"shr", L"cmp", L"test",
    L"jmp", L"je", L"jne", L"jg", L"jl", L"jge", L"jle", L"call", L"ret", L"nop",
    L"syscall", L"int", L"byte", L"word", L"dword", L"qword", NULL
};
static const WCHAR *kw_web[] = {
    L"html", L"head", L"body", L"title", L"meta", L"link", L"script", L"style",
    L"div", L"span", L"p", L"a", L"img", L"ul", L"li", L"table", L"tr", L"td",
    L"h1", L"h2", L"h3", L"button", L"input", L"form", L"canvas", L"class", L"id",
    L"href", L"src", L"type", NULL
};

static int is_word(WCHAR c)
{
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
           (c >= L'0' && c <= L'9') || c == L'_' ||
           (c >= 0x4E00 && c <= 0x9FFF);
}

static int in_list(const WCHAR *s, int n, const WCHAR **list)
{
    int i;
    for (i = 0; list[i]; i++) {
        const WCHAR *k = list[i];
        int kl = (int)wcslen(k);
        if (kl == n && wcsncmp(k, s, (size_t)n) == 0) return 1;
    }
    return 0;
}

static void fmt_sel(HWND ed, long a, long b, COLORREF col, int bold)
{
    CHARFORMAT2W cf;
    SendMessageW(ed, EM_SETSEL, (WPARAM)a, (LPARAM)b);
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_COLOR | CFM_BOLD;
    cf.crTextColor = col;
    cf.dwEffects = bold ? CFE_BOLD : 0;
    SendMessageW(ed, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
}

static void highlight(int i)
{
    HWND ed;
    int len, cstyle, hashcmt, squote, bang, semi, web;
    WCHAR *buf;
    GETTEXTLENGTHEX gtl;
    GETTEXTEX gt;
    int p = 0;
    const WCHAR **kw = NULL;

    if (i < 0 || i >= g_nd) return;
    ed = g_doc[i].ed;

    gtl.flags = GTL_DEFAULT | GTL_PRECISE | GTL_NUMCHARS;
    gtl.codepage = 1200;
    len = (int)SendMessageW(ed, EM_GETTEXTLENGTHEX, (WPARAM)&gtl, 0);
    if (len <= 0 || len > 120000) return;

    buf = (WCHAR *)malloc(((size_t)len + 2) * sizeof(WCHAR));
    if (!buf) return;
    ZeroMemory(&gt, sizeof(gt));
    gt.cb = (DWORD)((len + 1) * sizeof(WCHAR));
    gt.flags = GT_DEFAULT;
    gt.codepage = 1200;
    SendMessageW(ed, EM_GETTEXTEX, (WPARAM)&gt, (LPARAM)buf);

    /* 语言判断 */
    cstyle = 0; hashcmt = 0; squote = 0; bang = 0; semi = 0; web = 0;
    if (ext_is(g_doc[i].path, L".bl")) {
        kw = kw_bl; hashcmt = 1;
    } else if (ext_is(g_doc[i].path, L".py") || ext_is(g_doc[i].path, L".pyw")) {
        kw = kw_py; hashcmt = 1;
    } else if (ext_is(g_doc[i].path, L".js") || ext_is(g_doc[i].path, L".mjs")) {
        kw = kw_js; cstyle = 1;
    } else if (ext_is(g_doc[i].path, L".java")) {
        kw = kw_java; cstyle = 1;
    } else if (ext_is(g_doc[i].path, L".rs")) {
        kw = kw_rs; cstyle = 1;
    } else if (ext_is(g_doc[i].path, L".go")) {
        kw = kw_go; cstyle = 1;
    } else if (ext_is(g_doc[i].path, L".cs")) {
        kw = kw_cs; cstyle = 1;
    } else if (ext_is(g_doc[i].path, L".fs") || ext_is(g_doc[i].path, L".fsx")) {
        kw = kw_fs; cstyle = 1;
    } else if (ext_is(g_doc[i].path, L".vb")) {
        kw = kw_vb; squote = 1;
    } else if (ext_is(g_doc[i].path, L".f90") || ext_is(g_doc[i].path, L".f95") ||
               ext_is(g_doc[i].path, L".f03") || ext_is(g_doc[i].path, L".f08") ||
               ext_is(g_doc[i].path, L".f") || ext_is(g_doc[i].path, L".for") ||
               ext_is(g_doc[i].path, L".ftn")) {
        kw = kw_ftn; bang = 1;
    } else if (ext_is(g_doc[i].path, L".asm")) {
        kw = kw_asm; semi = 1;
    } else if (ext_is(g_doc[i].path, L".html") || ext_is(g_doc[i].path, L".htm") ||
               ext_is(g_doc[i].path, L".xhtml")) {
        kw = kw_web; web = 1;
    } else {
        kw = kw_c; cstyle = 1;
    }
    if (ext_is(g_doc[i].path, L".cpp") || ext_is(g_doc[i].path, L".cc") ||
        ext_is(g_doc[i].path, L".cxx") || ext_is(g_doc[i].path, L".h") ||
        ext_is(g_doc[i].path, L".hpp")) {
        cstyle = 1;
    }

    SendMessageW(ed, WM_SETREDRAW, FALSE, 0);
    fmt_sel(ed, 0, len, C_TEXT, 0);

    while (p < len) {
        WCHAR c = buf[p];
        /* 行注释 */
        if (c == L'/' && p + 1 < len && buf[p + 1] == L'/' && cstyle) {
            int s = p;
            while (p < len && buf[p] != L'\n') p++;
            fmt_sel(ed, s, p, K_CMT, 0);
            continue;
        }
        /* 块注释 */
        if (c == L'/' && p + 1 < len && buf[p + 1] == L'*' && cstyle) {
            int s = p;
            p += 2;
            while (p + 1 < len && !(buf[p] == L'*' && buf[p + 1] == L'/')) p++;
            p = (p + 2 <= len) ? p + 2 : len;
            fmt_sel(ed, s, p, K_CMT, 0);
            continue;
        }
        /* Python / B.L. 注释 */
        if (c == L'#' && hashcmt) {
            int s = p;
            while (p < len && buf[p] != L'\n') p++;
            fmt_sel(ed, s, p, K_CMT, 0);
            continue;
        }
        /* VB 的 ' 注释 */
        if (c == L'\'' && squote) {
            int s = p;
            while (p < len && buf[p] != L'\n') p++;
            fmt_sel(ed, s, p, K_CMT, 0);
            continue;
        }
        /* Fortran 的 ! 注释 */
        if (c == L'!' && bang) {
            int s = p;
            while (p < len && buf[p] != L'\n') p++;
            fmt_sel(ed, s, p, K_CMT, 0);
            continue;
        }
        /* 汇编的 ; 注释 */
        if (c == L';' && semi) {
            int s = p;
            while (p < len && buf[p] != L'\n') p++;
            fmt_sel(ed, s, p, K_CMT, 0);
            continue;
        }
        /* HTML 标签整段上色 */
        if (c == L'<' && web) {
            int s = p;
            while (p < len && buf[p] != L'\n' && buf[p] != L'>') p++;
            if (p < len && buf[p] == L'>') p++;
            fmt_sel(ed, s, p, K_KEY, 0);
            continue;
        }
        /* 预处理 */
        if (c == L'#' && cstyle) {
            int s = p;
            while (p < len && buf[p] != L'\n') p++;
            fmt_sel(ed, s, p, K_PRE, 0);
            continue;
        }
        /* 字符串 */
        if (c == L'"' || c == L'\'') {
            WCHAR q = c;
            int s = p;
            p++;
            while (p < len) {
                if (buf[p] == L'\\') { p += 2; continue; }
                if (buf[p] == q) { p++; break; }
                if (buf[p] == L'\n' && q == L'"' && (ext_is(g_doc[i].path, L".py"))) break;
                p++;
            }
            fmt_sel(ed, s, p, K_STR, 0);
            continue;
        }
        /* 数字 */
        if (c >= L'0' && c <= L'9') {
            int s = p;
            while (p < len && ((buf[p] >= L'0' && buf[p] <= L'9') || buf[p] == L'.' ||
                               buf[p] == L'x' || buf[p] == L'X' ||
                               (buf[p] >= L'a' && buf[p] <= L'f') ||
                               (buf[p] >= L'A' && buf[p] <= L'F'))) p++;
            fmt_sel(ed, s, p, K_NUM, 0);
            continue;
        }
        /* 标识符 */
        if (is_word(c)) {
            int s = p;
            while (p < len && is_word(buf[p])) p++;
            if (kw && in_list(buf + s, p - s, kw)) fmt_sel(ed, s, p, K_KEY, 1);
            if (in_list(buf + s, p - s, kw_cpp)) fmt_sel(ed, s, p, K_KEY, 1);
            continue;
        }
        p++;
    }

    SendMessageW(ed, EM_SETSEL, 0, 0);
    SendMessageW(ed, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(ed, NULL, TRUE);
    free(buf);
}

static void update_title(int i);
static void layout_all(void);

static int find_doc(const WCHAR *path)
{
    int i;
    for (i = 0; i < g_nd; i++)
        if (_wcsicmp(g_doc[i].path, path) == 0) return i;
    return -1;
}

static void show_doc(int i)
{
    int k;
    for (k = 0; k < g_nd; k++) {
        ShowWindow(g_doc[k].ed, k == i ? SW_SHOW : SW_HIDE);
        ShowWindow(g_doc[k].ln, k == i ? SW_SHOW : SW_HIDE);
    }
    g_cur = i;
    layout_all();
    if (i >= 0) {
        SetFocus(g_doc[i].ed);
        fill_ln(i);
    }
    InvalidateRect(g_hwnd, NULL, FALSE);
    update_title(i);
}

static void open_path(const WCHAR *path)
{
    int i = find_doc(path);
    Doc *d;
    WCHAR *text;
    int bom = 0;

    if (i >= 0) { show_doc(i); return; }
    if (g_nd >= MAXDOC) {
        MessageBoxW(g_hwnd, L"标签开太多了，先关几个。", L"BLC Studio", MB_OK | MB_ICONINFORMATION);
        return;
    }
    text = read_text(path, &bom);
    if (!text) {
        MessageBoxW(g_hwnd, L"打不开这个文件。", L"BLC Studio", MB_OK | MB_ICONERROR);
        return;
    }
    d = &g_doc[g_nd];
    ZeroMemory(d, sizeof(*d));
    wcscpy(d->path, path);
    wcscpy(d->name, base_of(path));
    g_hasBom = bom;

    d->ed = CreateWindowExW(0, MSFTEDIT_CLASS, L"",
                            WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
                            ES_MULTILINE | ES_NOHIDESEL | ES_AUTOVSCROLL,
                            0, 0, 10, 10, g_hwnd, NULL, NULL, NULL);
    d->ln = CreateWindowExW(0, MSFTEDIT_CLASS, L"",
                            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_NOHIDESEL,
                            0, 0, 10, 10, g_hwnd, NULL, NULL, NULL);

    SendMessageW(d->ed, WM_SETFONT, (WPARAM)g_mono, TRUE);
    SendMessageW(d->ln, WM_SETFONT, (WPARAM)g_mono, TRUE);
    SendMessageW(d->ed, EM_SETBKGNDCOLOR, 0, (LPARAM)C_EDIT);
    SendMessageW(d->ed, EM_EXLIMITTEXT, 0, 0x7FFFFFF0);
    SendMessageW(d->ed, EM_SETTARGETDEVICE, 0, 0);
    SendMessageW(d->ed, EM_SETEVENTMASK, 0, ENM_CHANGE | ENM_SELCHANGE | ENM_SCROLL);
    SendMessageW(d->ln, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELONG(2, 12));
    SendMessageW(d->ln, EM_SETBKGNDCOLOR, 0, (LPARAM)C_EDIT);
    SendMessageW(d->ln, EM_SETTARGETDEVICE, 0, 0);
    SendMessageW(d->ln, EM_EXLIMITTEXT, 0, 0x7FFFFFF0);
    {
        CHARFORMAT2W cf;
        ZeroMemory(&cf, sizeof(cf));
        cf.cbSize = sizeof(cf);
        cf.dwMask = CFM_COLOR;
        cf.crTextColor = RGB(110, 110, 115);
        SendMessageW(d->ln, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
    }
    SetWindowTheme(d->ed, L"DarkMode_Explorer", NULL);
    SetWindowTheme(d->ln, L"DarkMode_Explorer", NULL);

    g_loading = 1;
    SendMessageW(d->ed, WM_SETTEXT, 0, (LPARAM)text);
    g_loading = 0;
    free(text);

    g_nd++;
    show_doc(g_nd - 1);
    fill_ln(g_nd - 1);
    highlight(g_nd - 1);
}

static void close_doc(int i)
{
    int k;
    if (i < 0 || i >= g_nd) return;
    if (g_doc[i].mod) {
        WCHAR msg[300];
        wsprintfW(msg, L"%s 还没保存，关掉就没了。", g_doc[i].name);
        if (MessageBoxW(g_hwnd, msg, L"BLC Studio", MB_YESNO | MB_ICONWARNING) != IDYES) return;
    }
    DestroyWindow(g_doc[i].ed);
    DestroyWindow(g_doc[i].ln);
    for (k = i; k < g_nd - 1; k++) g_doc[k] = g_doc[k + 1];
    g_nd--;
    if (g_nd == 0) { g_cur = -1; layout_all(); InvalidateRect(g_hwnd, NULL, TRUE); return; }
    show_doc(i >= g_nd ? g_nd - 1 : i);
}

static void update_title(int i)
{
    WCHAR t[300];
    if (i < 0 || i >= g_nd) {
        SetWindowTextW(g_hwnd, L"BLC Studio");
        return;
    }
    wsprintfW(t, L"%s%s — BLC Studio", g_doc[i].mod ? L"● " : L"", g_doc[i].name);
    SetWindowTextW(g_hwnd, t);
}

static int save_doc(int i, int ask)
{
    WCHAR text[2];
    (void)text;
    if (i < 0 || i >= g_nd) return 0;
    {
        int len;
        WCHAR *buf;
        GETTEXTLENGTHEX gtl;
        GETTEXTEX gt;
        int ok;
        gtl.flags = GTL_DEFAULT | GTL_PRECISE | GTL_NUMCHARS;
        gtl.codepage = 1200;
        len = (int)SendMessageW(g_doc[i].ed, EM_GETTEXTLENGTHEX, (WPARAM)&gtl, 0);
        /* 按 CRLF 存盘时每个换行会多出一个字符，缓冲区要留足 */
        buf = (WCHAR *)malloc(((size_t)len * 2 + 16) * sizeof(WCHAR));
        if (!buf) return 0;
        ZeroMemory(&gt, sizeof(gt));
        gt.cb = (DWORD)(((size_t)len * 2 + 16) * sizeof(WCHAR));
        /* GT_USECRLF：RichEdit 内部只存 CR，存盘必须让系统补成 CRLF，
           不然 Go、YAML 这些较真的编译器会直接报错 */
        gt.flags = GT_DEFAULT | GT_USECRLF;
        gt.codepage = 1200;
        SendMessageW(g_doc[i].ed, EM_GETTEXTEX, (WPARAM)&gt, (LPARAM)buf);
        if (ask) {
            WCHAR file[MAX_PATH];
            OPENFILENAMEW ofn;
            wcscpy(file, g_doc[i].path);
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = g_hwnd;
            ofn.lpstrFile = file;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"全部文件\0*.*\0";
            ofn.lpstrDefExt = L"txt";
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
            if (!GetSaveFileNameW(&ofn)) { free(buf); return 0; }
            wcscpy(g_doc[i].path, file);
            wcscpy(g_doc[i].name, base_of(file));
        }
        ok = write_text(g_doc[i].path, buf, g_hasBom);
        free(buf);
        if (ok) {
            g_doc[i].mod = 0;
            update_title(i);
            highlight(i);
        }
        return ok;
    }
}

/* ---------------- 资源管理器 ---------------- */

static WCHAR **g_paths = NULL;
static int g_npath = 0, g_cappath = 0;

static int add_path(const WCHAR *p)
{
    if (g_npath >= g_cappath) {
        g_cappath = g_cappath ? g_cappath * 2 : 64;
        g_paths = (WCHAR **)realloc(g_paths, (size_t)g_cappath * sizeof(WCHAR *));
    }
    g_paths[g_npath] = _wcsdup(p);
    return g_npath++;
}

static void free_paths(void)
{
    int i;
    for (i = 0; i < g_npath; i++) free(g_paths[i]);
    free(g_paths);
    g_paths = NULL;
    g_npath = g_cappath = 0;
}

typedef struct { WCHAR name[MAX_PATH]; int dir; } Entry;

static int cmp_entry(const void *a, const void *b)
{
    const Entry *x = (const Entry *)a, *y = (const Entry *)b;
    if (x->dir != y->dir) return y->dir - x->dir;
    return _wcsicmp(x->name, y->name);
}

static void fill_tree_dir(HTREEITEM parent, const WCHAR *dir, int depth, int *count)
{
    Entry *list = NULL;
    int n = 0, cap = 0, i;
    WIN32_FIND_DATAW fd;
    HANDLE h;
    WCHAR pat[MAX_PATH + 4];

    if (depth > 6 || *count > 800) return;
    wsprintfW(pat, L"%s\\*", dir);
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) continue;
        if (n >= cap) {
            cap = cap ? cap * 2 : 32;
            list = (Entry *)realloc(list, (size_t)cap * sizeof(Entry));
        }
        wcscpy(list[n].name, fd.cFileName);
        list[n].dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
        n++;
    } while (FindNextFileW(h, &fd) && n < 2000);
    FindClose(h);

    if (n > 0) qsort(list, (size_t)n, sizeof(Entry), cmp_entry);

    for (i = 0; i < n; i++) {
        WCHAR full[MAX_PATH];
        TVINSERTSTRUCTW tv;
        HTREEITEM it;
        if (!list[i].dir) {
            const WCHAR *nm = list[i].name;
            const WCHAR *dot = wcsrchr(nm, L'.');
            int ok = 0;
            if (dot) {
                if (_wcsicmp(dot, L".bl") == 0 || _wcsicmp(dot, L".c") == 0 ||
                    _wcsicmp(dot, L".cpp") == 0 || _wcsicmp(dot, L".cc") == 0 ||
                    _wcsicmp(dot, L".cxx") == 0 || _wcsicmp(dot, L".h") == 0 ||
                    _wcsicmp(dot, L".hpp") == 0 || _wcsicmp(dot, L".py") == 0 ||
                    _wcsicmp(dot, L".js") == 0 || _wcsicmp(dot, L".java") == 0 ||
                    _wcsicmp(dot, L".rs") == 0 || _wcsicmp(dot, L".go") == 0 ||
                    _wcsicmp(dot, L".cs") == 0 || _wcsicmp(dot, L".vb") == 0 ||
                    _wcsicmp(dot, L".fs") == 0 || _wcsicmp(dot, L".asm") == 0 ||
                    _wcsicmp(dot, L".f90") == 0 || _wcsicmp(dot, L".f95") == 0 ||
                    _wcsicmp(dot, L".html") == 0 || _wcsicmp(dot, L".htm") == 0 ||
                    _wcsicmp(dot, L".css") == 0 ||
                    _wcsicmp(dot, L".txt") == 0 || _wcsicmp(dot, L".md") == 0 ||
                    _wcsicmp(dot, L".json") == 0) ok = 1;
            }
            if (!ok) continue;
        }
        wsprintfW(full, L"%s\\%s", dir, list[i].name);
        ZeroMemory(&tv, sizeof(tv));
        tv.hParent = parent;
        tv.hInsertAfter = TVI_LAST;
        tv.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN;
        tv.item.pszText = list[i].name;
        tv.item.lParam = (LPARAM)add_path(full);
        tv.item.cChildren = list[i].dir ? 1 : 0;
        it = (HTREEITEM)SendMessageW(g_tree, TVM_INSERTITEMW, 0, (LPARAM)&tv);
        (*count)++;
        if (list[i].dir) fill_tree_dir(it, full, depth + 1, count);
    }
    free(list);
}

static void load_root(const WCHAR *dir)
{
    TVINSERTSTRUCTW tv;
    HTREEITEM root;
    int count = 0;

    wcscpy(g_root, dir);
    wcscpy(g_rootName, base_of(dir));
    if (!g_rootName[0]) wcscpy(g_rootName, dir);

    SendMessageW(g_tree, TVM_DELETEITEM, 0, (LPARAM)TVI_ROOT);
    free_paths();

    ZeroMemory(&tv, sizeof(tv));
    tv.hParent = TVI_ROOT;
    tv.hInsertAfter = TVI_LAST;
    tv.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN;
    tv.item.pszText = g_rootName;
    tv.item.lParam = (LPARAM)add_path(dir);
    tv.item.cChildren = 1;
    root = (HTREEITEM)SendMessageW(g_tree, TVM_INSERTITEMW, 0, (LPARAM)&tv);
    fill_tree_dir(root, dir, 0, &count);
    SendMessageW(g_tree, TVM_EXPAND, TVE_EXPAND, (LPARAM)root);
    InvalidateRect(g_hwnd, NULL, TRUE);
}

/* ---------------- 编译 ---------------- */

typedef struct {
    WCHAR cmd[4096];
    WCHAR src[MAX_PATH];
    WCHAR exe[MAX_PATH];
    HWND hwnd;
} Job;

static WCHAR *g_logbuf = NULL, *g_probbuf = NULL;
static int g_logcap = 0, g_probcap = 0;

static void bufcat(WCHAR **buf, int *cap, const WCHAR *s)
{
    int n = (int)wcslen(s);
    int cur = *buf ? (int)wcslen(*buf) : 0;
    if (cur + n + 2 > *cap) {
        int nc = (cur + n + 2) * 2;
        WCHAR *nb = (WCHAR *)realloc(*buf, (size_t)nc * sizeof(WCHAR));
        if (!nb) return;
        *buf = nb;
        *cap = nc;
    }
    memcpy(*buf + cur, s, ((size_t)n + 1) * sizeof(WCHAR));
}

static void out_append(const WCHAR *s)
{
    bufcat(&g_logbuf, &g_logcap, s);
    if (g_panelTab == 0) {
        int len = GetWindowTextLengthW(g_out);
        SendMessageW(g_out, EM_SETSEL, len, len);
        SendMessageW(g_out, EM_REPLACESEL, FALSE, (LPARAM)s);
        SendMessageW(g_out, EM_SETSEL, -1, -1);
        SendMessageW(g_out, EM_SCROLLCARET, 0, 0);
    }
}

static void prob_add(const WCHAR *s)
{
    bufcat(&g_probbuf, &g_probcap, s);
}

static void show_panel(void)
{
    SendMessageW(g_out, WM_SETTEXT, 0,
                 (LPARAM)(g_panelTab == 0 ? (g_logbuf ? g_logbuf : L"")
                                          : (g_probbuf ? g_probbuf : L"")));
    SendMessageW(g_out, EM_SETSEL, -1, -1);
    SendMessageW(g_out, EM_SCROLLCARET, 0, 0);
}

static DWORD slurp(const WCHAR *path, char **buf)
{
    HANDLE h;
    DWORD size, got = 0;
    char *m;
    h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    size = GetFileSize(h, NULL);
    m = (char *)malloc(size + 1);
    if (!m) { CloseHandle(h); return 0; }
    while (got < size) {
        DWORD n = 0;
        if (!ReadFile(h, m + got, size - got, &n, NULL) || n == 0) break;
        got += n;
    }
    m[got] = 0;
    CloseHandle(h);
    *buf = m;
    return got;
}

static unsigned __stdcall build_worker(void *param)
{
    Job *j = (Job *)param;
    WCHAR tmp[MAX_PATH], log[MAX_PATH];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa;
    HANDLE hf;
    DWORD code = 1;
    int ok;
    char *raw = NULL;
    WCHAR *wide = NULL;

    GetTempPathW(MAX_PATH, tmp);
    wsprintfW(log, L"%sblc_%lu.log", tmp, GetTickCount());
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;
    hf = CreateFileW(log, GENERIC_WRITE, 0, &sa, CREATE_ALWAYS, 0, NULL);

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hf;
    si.hStdError = hf;
    si.hStdInput = NULL;

    ZeroMemory(&pi, sizeof(pi));
    ok = CreateProcessW(NULL, j->cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    if (ok) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    if (hf != INVALID_HANDLE_VALUE) CloseHandle(hf);

    {
        DWORD n = slurp(log, &raw);
        if (raw) {
            int need = MultiByteToWideChar(CP_UTF8, 0, raw, (int)n, NULL, 0);
            int used;
            if (need <= 0) need = MultiByteToWideChar(CP_ACP, 0, raw, (int)n, NULL, 0);
            wide = (WCHAR *)malloc(((size_t)need + 2) * sizeof(WCHAR));
            used = MultiByteToWideChar(CP_UTF8, 0, raw, (int)n, wide, need);
            if (used <= 0) used = MultiByteToWideChar(CP_ACP, 0, raw, (int)n, wide, need);
            wide[used > 0 ? used : 0] = 0;
            free(raw);
        }
        DeleteFileW(log);
    }
    if (!wide) wide = (WCHAR *)calloc(1, sizeof(WCHAR));
    PostMessageW(j->hwnd, WM_APP_LOG, (WPARAM)code, (LPARAM)wide);
    free(j);
    return 0;
}

static void do_build(void)
{
    Job *j;
    HANDLE th;
    WCHAR blc[MAX_PATH], exe[MAX_PATH], base[MAX_PATH], dir[MAX_PATH], cmd[4096];
    const WCHAR *src;
    WCHAR *p;
    int i = g_cur;

    if (g_busy) return;
    if (i < 0) {
        MessageBoxW(g_hwnd, L"先打开一个源文件。", L"BLC Studio", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (g_doc[i].mod) save_doc(i, 0);
    src = g_doc[i].path;

    wsprintfW(blc, L"%s\\blc.exe", g_exeDir);
    if (GetFileAttributesW(blc) == INVALID_FILE_ATTRIBUTES) wcscpy(blc, L"blc.exe");

    no_ext(src, base);
    dir_of(src, dir);
    wsprintfW(exe, L"%s.exe", base);
    if (GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES) DeleteFileW(exe);

    cmd[0] = L'"';
    wcscpy(cmd + 1, blc);
    p = cmd + wcslen(cmd);
    wcscat(p, L"\" \"");
    wcscat(cmd, src);
    wcscat(cmd, L"\" -o \"");
    wcscat(cmd, exe);
    wcscat(cmd, L"\"");

    j = (Job *)calloc(1, sizeof(Job));
    if (!j) return;
    wcscpy(j->cmd, cmd);
    wcscpy(j->src, src);
    wcscpy(j->exe, exe);
    j->hwnd = g_hwnd;

    g_busy = 1;
    g_panelTab = 0;
    if (GetWindowTextLengthW(g_out) < 60) {
        SendMessageW(g_out, WM_SETTEXT, 0, (LPARAM)L"");
        if (g_logbuf) g_logbuf[0] = 0;
    }
    if (g_probbuf) g_probbuf[0] = 0;
    out_append(L"> ");
    out_append(cmd);
    out_append(L"\r\n");
    th = (HANDLE)_beginthreadex(NULL, 0, build_worker, j, 0, NULL);
    if (th) CloseHandle(th);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void do_run(void)
{
    if (!g_lastExe[0]) {
        MessageBoxW(g_hwnd, L"还没编出东西，先按 Ctrl+B 编一次。", L"BLC Studio", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (GetFileAttributesW(g_lastExe) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(g_hwnd, L"产物不见了，重新编一次。", L"BLC Studio", MB_OK | MB_ICONWARNING);
        return;
    }
    {
        WCHAR d[MAX_PATH];
        dir_of(g_lastExe, d);
        ShellExecuteW(NULL, L"open", g_lastExe, NULL, d, SW_SHOWNORMAL);
    }
}

/* ---------------- 菜单 ---------------- */

static void popup(int which)
{
    HMENU m = CreatePopupMenu();
    POINT pt;
    int cmd = 0;
    GetCursorPos(&pt);
    if (which == 0) {
        AppendMenuW(m, MF_STRING, IDM_NEW, L"新建\tCtrl+N");
        AppendMenuW(m, MF_STRING, IDM_OPENFILE, L"打开文件…\tCtrl+O");
        AppendMenuW(m, MF_STRING, IDM_OPENFOLDER, L"打开文件夹…");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_SAVE, L"保存\tCtrl+S");
        AppendMenuW(m, MF_STRING, IDM_SAVEAS, L"另存为…");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_CLOSETAB, L"关闭标签\tCtrl+W");
        AppendMenuW(m, MF_STRING, IDM_EXIT, L"退出");
    } else if (which == 1) {
        AppendMenuW(m, MF_STRING, IDM_UNDO, L"撤销\tCtrl+Z");
        AppendMenuW(m, MF_STRING, IDM_REDO, L"重做\tCtrl+Y");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_CUT, L"剪切\tCtrl+X");
        AppendMenuW(m, MF_STRING, IDM_COPY, L"复制\tCtrl+C");
        AppendMenuW(m, MF_STRING, IDM_PASTE, L"粘贴\tCtrl+V");
        AppendMenuW(m, MF_STRING, IDM_SELALL, L"全选\tCtrl+A");
    } else if (which == 2) {
        AppendMenuW(m, MF_STRING, IDM_BUILD, L"编译\tCtrl+B");
        AppendMenuW(m, MF_STRING, IDM_RUN, L"运行产物\tF5");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_OUTDIR, L"打开所在目录");
    } else {
        AppendMenuW(m, MF_STRING, IDM_ABOUT, L"关于 BLC Studio");
    }
    cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                              pt.x, pt.y, 0, g_hwnd, NULL);
    DestroyMenu(m);
    if (cmd) SendMessageW(g_hwnd, WM_COMMAND, (WPARAM)cmd, 0);
}

/* ---------------- 布局与绘制 ---------------- */

static int body_top(void) { return MENU_H + TAB_H; }
static int body_bottom(void) { RECT r; GetClientRect(g_hwnd, &r); return r.bottom - STATUS_H; }

static void layout_all(void)
{
    RECT r;
    int W, top, bot, panelY, edX, edW, edH;
    int i;
    GetClientRect(g_hwnd, &r);
    W = r.right;
    top = body_top();
    bot = r.bottom - STATUS_H;
    if (g_panelH > bot - top - 80) g_panelH = (bot - top) / 2;
    panelY = bot - g_panelH;

    edX = ACT_W + g_sideW;
    edW = W - edX;
    edH = panelY - top;
    if (edH < 40) edH = 40;

    MoveWindow(g_tree, ACT_W + 2, top + 26, g_sideW - 4, bot - top - 30, TRUE);
    MoveWindow(g_out, edX, panelY + 26, W - edX, g_panelH - 26, TRUE);

    for (i = 0; i < g_nd; i++) {
        MoveWindow(g_doc[i].ln, edX, top + 2, 60, edH - 4, TRUE);
        MoveWindow(g_doc[i].ed, edX + 60, top + 2, edW - 64, edH - 4, TRUE);
    }
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static void draw_menu(HDC dc, RECT *r)
{
    int x = 12, i;
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_ui);
    for (i = 0; i < 4; i++) {
        int w = text_w(dc, g_ui, g_menus[i], (int)wcslen(g_menus[i]));
        g_menuHit[i].x = x - 8;
        g_menuHit[i].w = w + 16;
        if (g_hoverMenu == i) {
            RECT hb = { x - 8, 3, x + w + 8, MENU_H - 3 };
            HBRUSH b = CreateSolidBrush(RGB(70, 70, 74));
            FillRect(dc, &hb, b);
            DeleteObject(b);
        }
        SetTextColor(dc, g_hoverMenu == i ? RGB(255, 255, 255) : RGB(204, 204, 204));
        TextOutW(dc, x, 7, g_menus[i], (int)wcslen(g_menus[i]));
        x += w + 26;
    }
    /* 右边标题 */
    {
        const WCHAR *t = L"BLC Studio";
        int w = text_w(dc, g_small, t, (int)wcslen(t));
        SetTextColor(dc, RGB(150, 150, 155));
        SelectObject(dc, g_small);
        TextOutW(dc, r->right - w - 16, 9, t, (int)wcslen(t));
    }
}

static void draw_tabs(HDC dc, RECT *r)
{
    int x = ACT_W + g_sideW, i;
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_ui);
    for (i = 0; i < g_nd; i++) {
        int tw = text_w(dc, g_ui, g_doc[i].name, (int)wcslen(g_doc[i].name)) + 34;
        RECT tr = { x, MENU_H, x + tw, MENU_H + TAB_H };
        if (i == g_cur) {
            FillRect(dc, &tr, bTabAct);
            {
                RECT ac = { x, MENU_H, x + tw, MENU_H + 2 };
                HBRUSH b = CreateSolidBrush(C_ACCENT);
                FillRect(dc, &ac, b);
                DeleteObject(b);
            }
        }
        SetTextColor(dc, i == g_cur ? RGB(255, 255, 255) : RGB(150, 150, 155));
        {
            WCHAR nm[160];
            if (g_doc[i].mod) wsprintfW(nm, L"● %s", g_doc[i].name);
            else wcscpy(nm, g_doc[i].name);
            TextOutW(dc, x + 12, MENU_H + 9, nm, (int)wcslen(nm));
        }
        SetTextColor(dc, RGB(140, 140, 145));
        TextOutW(dc, x + tw - 18, MENU_H + 8, L"×", 1);
        x += tw;
    }
}

static void draw_activity(HDC dc, RECT *r)
{
    int i, y = body_top();
    HPEN pen;
    for (i = 0; i < 3; i++) {
        RECT a = { 0, y + i * 44, ACT_W, y + i * 44 + 44 };
        if (i == g_actSel) {
            HBRUSH b = CreateSolidBrush(RGB(44, 44, 46));
            FillRect(dc, &a, b);
            DeleteObject(b);
        }
        if (i == g_actSel) {
            RECT ac = { 0, y + i * 44, 2, y + i * 44 + 44 };
            HBRUSH b = CreateSolidBrush(RGB(255, 255, 255));
            FillRect(dc, &ac, b);
            DeleteObject(b);
        }
    }
    pen = CreatePen(PS_SOLID, 2, g_actSel == 0 ? RGB(255, 255, 255) : RGB(150, 150, 155));
    SelectObject(dc, pen);
    /* 资源管理器：两页 */
    {
        int cx = ACT_W / 2, cy = body_top() + 20;
        MoveToEx(dc, cx - 7, cy - 8, NULL); LineTo(dc, cx + 3, cy - 8);
        LineTo(dc, cx + 7, cy - 4); LineTo(dc, cx + 7, cy + 8);
        LineTo(dc, cx - 7, cy + 8); LineTo(dc, cx - 7, cy - 8);
        MoveToEx(dc, cx - 10, cy - 4, NULL); LineTo(dc, cx - 10, cy + 11);
        LineTo(dc, cx + 3, cy + 11);
    }
    DeleteObject(pen);
    pen = CreatePen(PS_SOLID, 2, g_actSel == 1 ? RGB(255, 255, 255) : RGB(150, 150, 155));
    SelectObject(dc, pen);
    /* 编译：三角 */
    {
        int cx = ACT_W / 2, cy = body_top() + 44 + 22;
        MoveToEx(dc, cx - 6, cy - 8, NULL);
        LineTo(dc, cx + 8, cy);
        LineTo(dc, cx - 6, cy + 8);
        LineTo(dc, cx - 6, cy - 8);
    }
    DeleteObject(pen);
    pen = CreatePen(PS_SOLID, 2, g_actSel == 2 ? RGB(255, 255, 255) : RGB(150, 150, 155));
    SelectObject(dc, pen);
    /* 帮助：圆圈问号 */
    {
        int cx = ACT_W / 2, cy = body_top() + 88 + 22;
        int w;
        HFONT old = (HFONT)SelectObject(dc, g_ui);
        Ellipse(dc, cx - 9, cy - 8, cx + 9, cy + 10);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, g_actSel == 2 ? RGB(255, 255, 255) : RGB(150, 150, 155));
        w = text_w(dc, g_ui, L"?", 1);
        TextOutW(dc, cx - w / 2, cy - 8, L"?", 1);
        SelectObject(dc, old);
    }
    DeleteObject(pen);
    (void)r;
}

static void draw_panel(HDC dc, RECT *r, int x0)
{
    int bot = r->bottom - STATUS_H;
    int py = bot - g_panelH;
    RECT strip = { x0, py, r->right, py + 26 };
    const WCHAR *tabs[2] = { L"输出", L"问题" };
    int i, x = x0 + 12;

    FillRect(dc, &strip, bTab);
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_ui);
    for (i = 0; i < 2; i++) {
        int w = text_w(dc, g_ui, tabs[i], (int)wcslen(tabs[i]));
        if (i == g_panelTab) {
            RECT u = { x - 8, py + 22, x + w + 8, py + 24 };
            HBRUSH b = CreateSolidBrush(C_ACCENT);
            FillRect(dc, &u, b);
            DeleteObject(b);
        }
        SetTextColor(dc, i == g_panelTab ? RGB(255, 255, 255) : RGB(150, 150, 155));
        TextOutW(dc, x, py + 5, tabs[i], (int)wcslen(tabs[i]));
        x += w + 26;
    }
    if (g_busy) {
        const WCHAR *s = L"● 编译中";
        int w = text_w(dc, g_small, s, (int)wcslen(s));
        SelectObject(dc, g_small);
        SetTextColor(dc, RGB(220, 180, 90));
        TextOutW(dc, r->right - w - 16, py + 7, s, (int)wcslen(s));
    }
}

static void draw_status(HDC dc, RECT *r)
{
    RECT s = { 0, r->bottom - STATUS_H, r->right, r->bottom };
    WCHAR left[200], right[200];
    int i = g_cur;
    int ln = 0, col = 0;

    FillRect(dc, &s, bStatus);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));

    if (i >= 0) {
        DWORD sel;
        int pos, lineidx;
        SendMessageW(g_doc[i].ed, EM_GETSEL, (WPARAM)&sel, 0);
        pos = (int)LOWORD(sel);
        lineidx = (int)SendMessageW(g_doc[i].ed, EM_EXLINEFROMCHAR, 0, pos);
        ln = lineidx + 1;
        col = pos - (int)SendMessageW(g_doc[i].ed, EM_LINEINDEX, lineidx, 0) + 1;
    }
    wsprintfW(left, L"%s   BLC %s", g_busy ? L"编译中…" : L"就绪", L"1.2.0");
    SelectObject(dc, g_ui);
    TextOutW(dc, 10, r->bottom - STATUS_H + 3, left, (int)wcslen(left));

    if (i >= 0) {
        const WCHAR *ext = wcsrchr(g_doc[i].path, L'.');
        wsprintfW(right, L"行 %d, 列 %d    %s    UTF-8", ln, col, ext ? ext + 1 : L"-");
        {
            int w = text_w(dc, g_ui, right, (int)wcslen(right));
            TextOutW(dc, r->right - w - 12, r->bottom - STATUS_H + 3, right, (int)wcslen(right));
        }
    }
}

static void paint_all(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT r;
    int top, bot, panelY;
    GetClientRect(h, &r);
    top = body_top();
    bot = r.bottom - STATUS_H;
    panelY = bot - g_panelH;

    /* 底 */
    FillRect(dc, &r, bEdit);

    /* 菜单栏 */
    {
        RECT b = { 0, 0, r.right, MENU_H };
        FillRect(dc, &b, bTitle);
        draw_menu(dc, &r);
    }
    /* 标签栏 */
    {
        RECT b = { 0, MENU_H, r.right, MENU_H + TAB_H };
        FillRect(dc, &b, bTab);
        draw_tabs(dc, &r);
    }
    /* 活动条 */
    {
        RECT b = { 0, top, ACT_W, bot };
        FillRect(dc, &b, bAct);
        draw_activity(dc, &r);
    }
    /* 侧栏 */
    {
        RECT b = { ACT_W, top, ACT_W + g_sideW, bot };
        FillRect(dc, &b, bSide);
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, g_small);
        SetTextColor(dc, RGB(187, 187, 187));
        TextOutW(dc, ACT_W + 12, top + 6, g_rootName[0] ? g_rootName : L"资源管理器",
                 (int)wcslen(g_rootName[0] ? g_rootName : L"资源管理器"));
    }
    /* 面板条 */
    {
        RECT b = { ACT_W + g_sideW, panelY, r.right, bot };
        FillRect(dc, &b, bEdit);
        draw_panel(dc, &r, ACT_W + g_sideW);
    }
    /* 分隔线 */
    {
        RECT v = { ACT_W + g_sideW - 1, top, ACT_W + g_sideW, bot };
        RECT hz = { ACT_W + g_sideW, panelY - 1, r.right, panelY };
        FillRect(dc, &v, bLine);
        FillRect(dc, &hz, bLine);
    }
    /* 输出占位 */
    if (g_nd >= 0 && GetWindowTextLengthW(g_out) == 0) {
        const WCHAR *hint = L"编译日志会出现在这里。Ctrl+B 编译，F5 运行产物。";
        RECT pr = { ACT_W + g_sideW, panelY + 26, r.right, bot };
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, g_ui);
        SetTextColor(dc, RGB(80, 80, 85));
        TextOutW(dc, pr.left + 16, pr.top + 10, hint, (int)wcslen(hint));
    }
    /* 空编辑区提示 */
    if (g_nd == 0) {
        const WCHAR *t1 = L"BLC Studio";
        const WCHAR *t2 = L"Ctrl+O 打开文件    Ctrl+B 编译    F5 运行";
        int w;
        SelectObject(dc, g_title);
        w = text_w(dc, g_title, t1, (int)wcslen(t1));
        SetTextColor(dc, RGB(70, 70, 74));
        TextOutW(dc, (ACT_W + g_sideW + r.right) / 2 - w / 2, (top + panelY) / 2 - 40, t1, (int)wcslen(t1));
        SelectObject(dc, g_ui);
        w = text_w(dc, g_ui, t2, (int)wcslen(t2));
        SetTextColor(dc, RGB(62, 62, 66));
        TextOutW(dc, (ACT_W + g_sideW + r.right) / 2 - w / 2, (top + panelY) / 2 + 2, t2, (int)wcslen(t2));
    }

    draw_status(dc, &r);
    EndPaint(h, &ps);
}

/* ---------------- 交互 ---------------- */

static int hit_tab(int x, int y, int *closeIt)
{
    int tx = ACT_W + g_sideW, i;
    HDC dc = GetDC(g_hwnd);
    *closeIt = 0;
    if (y < MENU_H || y > MENU_H + TAB_H) { ReleaseDC(g_hwnd, dc); return -1; }
    for (i = 0; i < g_nd; i++) {
        int tw = text_w(dc, g_ui, g_doc[i].name, (int)wcslen(g_doc[i].name)) + 34;
        if (x >= tx && x < tx + tw) {
            if (x >= tx + tw - 26) *closeIt = 1;
            ReleaseDC(g_hwnd, dc);
            return i;
        }
        tx += tw;
    }
    ReleaseDC(g_hwnd, dc);
    return -1;
}

static void do_openfile(void)
{
    WCHAR file[MAX_PATH] = L"";
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = L"B.L. 及源码\0*.bl;*.c;*.cpp;*.cc;*.cxx;*.h;*.hpp;*.py;*.js;*.java;*.rs;*.go;*.cs;*.vb;*.fs;*.asm;*.f90;*.f95;*.html;*.htm;*.css\0"
                      L"全部文件\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) open_path(file);
}

static void do_openfolder(void)
{
    BROWSEINFOW bi;
    LPITEMIDLIST pidl;
    WCHAR dir[MAX_PATH];
    ZeroMemory(&bi, sizeof(bi));
    bi.hwndOwner = g_hwnd;
    bi.lpszTitle = L"选一个文件夹当工作区";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    if (SHGetPathFromIDListW(pidl, dir)) load_root(dir);
    CoTaskMemFree(pidl);
}

static void do_new(void)
{
    WCHAR tmp[MAX_PATH], file[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    wsprintfW(file, L"%s新建.bl", tmp);
    {
        HANDLE h = CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            const char *seed = "印(\"你好，B.L.\");\n";
            DWORD w;
            WriteFile(h, seed, (DWORD)strlen(seed), &w, NULL);
            CloseHandle(h);
        }
    }
    open_path(file);
}

static void on_command(int id)
{
    switch (id) {
    case IDM_OPENFILE: do_openfile(); break;
    case IDM_OPENFOLDER: do_openfolder(); break;
    case IDM_NEW: do_new(); break;
    case IDM_SAVE: if (g_cur >= 0) save_doc(g_cur, 0); break;
    case IDM_SAVEAS: if (g_cur >= 0) save_doc(g_cur, 1); break;
    case IDM_CLOSETAB: close_doc(g_cur); break;
    case IDM_EXIT: PostMessageW(g_hwnd, WM_CLOSE, 0, 0); break;
    case IDM_UNDO: if (g_cur >= 0) SendMessageW(g_doc[g_cur].ed, EM_UNDO, 0, 0); break;
    case IDM_REDO: if (g_cur >= 0) SendMessageW(g_doc[g_cur].ed, EM_REDO, 0, 0); break;
    case IDM_CUT: if (g_cur >= 0) SendMessageW(g_doc[g_cur].ed, WM_CUT, 0, 0); break;
    case IDM_COPY: if (g_cur >= 0) SendMessageW(g_doc[g_cur].ed, WM_COPY, 0, 0); break;
    case IDM_PASTE: if (g_cur >= 0) SendMessageW(g_doc[g_cur].ed, WM_PASTE, 0, 0); break;
    case IDM_SELALL: if (g_cur >= 0) SendMessageW(g_doc[g_cur].ed, EM_SETSEL, 0, -1); break;
    case IDM_BUILD: do_build(); break;
    case IDM_RUN: do_run(); break;
    case IDM_OUTDIR:
        if (g_cur >= 0) {
            WCHAR d[MAX_PATH];
            dir_of(g_doc[g_cur].path, d);
            ShellExecuteW(NULL, L"open", d, NULL, NULL, SW_SHOWNORMAL);
        }
        break;
    case IDM_ABOUT:
        MessageBoxW(g_hwnd,
            L"BLC Studio 1.2.0\n\n"
            L"blc 的图形前端。吃 .bl .c .cpp .py .js .java .rs .go .cs .vb .fs .asm .f90 .html。\n"
            L"Ctrl+B 编译，F5 运行，Ctrl+S 保存。\n"
            L"纯 Win32 + C99 手写，无第三方库。",
            L"关于", MB_OK | MB_ICONINFORMATION);
        break;
    }
}

static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        g_hwnd = h;
        g_ui = mkfont(L"Microsoft YaHei UI", 9, 0);
        g_mono = mkfont(L"Consolas", 11, 0);
        g_small = mkfont(L"Microsoft YaHei UI", 8, 0);
        g_title = mkfont(L"Microsoft YaHei UI", 22, 0);
        bEdit = CreateSolidBrush(C_EDIT);
        bSide = CreateSolidBrush(C_SIDE);
        bTitle = CreateSolidBrush(C_TITLE);
        bTab = CreateSolidBrush(C_TAB);
        bTabAct = CreateSolidBrush(C_TABACT);
        bStatus = CreateSolidBrush(C_STATUS);
        bAct = CreateSolidBrush(C_ACT);
        bLine = CreateSolidBrush(C_LINE);

        g_tree = CreateWindowExW(0, WC_TREEVIEWW, L"",
                                 WS_CHILD | WS_VISIBLE | TVS_HASLINES | TVS_HASBUTTONS |
                                 TVS_LINESATROOT | TVS_SHOWSELALWAYS,
                                 0, 0, 10, 10, h, NULL, NULL, NULL);
        SendMessageW(g_tree, WM_SETFONT, (WPARAM)g_ui, TRUE);
        SetWindowTheme(g_tree, L"DarkMode_Explorer", NULL);
        TreeView_SetBkColor(g_tree, C_SIDE);
        TreeView_SetTextColor(g_tree, RGB(204, 204, 204));
        TreeView_SetLineColor(g_tree, RGB(70, 70, 70));

        g_out = CreateWindowExW(0, MSFTEDIT_CLASS, L"",
                                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
                                ES_READONLY | ES_AUTOVSCROLL,
                                0, 0, 10, 10, h, (HMENU)(INT_PTR)9001, NULL, NULL);
        SendMessageW(g_out, WM_SETFONT, (WPARAM)g_mono, TRUE);
        SendMessageW(g_out, EM_SETBKGNDCOLOR, 0, (LPARAM)C_EDIT);
        SetWindowTheme(g_out, L"DarkMode_Explorer", NULL);

        SendMessageW(g_out, WM_SETTEXT, 0,
                     (LPARAM)L"编译日志会出现在这里。Ctrl+B 编译，F5 运行产物。\r\n");
        bufcat(&g_logbuf, &g_logcap, L"编译日志会出现在这里。Ctrl+B 编译，F5 运行产物。\r\n");
        layout_all();
        DragAcceptFiles(h, TRUE);
        return 0;

    case WM_SIZE:
        layout_all();
        return 0;

    case WM_PAINT:
        paint_all(h);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = 720;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = 460;
        return 0;

    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (g_drag == 1) {
            RECT r;
            GetClientRect(h, &r);
            g_sideW = x - ACT_W;
            if (g_sideW < 150) g_sideW = 150;
            if (g_sideW > r.right - 400) g_sideW = r.right - 400;
            layout_all();
            return 0;
        }
        if (g_drag == 2) {
            RECT r;
            GetClientRect(h, &r);
            g_panelH = (r.bottom - STATUS_H) - y;
            if (g_panelH < 60) g_panelH = 60;
            if (g_panelH > r.bottom - body_top() - 100) g_panelH = r.bottom - body_top() - 100;
            layout_all();
            return 0;
        }
        {
            int old = g_hoverMenu, i;
            g_hoverMenu = -1;
            if (y < MENU_H) {
                for (i = 0; i < 4; i++)
                    if (x >= g_menuHit[i].x && x < g_menuHit[i].x + g_menuHit[i].w) g_hoverMenu = i;
            }
            if (old != g_hoverMenu) InvalidateRect(h, NULL, FALSE);
        }
        return 0;
    }

    case WM_SETCURSOR: {
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(h, &p);
        if (abs(p.x - (ACT_W + g_sideW)) < 4 && p.y > body_top() && p.y < body_bottom()) {
            SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
            return TRUE;
        }
        if (abs(p.y - (body_bottom() - g_panelH)) < 4) {
            SetCursor(LoadCursorW(NULL, IDC_SIZENS));
            return TRUE;
        }
        break;
    }

    case WM_LBUTTONDOWN: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        int i, closeIt;
        if (y < MENU_H) {
            for (i = 0; i < 4; i++) {
                if (x >= g_menuHit[i].x && x < g_menuHit[i].x + g_menuHit[i].w) {
                    g_hoverMenu = i;
                    InvalidateRect(h, NULL, FALSE);
                    popup(i);
                    g_hoverMenu = -1;
                    InvalidateRect(h, NULL, FALSE);
                    return 0;
                }
            }
            return 0;
        }
        i = hit_tab(x, y, &closeIt);
        if (i >= 0) {
            if (closeIt) close_doc(i);
            else show_doc(i);
            return 0;
        }
        if (x < ACT_W && y > body_top() && y < body_bottom()) {
            int idx = (y - body_top()) / 44;
            if (idx == 0) { g_actSel = 0; SetFocus(g_tree); }
            else if (idx == 1) { g_actSel = 1; do_build(); }
            else if (idx == 2) { g_actSel = 2; on_command(IDM_ABOUT); }
            InvalidateRect(h, NULL, FALSE);
            return 0;
        }
        if (abs(x - (ACT_W + g_sideW)) < 4 && y > body_top() && y < body_bottom()) {
            g_drag = 1;
            SetCapture(h);
            return 0;
        }
        if (abs(y - (body_bottom() - g_panelH)) < 4 && x > ACT_W + g_sideW) {
            g_drag = 2;
            SetCapture(h);
            return 0;
        }
        if (y > body_bottom() - g_panelH && y < body_bottom() - g_panelH + 26 && x > ACT_W + g_sideW) {
            HDC dc = GetDC(h);
            int px = ACT_W + g_sideW + 12, k;
            const WCHAR *tabs[2] = { L"输出", L"问题" };
            SelectObject(dc, g_ui);
            for (k = 0; k < 2; k++) {
                int w = text_w(dc, g_ui, tabs[k], (int)wcslen(tabs[k]));
                if (x >= px - 6 && x < px + w + 6) { g_panelTab = k; show_panel(); break; }
                px += w + 26;
            }
            ReleaseDC(h, dc);
            InvalidateRect(h, NULL, FALSE);
            return 0;
        }
        return 0;
    }

    case WM_LBUTTONUP:
        if (g_drag) { g_drag = 0; ReleaseCapture(); }
        return 0;

    case WM_DROPFILES: {
        HDROP d = (HDROP)wp;
        UINT n = DragQueryFileW(d, 0xFFFFFFFF, NULL, 0);
        UINT i;
        for (i = 0; i < n && i < 4; i++) {
            WCHAR f[MAX_PATH];
            DragQueryFileW(d, i, f, MAX_PATH);
            if (GetFileAttributesW(f) & FILE_ATTRIBUTE_DIRECTORY) load_root(f);
            else open_path(f);
        }
        DragFinish(d);
        return 0;
    }

    case WM_NOTIFY: {
        LPNMHDR nh = (LPNMHDR)lp;
        if (nh->code == TVN_ITEMEXPANDED) { InvalidateRect(h, NULL, FALSE); }
        if (nh->code == NM_DBLCLK) {
            if (nh->hwndFrom == g_tree) {
                TVITEMW it;
                HTREEITEM sel = (HTREEITEM)SendMessageW(g_tree, TVM_GETNEXTITEM, TVGN_CARET, 0);
                WCHAR full[MAX_PATH];
                it.mask = TVIF_PARAM;
                it.hItem = sel;
                if (sel && SendMessageW(g_tree, TVM_GETITEMW, 0, (LPARAM)&it)) {
                    int idx = (int)it.lParam;
                    if (idx >= 0 && idx < g_npath) {
                        wcscpy(full, g_paths[idx]);
                        if (!(GetFileAttributesW(full) & FILE_ATTRIBUTE_DIRECTORY)) open_path(full);
                    }
                }
            }
        }
        if (nh->code == TVN_KEYDOWN) {
            LPNMTVKEYDOWN kd = (LPNMTVKEYDOWN)lp;
            if (kd->wVKey == VK_RETURN) {
                TVITEMW it;
                HTREEITEM sel = (HTREEITEM)SendMessageW(g_tree, TVM_GETNEXTITEM, TVGN_CARET, 0);
                WCHAR full[MAX_PATH];
                it.mask = TVIF_PARAM;
                it.hItem = sel;
                if (sel && SendMessageW(g_tree, TVM_GETITEMW, 0, (LPARAM)&it)) {
                    int idx = (int)it.lParam;
                    if (idx >= 0 && idx < g_npath) {
                        wcscpy(full, g_paths[idx]);
                        if (!(GetFileAttributesW(full) & FILE_ATTRIBUTE_DIRECTORY)) open_path(full);
                    }
                }
            }
        }
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (lp && code == EN_CHANGE && !g_loading) {
            int i;
            for (i = 0; i < g_nd; i++) {
                if ((HWND)lp == g_doc[i].ed) {
                    if (!g_doc[i].mod) { g_doc[i].mod = 1; update_title(i); }
                    fill_ln(i);
                    InvalidateRect(h, NULL, FALSE);
                    break;
                }
            }
            return 0;
        }
        if (lp && code == EN_SELCHANGE) {
            RECT r;
            GetClientRect(h, &r);
            {
                RECT st = { 0, r.bottom - STATUS_H, r.right, r.bottom };
                InvalidateRect(h, &st, FALSE);
            }
            return 0;
        }
        if (lp && code == EN_VSCROLL) {
            int i;
            for (i = 0; i < g_nd; i++) if ((HWND)lp == g_doc[i].ed) sync_ln(i);
            return 0;
        }
        on_command(id);
        return 0;
    }

    case WM_APP_LOG: {
        WCHAR *text = (WCHAR *)lp;
        WCHAR tail[200];
        if (text) {
            out_append(text);
            if (wp != 0) {
                WCHAR *q = text;
                while (q && *q) {
                    WCHAR *e = wcschr(q, L'\n');
                    WCHAR line[600];
                    int n;
                    if (e) n = (int)(e - q); else n = (int)wcslen(q);
                    if (n > 500) n = 500;
                    wcsncpy(line, q, (size_t)n);
                    line[n] = 0;
                    if (wcsstr(line, L"错误") || wcsstr(line, L"error") ||
                        wcsstr(line, L"fatal") || wcsstr(line, L"undefined"))
                        prob_add(line);
                    if (e) prob_add(L"\r\n");
                    q = e ? e + 1 : NULL;
                }
            }
            free(text);
        }
        if (wp == 0) {
            /* 找产物 */
            int i = g_cur;
            if (i >= 0) {
                WCHAR base[MAX_PATH], exe[MAX_PATH];
                no_ext(g_doc[i].path, base);
                wsprintfW(exe, L"%s.exe", base);
                if (GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES) {
                    wcscpy(g_lastExe, exe);
                    wsprintfW(tail, L"\r\n[成功] 产物：%s\r\n\r\n", exe);
                } else {
                    wcscpy(tail, L"\r\n[失败] 没生成 exe\r\n\r\n");
                }
            } else {
                wcscpy(tail, L"\r\n[完成]\r\n\r\n");
            }
            out_append(tail);
        } else {
            out_append(L"\r\n[失败] 看上面的报错\r\n\r\n");
        }
        g_busy = 0;
        if (g_panelTab == 1) show_panel();
        InvalidateRect(h, NULL, TRUE);
        return 0;
    }

    case WM_CLOSE: {
        int i;
        for (i = 0; i < g_nd; i++) {
            if (g_doc[i].mod) {
                if (MessageBoxW(h, L"还有没保存的文件，真要退出？", L"BLC Studio",
                                MB_YESNO | MB_ICONWARNING) != IDYES) return 0;
                break;
            }
        }
        DestroyWindow(h);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR cmdline, int show)
{
    WCHAR self[MAX_PATH];
    MSG msg;
    WNDCLASSEXW wc;
    HWND h;
    HACCEL acc;
    ACCEL a[10];
    int na = 0;
    INITCOMMONCONTROLSEX icc;
    (void)prev;

    LoadLibraryW(L"msftedit.dll");

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TREEVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    GetModuleFileNameW(NULL, self, MAX_PATH);
    dir_of(self, g_exeDir);

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wndproc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"BLCStudioWnd";
    wc.hbrBackground = NULL;
    RegisterClassExW(&wc);

    a[na].fVirt = FCONTROL | FVIRTKEY; a[na].key = 'O'; a[na++].cmd = IDM_OPENFILE;
    a[na].fVirt = FCONTROL | FVIRTKEY; a[na].key = 'S'; a[na++].cmd = IDM_SAVE;
    a[na].fVirt = FCONTROL | FVIRTKEY; a[na].key = 'N'; a[na++].cmd = IDM_NEW;
    a[na].fVirt = FCONTROL | FVIRTKEY; a[na].key = 'B'; a[na++].cmd = IDM_BUILD;
    a[na].fVirt = FCONTROL | FVIRTKEY; a[na].key = 'W'; a[na++].cmd = IDM_CLOSETAB;
    a[na].fVirt = FVIRTKEY; a[na].key = VK_F5; a[na++].cmd = IDM_RUN;
    acc = CreateAcceleratorTableW(a, na);

    h = CreateWindowExW(0, L"BLCStudioWnd", L"BLC Studio", WS_OVERLAPPEDWINDOW,
                        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 720, NULL, NULL, inst, NULL);
    {
        BOOL dark = TRUE;
        DwmSetWindowAttribute(h, 20, &dark, sizeof(dark));
        DwmSetWindowAttribute(h, 19, &dark, sizeof(dark));
    }
    ShowWindow(h, show);
    UpdateWindow(h);

    if (cmdline && cmdline[0]) {
        WCHAR path[MAX_PATH];
        WCHAR *p = cmdline;
        if (*p == L'"') {
            p++;
            wcsncpy(path, p, MAX_PATH - 1);
            path[MAX_PATH - 1] = 0;
            {
                WCHAR *q = wcschr(path, L'"');
                if (q) *q = 0;
            }
        } else {
            wcsncpy(path, p, MAX_PATH - 1);
            path[MAX_PATH - 1] = 0;
        }
        if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) {
            WCHAR d[MAX_PATH];
            dir_of(path, d);
            load_root(d);
            open_path(path);
        }
    }

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!TranslateAcceleratorW(h, acc, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return 0;
}










