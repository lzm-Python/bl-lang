/* B.L. 网页外壳（0.10.0）
 *
 * blc 编 .html 的时候，把这份 blhtml.exe 复制成目标文件，尾部追加 index.html。
 * 双击目标 exe：解出网页 -> 用系统自带的 Edge 以“应用模式”开一个没地址栏的窗口。
 *
 * 编译成 GUI 子系统（-mwindows），所以不会弹黑框。
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define MAGIC "BLAPP001"
#define FOOT_SIZE 48
#define NAME_LEN 96
#define ENT_SIZE (NAME_LEN + 8 + 8)

typedef struct {
    int count;
    unsigned long table_off;
    unsigned long payload_off;
    unsigned long hash;
} App;

static unsigned long fsize(const char *path) {
    FILE *f = fopen(path, "rb");
    long n;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fclose(f);
    return n > 0 ? (unsigned long)n : 0;
}

static int read_footer(const char *exe, App *a) {
    FILE *f = fopen(exe, "rb");
    long sz;
    unsigned char ft[FOOT_SIZE];
    unsigned int k32 = 0, c32 = 0;
    unsigned long long to = 0, po = 0;
    unsigned long hv = 0;

    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    if (sz < (long)FOOT_SIZE + 4096) { fclose(f); return 0; }
    fseek(f, sz - FOOT_SIZE, SEEK_SET);
    if (fread(ft, 1, FOOT_SIZE, f) != FOOT_SIZE) { fclose(f); return 0; }
    fclose(f);
    if (memcmp(ft, MAGIC, 8) != 0) return 0;
    memcpy(&k32, ft + 12, 4);
    memcpy(&c32, ft + 16, 4);
    memcpy(&to, ft + 20, 8);
    memcpy(&po, ft + 28, 8);
    memcpy(&hv, ft + 36, 4);
    if (c32 == 0 || c32 > 4096 || po >= (unsigned long long)sz) return 0;
    a->count = (int)c32;
    a->table_off = (unsigned long)to;
    a->payload_off = (unsigned long)po;
    a->hash = hv;
    (void)k32;
    return 1;
}

static unsigned char *get_entry(const char *exe, App *a, const char *want, long *len) {
    FILE *f = fopen(exe, "rb");
    int i;
    if (!f) return NULL;
    for (i = 0; i < a->count; i++) {
        unsigned char ent[ENT_SIZE];
        char name[NAME_LEN];
        uint64_t r64 = 0, s64 = 0;
        unsigned long rel, sz;
        if (fseek(f, (long)a->table_off + (long)i * ENT_SIZE, SEEK_SET) != 0) break;
        if (fread(ent, 1, ENT_SIZE, f) != ENT_SIZE) break;
        memset(name, 0, sizeof(name));
        memcpy(name, ent, NAME_LEN - 1);
        memcpy(&r64, ent + NAME_LEN, 8);
        memcpy(&s64, ent + NAME_LEN + 8, 8);
        rel = (unsigned long)r64;
        sz = (unsigned long)s64;
        if (strcmp(name, want) == 0) {
            unsigned char *buf;
            if (sz == 0 || sz > (1UL << 28)) break;
            buf = (unsigned char *)malloc(sz + 1);
            if (!buf) break;
            if (fseek(f, (long)a->payload_off + (long)rel, SEEK_SET) != 0) { free(buf); break; }
            if (fread(buf, 1, sz, f) != sz) { free(buf); break; }
            buf[sz] = 0;
            *len = (long)sz;
            fclose(f);
            return buf;
        }
    }
    fclose(f);
    return NULL;
}

static void mkdirs(const char *path) {
    char buf[1200];
    size_t i, n = strlen(path);
    if (n == 0 || n >= sizeof(buf)) return;
    memcpy(buf, path, n + 1);
    for (i = 1; i < n; i++) {
        if (buf[i] == '\\' || buf[i] == '/') {
            char c = buf[i];
            buf[i] = 0;
            CreateDirectoryA(buf, NULL);
            buf[i] = c;
        }
    }
    CreateDirectoryA(buf, NULL);
}

/* 路径变 file:/// 形式，空格转 %20，反斜杠转正斜杠 */
static void to_url(const char *path, char *out, int cap) {
    int i = 0;
    const char *p;
    snprintf(out, (size_t)cap, "file:///");
    i = (int)strlen(out);
    for (p = path; *p && i < cap - 4; p++) {
        char c = *p;
        if (c == '\\') c = '/';
        if (c == ' ') {
            out[i++] = '%';
            out[i++] = '2';
            out[i++] = '0';
        } else {
            out[i++] = c;
        }
    }
    out[i] = 0;
}

