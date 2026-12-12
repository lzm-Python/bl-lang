/* .js 的运行端（0.7.0 起）
 * QuickJS 引擎直接链进 blc.exe，所以打出来的 exe 里没有 Node 也能跑。
 * QuickJS 版本 2025-09-13，MIT 许可，作者 Fabrice Bellard。
 */

#include "pack.h"
#include "quickjs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* print(...) 输出一行，多个参数用空格隔开 */
static JSValue bl_print(JSContext *ctx, JSValueConst this_val, int argc, JSValueConst *argv) {
    int i;
    (void)this_val;
    for (i = 0; i < argc; i++) {
        char *s = (char *)JS_ToCString(ctx, argv[i]);
        if (i) fputc(' ', stdout);
        if (s) {
            fputs(s, stdout);
            JS_FreeCString(ctx, s);
        }
    }
    fputc('\n', stdout);
    fflush(stdout);
    return JS_UNDEFINED;
}

int js_run_source(const unsigned char *src, long n) {
    JSRuntime *rt;
    JSContext *ctx;
    JSValue v, g, r;
    const char *init =
        "var console = { log: print, info: print, warn: print, error: print, debug: print };";
    int bad = 0;

    rt = JS_NewRuntime();
    if (!rt) {
        fprintf(stderr, "JS 引擎起不来（内存不够？）\n");
        return 1;
    }
    ctx = JS_NewContext(rt);
    if (!ctx) {
        JS_FreeRuntime(rt);
        fprintf(stderr, "JS 上下文起不来\n");
        return 1;
    }

    g = JS_GetGlobalObject(ctx);
    JS_SetPropertyStr(ctx, g, "print", JS_NewCFunction(ctx, bl_print, "print", 1));
    JS_FreeValue(ctx, g);

    r = JS_Eval(ctx, init, strlen(init), "<bl-init>", JS_EVAL_TYPE_GLOBAL);
    JS_FreeValue(ctx, r);

    v = JS_Eval(ctx, (const char *)src, (size_t)n, "<main>", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(v)) {
        JSValue e = JS_GetException(ctx);
        const char *s = JS_ToCString(ctx, e);
        fprintf(stderr, "JS 运行时出错：%s\n", s ? s : "（没细节）");
        if (s) JS_FreeCString(ctx, s);
        JS_FreeValue(ctx, e);
        bad = 1;
    }
    JS_FreeValue(ctx, v);
    JS_FreeContext(ctx);
    JS_FreeRuntime(rt);
    return bad;
}
