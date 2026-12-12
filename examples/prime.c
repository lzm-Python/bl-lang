/* 这个文件由 B.L. 编译器自动生成，别手改，改 .bl 再重新编 */
#include "blrt.h"
#include <windows.h>

static BVal gv__ue4_ub8_uaa_ue6_u95_ub0;
static BVal gv_i;
static BVal gf__ue6_u98_uaf_ue8_ub4_ua8_ue6_u95_ub0;

static BVal fn__ue6_u98_uaf_ue8_ub4_ua8_ue6_u95_ub0(BVal *a, int n);

static BVal fn__ue6_u98_uaf_ue8_ub4_ua8_ue6_u95_ub0(BVal *a, int n) {
    (void)n; (void)a;
    BVal v_n = a[0];
    BVal v_i = bl_null();
bl_ln = 5;
BVal t1 = bl_num(2);
BVal t2 = bl_op(BOP_LT, v_n, t1, 5);
if (bl_truth(t2)) {
bl_ln = 6;
BVal t3 = bl_num(0);
return t3;
}
bl_ln = 8;
BVal t4 = bl_num(2);
v_i = t4;
bl_ln = 9;
for (;;) {
BVal t5 = bl_op(BOP_MUL, v_i, v_i, 9);
BVal t6 = bl_op(BOP_LE, t5, v_n, 9);
if (!bl_truth(t6)) break;
bl_ln = 10;
BVal t7 = bl_op(BOP_MOD, v_n, v_i, 10);
BVal t8 = bl_num(0);
BVal t9 = bl_op(BOP_EQ, t7, t8, 10);
if (bl_truth(t9)) {
bl_ln = 11;
BVal t10 = bl_num(0);
return t10;
}
bl_ln = 13;
BVal t11 = bl_num(1);
BVal t12 = bl_op(BOP_ADD, v_i, t11, 13);
v_i = t12;
}
bl_ln = 15;
BVal t13 = bl_num(1);
return t13;
    return bl_null();
}

int main(void) {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    bl_ln = 0;
    gf__ue6_u98_uaf_ue8_ub4_ua8_ue6_u95_ub0 = bl_makefunc(fn__ue6_u98_uaf_ue8_ub4_ua8_ue6_u95_ub0, "\xE6""\x98""\xAF""\xE8""\xB4""\xA8""\xE6""\x95""\xB0""", 1);
bl_ln = 4;
bl_ln = 18;
BVal t1 = bl_num(0);
gv__ue4_ub8_uaa_ue6_u95_ub0 = t1;
bl_ln = 19;
BVal t2 = bl_getnative("\xE8""\x8C""\x83""\xE5""\x9B""\xB4""");
BVal t3[2];
BVal t4 = bl_num(0);
t3[0] = t4;
BVal t5 = bl_num(100);
t3[1] = t5;
BVal t6 = bl_call(t2, t3, 2, 19);
{
int t7 = 0, t8 = bl_iter_count(t6, 19);
for (; t7 < t8; t7++) {
gv_i = bl_iter_at(t6, t7, 19);
bl_ln = 20;
BVal t9[1];
t9[0] = gv_i;
BVal t10 = bl_call(gf__ue6_u98_uaf_ue8_ub4_ua8_ue6_u95_ub0, t9, 1, 20);
if (bl_truth(t10)) {
bl_ln = 21;
BVal t11 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t12[1];
t12[0] = gv_i;
BVal t13 = bl_call(t11, t12, 1, 21);
(void)t13;
bl_ln = 22;
BVal t14 = bl_num(1);
BVal t15 = bl_op(BOP_ADD, gv__ue4_ub8_uaa_ue6_u95_ub0, t14, 22);
gv__ue4_ub8_uaa_ue6_u95_ub0 = t15;
}
}
}
bl_ln = 25;
BVal t16 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t17[1];
BVal t18 = bl_str("\xE4""\xB8""\x80""\xE7""\x99""\xBE""\xE4""\xBB""\xA5""\xE5""\x86""\x85""\xE4""\xB8""\x80""\xE5""\x85""\xB1"" ", 19);
BVal t19 = bl_op(BOP_ADD, t18, gv__ue4_ub8_uaa_ue6_u95_ub0, 25);
BVal t20 = bl_str(" \xE4""\xB8""\xAA""\xE8""\xB4""\xA8""\xE6""\x95""\xB0""", 10);
BVal t21 = bl_op(BOP_ADD, t19, t20, 25);
t17[0] = t21;
BVal t22 = bl_call(t16, t17, 1, 25);
(void)t22;
    return 0;
}
