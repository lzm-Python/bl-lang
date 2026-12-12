/* C 语言的对照样例：1 加到 9，输出 45
 * blc 直接把它交给 gcc，产物是独立 exe
 */
#include <stdio.h>

int main(void) {
    int s = 0, i;
    for (i = 1; i <= 9; i++) s += i;
    printf("C 版：%d\n", s);
    return 0;
}