static int find_edge(char *out, int cap) {
    static const char *cand[] = {
        "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
        "C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe",
        NULL
    };
    int i;
    for (i = 0; cand[i]; i++) {
        if (fsize(cand[i]) > 0) {
            snprintf(out, (size_t)cap, "%s", cand[i]);
            return 1;
        }
    }
    {
        HKEY k;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                          "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\msedge.exe",
                          0, KEY_READ, &k) == ERROR_SUCCESS) {
            DWORD cb = (DWORD)cap;
            if (RegQueryValueExA(k, NULL, NULL, NULL, (LPBYTE)out, &cb) == ERROR_SUCCESS) {
                RegCloseKey(k);
                if (fsize(out) > 0) return 1;
            }
            RegCloseKey(k);
        }
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR cmdline, int show) {
    char self[1200];
    App a;
    char *html;
    long n = 0;
    char dir[1200], page[1300], url[1500], edge[900], args[2400];
    const char *la = getenv("LOCALAPPDATA");
    const char *tp = getenv("TEMP");

    (void)inst; (void)prev; (void)cmdline; (void)show;

    if (!GetModuleFileNameA(NULL, self, (DWORD)sizeof(self))) {
        MessageBoxA(NULL, "拿不到自己的路径", "B.L.", MB_ICONERROR);
        return 1;
    }
    if (!read_footer(self, &a)) {
        MessageBoxA(NULL, "这个 exe 里没有网页内容，用 blc 重新编一次。", "B.L.", MB_ICONERROR);
        return 1;
    }
    html = get_entry(self, &a, "index.html", &n);
    if (!html) {
        MessageBoxA(NULL, "exe 里找不到 index.html，重新编一次。", "B.L.", MB_ICONERROR);
        return 1;
    }

    if (la && la[0]) snprintf(dir, sizeof(dir), "%s\\B.L.\\web\\%08lX", la, a.hash);
    else snprintf(dir, sizeof(dir), "%s\\B.L.\\web\\%08lX", (tp && tp[0]) ? tp : ".", a.hash);
    mkdirs(dir);
    snprintf(page, sizeof(page), "%s\\index.html", dir);

    if (fsize(page) != (unsigned long)n) {
        FILE *f = fopen(page, "wb");
        if (!f) {
            free(html);
            MessageBoxA(NULL, "网页解不出来，磁盘满了或者没权限。", "B.L.", MB_ICONERROR);
            return 1;
        }
        fwrite(html, 1, (size_t)n, f);
        fclose(f);
    }
    free(html);

    to_url(page, url, sizeof(url));

    if (find_edge(edge, sizeof(edge))) {
        char prof[1300];
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        snprintf(prof, sizeof(prof), "%s\\profile", dir);
        snprintf(args, sizeof(args),
                 "\"%s\" --app=\"%s\" --user-data-dir=\"%s\" --window-size=1120,780 "
                 "--no-first-run --no-default-browser-check --disable-features=Translate,MediaRouter",
                 edge, url, prof);
        memset(&si, 0, sizeof(si));
        si.cb = sizeof(si);
        memset(&pi, 0, sizeof(pi));
        if (CreateProcessA(NULL, args, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return 0;
        }
        MessageBoxA(NULL, "Edge 启动了但没成功，试试直接打开网页。", "B.L.", MB_ICONWARNING);
    }
    ShellExecuteA(NULL, "open", page, NULL, NULL, SW_SHOWNORMAL);
    return 0;
}
