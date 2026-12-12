/* 这个文件由 B.L. 编译器自动生成，别手改，改 .bl 再重新编 */
#include "blrt.h"
#include <windows.h>

static BVal gv__ue5_uad_u97;


int main(void) {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    bl_ln = 0;
bl_ln = 2;
BVal t1 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t2[1];
BVal t3 = bl_getnative("\xE5""\xAD""\x97""");
BVal t4[1];
BVal t5 = bl_num(12);
t4[0] = t5;
BVal t6 = bl_call(t3, t4, 1, 2);
t2[0] = t6;
BVal t7 = bl_call(t1, t2, 1, 2);
(void)t7;
bl_ln = 3;
BVal t8 = bl_str("ab", 2);
{
int t9 = 0, t10 = bl_iter_count(t8, 3);
for (; t9 < t10; t9++) {
gv__ue5_uad_u97 = bl_iter_at(t8, t9, 3);
bl_ln = 4;
BVal t11 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t12[1];
t12[0] = gv__ue5_uad_u97;
BVal t13 = bl_call(t11, t12, 1, 4);
(void)t13;
}
}
bl_ln = 6;
BVal t14 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t15[1];
BVal t16 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t17[1];
t17[0] = gv__ue5_uad_u97;
BVal t18 = bl_call(t16, t17, 1, 6);
t15[0] = t18;
BVal t19 = bl_call(t14, t15, 1, 6);
(void)t19;
bl_ln = 7;
BVal t20 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t21[1];
BVal t22 = bl_getnative("\xE9""\x95""\xBF""");
BVal t23[1];
t23[0] = gv__ue5_uad_u97;
BVal t24 = bl_call(t22, t23, 1, 7);
t21[0] = t24;
BVal t25 = bl_call(t20, t21, 1, 7);
(void)t25;
    return 0;
}
