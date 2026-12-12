/* 这个文件由 B.L. 编译器自动生成，别手改，改 .bl 再重新编 */
#include "blrt.h"
#include <windows.h>

static BVal gv_i;
static BVal gv__ue8_ua1_u8c;
static BVal gv_j;
static BVal gv__ue6_u95_ub0;


int main(void) {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    bl_ln = 0;
bl_ln = 4;
BVal t1 = bl_getnative("\xE8""\x8C""\x83""\xE5""\x9B""\xB4""");
BVal t2[2];
BVal t3 = bl_num(1);
t2[0] = t3;
BVal t4 = bl_num(10);
t2[1] = t4;
BVal t5 = bl_call(t1, t2, 2, 4);
{
int t6 = 0, t7 = bl_iter_count(t5, 4);
for (; t6 < t7; t6++) {
gv_i = bl_iter_at(t5, t6, 4);
bl_ln = 5;
BVal t8 = bl_str("", 0);
gv__ue8_ua1_u8c = t8;
bl_ln = 6;
BVal t9 = bl_getnative("\xE8""\x8C""\x83""\xE5""\x9B""\xB4""");
BVal t10[2];
BVal t11 = bl_num(1);
t10[0] = t11;
BVal t12 = bl_num(1);
BVal t13 = bl_op(BOP_ADD, gv_i, t12, 6);
t10[1] = t13;
BVal t14 = bl_call(t9, t10, 2, 6);
{
int t15 = 0, t16 = bl_iter_count(t14, 6);
for (; t15 < t16; t15++) {
gv_j = bl_iter_at(t14, t15, 6);
bl_ln = 7;
BVal t17 = bl_num(3);
BVal t18 = bl_op(BOP_EQ, gv_j, t17, 7);
if (bl_truth(t18)) {
bl_ln = 9;
continue;
}
bl_ln = 11;
BVal t19 = bl_op(BOP_ADD, gv__ue8_ua1_u8c, gv_i, 11);
BVal t20 = bl_str("\xC3""\x97""", 2);
BVal t21 = bl_op(BOP_ADD, t19, t20, 11);
BVal t22 = bl_op(BOP_ADD, t21, gv_j, 11);
BVal t23 = bl_str("=", 1);
BVal t24 = bl_op(BOP_ADD, t22, t23, 11);
BVal t25 = bl_op(BOP_MUL, gv_i, gv_j, 11);
BVal t26 = bl_op(BOP_ADD, t24, t25, 11);
BVal t27 = bl_str("  ", 2);
BVal t28 = bl_op(BOP_ADD, t26, t27, 11);
gv__ue8_ua1_u8c = t28;
}
}
bl_ln = 13;
BVal t29 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t30[1];
t30[0] = gv__ue8_ua1_u8c;
BVal t31 = bl_call(t29, t30, 1, 13);
(void)t31;
}
}
bl_ln = 17;
BVal t32 = bl_num(1);
gv__ue6_u95_ub0 = t32;
bl_ln = 18;
for (;;) {
BVal t33 = bl_num(1);
if (!bl_truth(t33)) break;
bl_ln = 19;
BVal t34 = bl_num(7);
BVal t35 = bl_op(BOP_MOD, gv__ue6_u95_ub0, t34, 19);
BVal t36 = bl_num(0);
BVal t37 = bl_op(BOP_EQ, t35, t36, 19);
if (bl_truth(t37)) {
bl_ln = 20;
BVal t38 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t39[1];
BVal t40 = bl_str("\xE7""\xAC""\xAC""\xE4""\xB8""\x80""\xE4""\xB8""\xAA""\xE8""\x83""\xBD""\xE8""\xA2""\xAB"" 7 \xE6""\x95""\xB4""\xE9""\x99""\xA4""\xE7""\x9A""\x84""\xE6""\x98""\xAF"" ", 31);
BVal t41 = bl_op(BOP_ADD, t40, gv__ue6_u95_ub0, 20);
t39[0] = t41;
BVal t42 = bl_call(t38, t39, 1, 20);
(void)t42;
bl_ln = 21;
break;
}
bl_ln = 23;
BVal t43 = bl_num(1);
BVal t44 = bl_op(BOP_ADD, gv__ue6_u95_ub0, t43, 23);
gv__ue6_u95_ub0 = t44;
}
    return 0;
}
