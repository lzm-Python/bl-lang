/* 这个文件由 B.L. 编译器自动生成，别手改，改 .bl 再重新编 */
#include "blrt.h"
#include <windows.h>

static BVal gv__ue5_u90_u8d_ue5_uad_u97;
static BVal gv__ue5_u88_u86_ue6_u95_ub0;
static BVal gv__ue6_u80_ubb_ue5_u88_u86;
static BVal gv__ue5_u88_u86;
static BVal gv__ue5_u8f_ua5_ue5_uad_u90;
static BVal gv__ue5_uad_u97;


int main(void) {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    bl_ln = 0;
bl_ln = 4;
BVal t1 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t2[1];
BVal t3 = bl_str("\xE4""\xBD""\xA0""\xE5""\xA5""\xBD""\xEF""\xBC""\x8C""B.L.", 13);
t2[0] = t3;
BVal t4 = bl_call(t1, t2, 1, 4);
(void)t4;
bl_ln = 6;
BVal t5 = bl_str("\xE4""\xB8""\x96""\xE7""\x95""\x8C""", 6);
gv__ue5_u90_u8d_ue5_uad_u97 = t5;
bl_ln = 7;
BVal t6 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t7[1];
BVal t8 = bl_str("\xE4""\xBD""\xA0""\xE5""\xA5""\xBD""\xEF""\xBC""\x8C""", 9);
BVal t9 = bl_op(BOP_ADD, t8, gv__ue5_u90_u8d_ue5_uad_u97, 7);
t7[0] = t9;
BVal t10 = bl_call(t6, t7, 1, 7);
(void)t10;
bl_ln = 10;
BVal t11 = bl_newlist();
BVal t12 = bl_num(90);
bl_list_add(t11, t12);
BVal t13 = bl_num(85);
bl_list_add(t11, t13);
BVal t14 = bl_num(77);
bl_list_add(t11, t14);
gv__ue5_u88_u86_ue6_u95_ub0 = t11;
bl_ln = 11;
BVal t15 = bl_num(0);
gv__ue6_u80_ubb_ue5_u88_u86 = t15;
bl_ln = 12;
{
int t16 = 0, t17 = bl_iter_count(gv__ue5_u88_u86_ue6_u95_ub0, 12);
for (; t16 < t17; t16++) {
gv__ue5_u88_u86 = bl_iter_at(gv__ue5_u88_u86_ue6_u95_ub0, t16, 12);
bl_ln = 13;
BVal t18 = bl_op(BOP_ADD, gv__ue6_u80_ubb_ue5_u88_u86, gv__ue5_u88_u86, 13);
gv__ue6_u80_ubb_ue5_u88_u86 = t18;
}
}
bl_ln = 15;
BVal t19 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t20[1];
BVal t21 = bl_str("\xE6""\x80""\xBB""\xE5""\x88""\x86""\xEF""\xBC""\x9A""", 9);
BVal t22 = bl_op(BOP_ADD, t21, gv__ue6_u80_ubb_ue5_u88_u86, 15);
t20[0] = t22;
BVal t23 = bl_call(t19, t20, 1, 15);
(void)t23;
bl_ln = 16;
BVal t24 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t25[1];
BVal t26 = bl_str("\xE5""\xB9""\xB3""\xE5""\x9D""\x87""\xEF""\xBC""\x9A""", 9);
BVal t27 = bl_getnative("\xE9""\x95""\xBF""");
BVal t28[1];
t28[0] = gv__ue5_u88_u86_ue6_u95_ub0;
BVal t29 = bl_call(t27, t28, 1, 16);
BVal t30 = bl_op(BOP_DIV, gv__ue6_u80_ubb_ue5_u88_u86, t29, 16);
BVal t31 = bl_op(BOP_ADD, t26, t30, 16);
t25[0] = t31;
BVal t32 = bl_call(t24, t25, 1, 16);
(void)t32;
bl_ln = 17;
BVal t33 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t34[1];
BVal t35 = bl_str("\xE6""\x9C""\x80""\xE9""\xAB""\x98""\xEF""\xBC""\x9A""", 9);
BVal t36 = bl_num(0);
BVal t37 = bl_index(gv__ue5_u88_u86_ue6_u95_ub0, t36, 17);
BVal t38 = bl_op(BOP_ADD, t35, t37, 17);
t34[0] = t38;
BVal t39 = bl_call(t33, t34, 1, 17);
(void)t39;
bl_ln = 20;
BVal t40 = bl_str("B.L. \xE5""\xBE""\x88""\xE7""\xAE""\x80""\xE5""\x8D""\x95""", 14);
gv__ue5_u8f_ua5_ue5_uad_u90 = t40;
bl_ln = 21;
{
int t41 = 0, t42 = bl_iter_count(gv__ue5_u8f_ua5_ue5_uad_u90, 21);
for (; t41 < t42; t41++) {
gv__ue5_uad_u97 = bl_iter_at(gv__ue5_u8f_ua5_ue5_uad_u90, t41, 21);
bl_ln = 22;
BVal t43 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t44[1];
t44[0] = gv__ue5_uad_u97;
BVal t45 = bl_call(t43, t44, 1, 22);
(void)t45;
}
}
    return 0;
}
