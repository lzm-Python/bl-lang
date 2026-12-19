#ifndef BL_PACK_H
#define BL_PACK_H

/* 打包类型 */
#define PK_PY 0
#define PK_JS 1
#define PK_JAVA_SYS 2
#define PK_JAVA_BUNDLE 3
#define PK_HTML 4

/* 把 self（就是 blc.exe）复制成 out，再追加 names/paths 这些文件。
 * 返回 0 成功。 */
int pack_build(const char *self, const char *out, int kind,
               const char **names, const char **paths, int n);

/* 如果 self 自己是应用（尾巴有尾标），就地跑起来并返回退出码；
 * 不是应用返回 -1。 */
int pack_run_if_app(const char *self, int argc, char **argv);

/* 在本进程里跑一段 JS（引擎已经链进来了）。返回 0 表示跑完没抛异常。 */
int js_run_source(const unsigned char *src, long n);

#endif
