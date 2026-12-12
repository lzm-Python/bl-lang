/* B.L. 工作台 —— blc 的图形前端
 * 纯 Win32 + C99，无第三方库。调 blc.exe 干活，自己只负责界面和日志。
 */

#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <process.h>
#include <wchar.h>

#define WM_APP_LOG  (WM_APP + 1)
#define WM_APP_DONE (WM_APP + 2)

#define ID_SRC        1001
#define ID_OUT        1002
#define ID_BROWSE1    1003
#define ID_BROWSE2    1004
#define ID_EDIT_LOG   1005
#define ID_BUILD      1006
#define ID_RUN        1007
#define ID_OPEN       1008
#define ID_BUNDLE     1009
#define ID_STATUS     1010
#define ID_SRC_LBL    1011
#define ID_OUT_LBL    1012

static HWND g_head;
static HWND g_src, g_out, g_log, g_status, g_chk;
static HWND g_btnBuild, g_btnRun, g_btnOpen, g_b1, g_b2;
static HWND g_lbl1, g_lbl2;
static HFONT g_font, g_mono, g_title;
static HBRUSH g_brBg, g_brHdr, g_brWhite;
static int g_busy = 0;
static WCHAR g_exeDir[MAX_PATH];
static WCHAR g_lastOut[MAX_PATH];

/* ---------- 小工具 ---------- */

static void get_dir(const WCHAR *path, WCHAR *dir)
{
    WCHAR *p;
    wcscpy(dir, path);
    p = wcsrchr(dir, L'\\');
    if (p) *p = 0;
}

static int has_ext(const WCHAR *p, const WCHAR *e)
{
    const WCHAR *d = wcsrchr(p, L'.');
    return d && _wcsicmp(d, e) == 0;
}

static void strip_ext(const WCHAR *in, WCHAR *out)
{
    WCHAR *d;
    wcscpy(out, in);
    d = wcsrchr(out, L'.');
    if (d && d != out) *d = 0;
}

static void set_status(const WCHAR *s)
{
    SetWindowTextW(g_status, s);
}

static void log_append(const WCHAR *s)
{
    int len = GetWindowTextLengthW(g_log);
    SendMessageW(g_log, EM_SETSEL, len, len);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, (LPARAM)s);
    SendMessageW(g_log, EM_SETSEL, -1, -1);
    SendMessageW(g_log, EM_SCROLLCARET, 0, 0);
}

static void set_busy(int b)
{
    g_busy = b;
    EnableWindow(g_btnBuild, !b);
    EnableWindow(g_btnRun, !b && g_lastOut[0]);
    EnableWindow(g_b1, !b);
    EnableWindow(g_b2, !b);
    EnableWindow(g_src, !b);
    EnableWindow(g_out, !b);
    InvalidateRect(g_btnBuild, NULL, TRUE);
    InvalidateRect(g_btnRun, NULL, TRUE);
}

/* ---------- 编译线程 ---------- */

typedef struct {
    HWND hwnd;
    WCHAR cmd[4096];
    WCHAR out[MAX_PATH];
} Job;

static DWORD read_all(const WCHAR *path, char **buf)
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

static unsigned __stdcall worker(void *param)
{
    Job *j = (Job *)param;
    WCHAR tmp[MAX_PATH], tmpFile[MAX_PATH];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    SECURITY_ATTRIBUTES sa;
    HANDLE hf;
    DWORD code = 1;
    int ok;
    char *raw = NULL;
    WCHAR *wide = NULL;

    GetTempPathW(MAX_PATH, tmp);
    wsprintfW(tmpFile, L"%sblui_%lu.txt", tmp, GetTickCount());

    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;
    hf = CreateFileW(tmpFile, GENERIC_WRITE, 0, &sa, CREATE_ALWAYS, 0, NULL);

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hf;
    si.hStdError = hf;
    si.hStdInput = NULL;

    ZeroMemory(&pi, sizeof(pi));
    ok = CreateProcessW(NULL, j->cmd, NULL, NULL, TRUE,
                        CREATE_NO_WINDOW, NULL, g_exeDir, &si, &pi);
    if (ok) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    if (hf != INVALID_HANDLE_VALUE) CloseHandle(hf);

    {
        DWORD n = read_all(tmpFile, &raw);
        if (raw) {
            int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw, (int)n, NULL, 0);
            if (need <= 0)
                need = MultiByteToWideChar(CP_ACP, 0, raw, (int)n, NULL, 0);
            wide = (WCHAR *)malloc((need + 2) * sizeof(WCHAR));
            if (wide) {
                int used = MultiByteToWideChar(need > 0 ? CP_UTF8 : CP_ACP, 0, raw, (int)n, wide, need);
                if (used <= 0) {
                    used = MultiByteToWideChar(CP_ACP, 0, raw, (int)n, wide, need);
                }
                wide[used] = 0;
                wcscat(wide, L"\r\n");
            }
            free(raw);
        }
        DeleteFileW(tmpFile);
        if (!ok) {
            if (!wide) wide = (WCHAR *)malloc(200 * sizeof(WCHAR));
            if (wide) wsprintfW(wide, L"启动 blc 失败，错误码 %lu\r\n", GetLastError());
        }
        if (!wide) wide = (WCHAR *)calloc(1, sizeof(WCHAR));
    }

    if (code == 0 && j->out[0]) {
        wcscpy(g_lastOut, j->out);
    }
    PostMessageW(j->hwnd, WM_APP_LOG, code, (LPARAM)wide);
    free(j);
    return 0;
}

/* ---------- 动作 ---------- */

static void browse_src(void)
{
    WCHAR file[MAX_PATH] = L"";
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.hwndOwner = g_src ? GetParent(g_src) : NULL;
    ofn.lpstrFilter = L"B.L. 及多语言源码\0*.bl;*.c;*.py;*.js;*.java\0"
                      L"B.L. 程序 (*.bl)\0*.bl\0"
                      L"C 源码 (*.c)\0*.c\0"
                      L"Python (*.py)\0*.py\0"
                      L"JavaScript (*.js)\0*.js\0"
                      L"Java (*.java)\0*.java\0"
                      L"全部文件\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"选要编译的源文件";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (!GetOpenFileNameW(&ofn)) return;
    SetWindowTextW(g_src, file);

    {
        WCHAR base[MAX_PATH], dir[MAX_PATH], guess[MAX_PATH];
        strip_ext(file, base);
        get_dir(file, dir);
        {
            WCHAR *name = wcsrchr(base, L'\\');
            name = name ? name + 1 : base;
            wsprintfW(guess, L"%s\\%s.exe", dir, name);
        }
        SetWindowTextW(g_out, guess);
    }
    EnableWindow(g_btnRun, g_lastOut[0] != 0);
}

static void browse_out(void)
{
    WCHAR file[MAX_PATH];
    OPENFILENAMEW ofn;
    GetWindowTextW(g_out, file, MAX_PATH);
    if (!file[0]) wcscpy(file, L"输出.exe");
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.hwndOwner = g_out ? GetParent(g_out) : NULL;
    ofn.lpstrFilter = L"可执行文件 (*.exe)\0*.exe\0全部文件\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"输出到哪";
    ofn.lpstrDefExt = L"exe";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileNameW(&ofn)) return;
    SetWindowTextW(g_out, file);
}

static void do_build(void)
{
    WCHAR src[MAX_PATH], out[MAX_PATH], blc[MAX_PATH], cmd[4096];
    Job *j;
    HANDLE th;

    if (g_busy) return;
    GetWindowTextW(g_src, src, MAX_PATH);
    GetWindowTextW(g_out, out, MAX_PATH);
    if (!src[0]) {
        MessageBoxW(GetActiveWindow(), L"先选一个源文件。\n支持 .bl .c .py .js .java。", L"B.L. 工作台", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!out[0]) {
        WCHAR base[MAX_PATH], dir[MAX_PATH], *name;
        strip_ext(src, base);
        get_dir(src, dir);
        name = wcsrchr(base, L'\\');
        name = name ? name + 1 : base;
        wsprintfW(out, L"%s\\%s.exe", dir, name);
        SetWindowTextW(g_out, out);
    }
    if (!has_ext(out, L".exe")) wcscat(out, L".exe");

    wsprintfW(blc, L"%s\\blc.exe", g_exeDir);
    if (GetFileAttributesW(blc) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(GetActiveWindow(), L"blc.exe 不在工作台同一个目录里。\n把 blstudio.exe 和 blc.exe 放一起再试。",
                    L"B.L. 工作台", MB_OK | MB_ICONERROR);
        return;
    }

    if (SendMessageW(g_chk, BM_GETCHECK, 0, 0) == BST_CHECKED)
        wsprintfW(cmd, L"\"%s\" \"%s\" -o \"%s\" -b", blc, src, out);
    else
        wsprintfW(cmd, L"\"%s\" \"%s\" -o \"%s\"", blc, src, out);

    j = (Job *)calloc(1, sizeof(Job));
    if (!j) return;
    j->hwnd = GetParent(g_src);
    wcscpy(j->cmd, cmd);
    wcscpy(j->out, out);

    set_busy(1);
    set_status(L"编译中，稍等……");
    log_append(L"> ");
    log_append(cmd);
    log_append(L"\r\n");

    th = (HANDLE)_beginthreadex(NULL, 0, worker, j, 0, NULL);
    if (th) CloseHandle(th);
}

static void do_run(void)
{
    if (g_busy) return;
    if (!g_lastOut[0]) {
        MessageBoxW(GetActiveWindow(), L"还没编出东西。先点“编译”。", L"B.L. 工作台", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (GetFileAttributesW(g_lastOut) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(GetActiveWindow(), L"产物不见了，可能被删了或被杀软拦了。重新编译一次。",
                    L"B.L. 工作台", MB_OK | MB_ICONWARNING);
        return;
    }
    ShellExecuteW(NULL, L"open", g_lastOut, NULL, g_exeDir, SW_SHOWNORMAL);
    set_status(L"已启动产物");
}

static void do_open_folder(void)
{
    WCHAR out[MAX_PATH], args[MAX_PATH + 32];
    GetWindowTextW(g_out, out, MAX_PATH);
    if (out[0]) {
        wsprintfW(args, L"/select,\"%s\"", out);
        ShellExecuteW(NULL, L"open", L"explorer.exe", args, NULL, SW_SHOWNORMAL);
    } else {
        ShellExecuteW(NULL, L"open", g_exeDir, NULL, NULL, SW_SHOWNORMAL);
    }
}

/* ---------- 界面 ---------- */

static void layout(HWND h)
{
    RECT r;
    int w, cx = 20, logY, logH;

    GetClientRect(h, &r);
    w = r.right;
    logY = 210;
    logH = r.bottom - logY - 46;
    if (logH < 80) logH = 80;

    MoveWindow(g_lbl1, cx, 78, 70, 22, TRUE);
    MoveWindow(g_src, cx + 74, 74, w - cx * 2 - 74 - 92, 28, TRUE);
    MoveWindow(g_b1, w - cx - 84, 74, 84, 28, TRUE);

    MoveWindow(g_lbl2, cx, 118, 70, 22, TRUE);
    MoveWindow(g_out, cx + 74, 114, w - cx * 2 - 74 - 92, 28, TRUE);
    MoveWindow(g_b2, w - cx - 84, 114, 84, 28, TRUE);

    MoveWindow(g_chk, cx + 74, 152, 360, 24, TRUE);
    MoveWindow(g_btnBuild, cx + 74, 178, 104, 30, TRUE);
    MoveWindow(g_btnRun, cx + 186, 178, 88, 30, TRUE);
    MoveWindow(g_btnOpen, cx + 282, 178, 96, 30, TRUE);

    MoveWindow(g_log, cx, logY, w - cx * 2, logH, TRUE);
    MoveWindow(g_status, cx, r.bottom - 32, w - cx * 2, 22, TRUE);
}

static HFONT mkfont(const WCHAR *face, int pt, int bold)
{
    return CreateFontW(-MulDiv(pt, GetDeviceCaps(GetDC(NULL), LOGPIXELSY), 72),
                       0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, 0, 0, 0,
                       DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

static HWND mk(HWND parent, const WCHAR *cls, const WCHAR *text, int id, DWORD style)
{
    HWND c = CreateWindowExW(0, cls, text, style, 0, 0, 0, 0, parent, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    return c;
}

static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        HWND head;
        g_font = mkfont(L"Microsoft YaHei UI", 10, 0);
        g_mono = mkfont(L"Consolas", 10, 0);
        g_title = mkfont(L"Microsoft YaHei UI", 15, 1);
        g_brBg = CreateSolidBrush(RGB(246, 247, 250));
        g_brHdr = CreateSolidBrush(RGB(30, 36, 48));
        g_brWhite = CreateSolidBrush(RGB(255, 255, 255));

        g_head = head = CreateWindowExW(0, L"STATIC", L"B.L. 工作台", WS_CHILD | WS_VISIBLE | SS_LEFT,
                               20, 10, 420, 30, h, NULL, NULL, NULL);
        SendMessageW(head, WM_SETFONT, (WPARAM)g_title, TRUE);

        g_lbl1 = mk(h, L"STATIC", L"源文件", ID_SRC_LBL, WS_CHILD | WS_VISIBLE);
        g_src = mk(h, L"EDIT", L"", ID_SRC, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL);
        g_b1 = mk(h, L"BUTTON", L"浏览…", ID_BROWSE1, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON);

        g_lbl2 = mk(h, L"STATIC", L"输出到", ID_OUT_LBL, WS_CHILD | WS_VISIBLE);
        g_out = mk(h, L"EDIT", L"", ID_OUT, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL);
        g_b2 = mk(h, L"BUTTON", L"换位置…", ID_BROWSE2, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON);

        g_chk = mk(h, L"BUTTON", L"Java 产物把 JRE 一起塞进去（-b，约 30 MB）", ID_BUNDLE,
                   WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX);
        g_btnBuild = mk(h, L"BUTTON", L"编译", ID_BUILD, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW);
        g_btnRun = mk(h, L"BUTTON", L"运行", ID_RUN, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW);
        g_btnOpen = mk(h, L"BUTTON", L"打开目录", ID_OPEN, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON);

        g_log = mk(h, L"EDIT", L"", ID_EDIT_LOG,
                   WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY |
                   WS_VSCROLL | ES_AUTOVSCROLL);
        SendMessageW(g_log, WM_SETFONT, (WPARAM)g_mono, TRUE);

        g_status = mk(h, L"STATIC", L"就绪。选个源文件，点编译。", ID_STATUS, WS_CHILD | WS_VISIBLE);

        EnableWindow(g_btnRun, FALSE);
        DragAcceptFiles(h, TRUE);
        layout(h);
        return 0;
    }
    case WM_SIZE:
        if (g_log) layout(h);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT r, band;
        GetClientRect(h, &r);
        FillRect(dc, &r, g_brBg);
        band = r;
        band.bottom = 64;
        FillRect(dc, &band, g_brHdr);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(150, 160, 180));
        SelectObject(dc, g_font);
        TextOutW(dc, 22, 42, L"blc 的图形前端 · 支持 .bl .c .py .js .java", (int)wcslen(L"blc 的图形前端 · 支持 .bl .c .py .js .java"));
        EndPaint(h, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        HWND c = (HWND)lp;
        SetBkMode(dc, TRANSPARENT);
        if (c == g_head) {
            SetTextColor(dc, RGB(255, 255, 255));
            return (LRESULT)g_brHdr;
        }
        if (c == g_log) {
            SetTextColor(dc, RGB(30, 34, 40));
            return (LRESULT)g_brWhite;
        }
        if (c == g_status) {
            SetTextColor(dc, RGB(110, 118, 132));
            return (LRESULT)g_brBg;
        }
        SetTextColor(dc, RGB(40, 44, 52));
        return (LRESULT)g_brBg;
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetBkColor(dc, RGB(255, 255, 255));
        SetTextColor(dc, RGB(30, 34, 40));
        return (LRESULT)g_brWhite;
    }

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *d = (DRAWITEMSTRUCT *)lp;
        COLORREF bg, fg = RGB(255, 255, 255);
        RECT rr = d->rcItem;
        HBRUSH br;
        int enabled = (d->itemState & ODS_DISABLED) ? 0 : 1;

        if (d->CtlID == ID_BUILD) bg = enabled ? RGB(31, 111, 235) : RGB(170, 178, 190);
        else if (d->CtlID == ID_RUN) bg = enabled ? RGB(35, 134, 54) : RGB(170, 178, 190);
        else break;

        br = CreateSolidBrush(bg);
        FillRect(d->hDC, &rr, br);
        DeleteObject(br);
        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, fg);
        SelectObject(d->hDC, g_font);
        DrawTextW(d->hDC, d->CtlID == ID_BUILD ? L"编译" : L"运行", -1, &rr,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (d->itemState & ODS_FOCUS) DrawFocusRect(d->hDC, &rr);
        return TRUE;
    }

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BROWSE1: browse_src(); return 0;
        case ID_BROWSE2: browse_out(); return 0;
        case ID_BUILD: do_build(); return 0;
        case ID_RUN: do_run(); return 0;
        case ID_OPEN: do_open_folder(); return 0;
        }
        break;

    case WM_DROPFILES: {
        HDROP d = (HDROP)wp;
        WCHAR file[MAX_PATH];
        if (DragQueryFileW(d, 0, file, MAX_PATH)) {
            SetWindowTextW(g_src, file);
            {
                WCHAR base[MAX_PATH], dir[MAX_PATH], guess[MAX_PATH], *name;
                strip_ext(file, base);
                get_dir(file, dir);
                name = wcsrchr(base, L'\\');
                name = name ? name + 1 : base;
                wsprintfW(guess, L"%s\\%s.exe", dir, name);
                SetWindowTextW(g_out, guess);
            }
            set_status(L"已拖入源文件");
        }
        DragFinish(d);
        return 0;
    }

    case WM_APP_LOG: {
        WCHAR *text = (WCHAR *)lp;
        WCHAR tail[128];
        if (text) {
            log_append(text);
            free(text);
        }
        if (wp == 0) {
            wsprintfW(tail, L"完成，退出码 0。产物：%s", g_lastOut);
            set_status(tail);
            log_append(L"[成功] 编好了\r\n\r\n");
        } else {
            wsprintfW(tail, L"失败，退出码 %lu。日志在上面。", (unsigned long)wp);
            set_status(tail);
            log_append(L"[失败] 看上面的报错\r\n\r\n");
        }
        set_busy(0);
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
    WCHAR path[MAX_PATH];
    MSG msg;
    WNDCLASSEXW wc;
    HWND h;
    (void)prev; (void)cmdline;

    GetModuleFileNameW(NULL, path, MAX_PATH);
    get_dir(path, g_exeDir);

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wndproc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"BLStudioWnd";
    RegisterClassExW(&wc);

    h = CreateWindowExW(0, L"BLStudioWnd", L"B.L. 工作台", WS_OVERLAPPEDWINDOW,
                        CW_USEDEFAULT, CW_USEDEFAULT, 980, 640, NULL, NULL, inst, NULL);
    ShowWindow(h, show);
    UpdateWindow(h);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}




