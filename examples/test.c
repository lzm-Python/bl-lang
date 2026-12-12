/* 这个文件由 B.L. 编译器自动生成，别手改，改 .bl 再重新编 */
#include "blrt.h"
#include <windows.h>

static BVal gv_x;
static BVal gv_i;
static BVal gv_s;
static BVal gv__ue7_uaf_uae;
static BVal gv__ue8_uaf_u8d;
static BVal gf__ue6_u94_ub9_ue5_u85_ua8_ue5_ub1_u80;
static BVal gf__ue5_ub1_u80_ue9_u83_ua8;
static BVal gf__ue4_ubc_u9a_ue7_u82_ub8;

static BVal fn__ue6_u94_ub9_ue5_u85_ua8_ue5_ub1_u80(BVal *a, int n);
static BVal fn__ue5_ub1_u80_ue9_u83_ua8(BVal *a, int n);
static BVal fn__ue4_ubc_u9a_ue7_u82_ub8(BVal *a, int n);

static BVal fn__ue6_u94_ub9_ue5_u85_ua8_ue5_ub1_u80(BVal *a, int n) {
    (void)n; (void)a;
bl_ln = 4;
BVal t1 = bl_num(2);
gv_x = t1;
    return bl_null();
}

static BVal fn__ue5_ub1_u80_ue9_u83_ua8(BVal *a, int n) {
    (void)n; (void)a;
    BVal v_x = bl_null();
bl_ln = 10;
BVal t1 = bl_num(99);
v_x = t1;
bl_ln = 11;
return v_x;
    return bl_null();
}

static BVal fn__ue4_ubc_u9a_ue7_u82_ub8(BVal *a, int n) {
    (void)n; (void)a;
bl_ln = 60;
BVal t1 = bl_num(1);
BVal t2 = bl_num(0);
BVal t3 = bl_op(BOP_DIV, t1, t2, 60);
return t3;
    return bl_null();
}

int main(void) {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    bl_ln = 0;
    gf__ue6_u94_ub9_ue5_u85_ua8_ue5_ub1_u80 = bl_makefunc(fn__ue6_u94_ub9_ue5_u85_ua8_ue5_ub1_u80, "\xE6""\x94""\xB9""\xE5""\x85""\xA8""\xE5""\xB1""\x80""", 0);
    gf__ue5_ub1_u80_ue9_u83_ua8 = bl_makefunc(fn__ue5_ub1_u80_ue9_u83_ua8, "\xE5""\xB1""\x80""\xE9""\x83""\xA8""", 0);
    gf__ue4_ubc_u9a_ue7_u82_ub8 = bl_makefunc(fn__ue4_ubc_u9a_ue7_u82_ub8, "\xE4""\xBC""\x9A""\xE7""\x82""\xB8""", 0);
bl_ln = 2;
BVal t1 = bl_num(1);
gv_x = t1;
bl_ln = 3;
bl_ln = 6;
BVal t2[1];
BVal t3 = bl_call(gf__ue6_u94_ub9_ue5_u85_ua8_ue5_ub1_u80, t2, 0, 6);
(void)t3;
bl_ln = 7;
BVal t4 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t5[1];
BVal t6 = bl_str("\xE5""\x85""\xA8""\xE5""\xB1""\x80""\xE8""\xA2""\xAB""\xE6""\x94""\xB9""\xEF""\xBC""\x9A""", 15);
BVal t7 = bl_op(BOP_ADD, t6, gv_x, 7);
t5[0] = t7;
BVal t8 = bl_call(t4, t5, 1, 7);
(void)t8;
bl_ln = 9;
bl_ln = 13;
BVal t9 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t10[1];
BVal t11 = bl_str("\xE5""\x87""\xBD""\xE6""\x95""\xB0""\xE5""\x86""\x85""\xEF""\xBC""\x9A""", 12);
BVal t12[1];
BVal t13 = bl_call(gf__ue5_ub1_u80_ue9_u83_ua8, t12, 0, 13);
BVal t14 = bl_op(BOP_ADD, t11, t13, 13);
t10[0] = t14;
BVal t15 = bl_call(t9, t10, 1, 13);
(void)t15;
bl_ln = 14;
BVal t16 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t17[1];
BVal t18 = bl_str("\xE5""\xA4""\x96""\xE9""\x9D""\xA2""\xE8""\xBF""\x98""\xE6""\x98""\xAF""\xEF""\xBC""\x9A""", 15);
BVal t19 = bl_op(BOP_ADD, t18, gv_x, 14);
t17[0] = t19;
BVal t20 = bl_call(t16, t17, 1, 14);
(void)t20;
bl_ln = 17;
BVal t21 = bl_num(0);
gv_i = t21;
bl_ln = 18;
BVal t22 = bl_num(0);
gv_s = t22;
bl_ln = 19;
for (;;) {
BVal t23 = bl_num(10);
BVal t24 = bl_op(BOP_LT, gv_i, t23, 19);
if (!bl_truth(t24)) break;
bl_ln = 20;
BVal t25 = bl_num(1);
BVal t26 = bl_op(BOP_ADD, gv_i, t25, 20);
gv_i = t26;
bl_ln = 21;
BVal t27 = bl_num(2);
BVal t28 = bl_op(BOP_MOD, gv_i, t27, 21);
BVal t29 = bl_num(0);
BVal t30 = bl_op(BOP_EQ, t28, t29, 21);
if (bl_truth(t30)) {
bl_ln = 22;
continue;
}
bl_ln = 24;
BVal t31 = bl_op(BOP_ADD, gv_s, gv_i, 24);
gv_s = t31;
}
bl_ln = 26;
BVal t32 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t33[1];
BVal t34 = bl_str("1\xE5""\x88""\xB0""10\xE7""\x9A""\x84""\xE5""\xA5""\x87""\xE6""\x95""\xB0""\xE5""\x92""\x8C""\xEF""\xBC""\x9A""", 21);
BVal t35 = bl_op(BOP_ADD, t34, gv_s, 26);
t33[0] = t35;
BVal t36 = bl_call(t32, t33, 1, 26);
(void)t36;
bl_ln = 29;
BVal t37 = bl_newlist();
BVal t38 = bl_num(1);
bl_list_add(t37, t38);
BVal t39 = bl_num(2);
bl_list_add(t37, t39);
gv__ue7_uaf_uae = t37;
bl_ln = 30;
BVal t40 = bl_getnative("\xE8""\xBF""\xBD""\xE5""\x8A""\xA0""");
BVal t41[2];
t41[0] = gv__ue7_uaf_uae;
BVal t42 = bl_num(3);
t41[1] = t42;
BVal t43 = bl_call(t40, t41, 2, 30);
(void)t43;
bl_ln = 31;
BVal t44 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t45[1];
BVal t46 = bl_str("\xE8""\xBF""\xBD""\xE5""\x8A""\xA0""\xE5""\x90""\x8E""\xEF""\xBC""\x9A""", 12);
BVal t47 = bl_op(BOP_ADD, t46, gv__ue7_uaf_uae, 31);
t45[0] = t47;
BVal t48 = bl_call(t44, t45, 1, 31);
(void)t48;
bl_ln = 32;
BVal t49 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t50[1];
BVal t51 = bl_str("\xE5""\xBC""\xB9""\xE5""\x87""\xBA""\xE6""\x9D""\xA5""\xEF""\xBC""\x9A""", 12);
BVal t52 = bl_getnative("\xE5""\xBC""\xB9""\xE5""\x87""\xBA""");
BVal t53[1];
t53[0] = gv__ue7_uaf_uae;
BVal t54 = bl_call(t52, t53, 1, 32);
BVal t55 = bl_op(BOP_ADD, t51, t54, 32);
t50[0] = t55;
BVal t56 = bl_call(t49, t50, 1, 32);
(void)t56;
bl_ln = 33;
BVal t57 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t58[1];
BVal t59 = bl_str("\xE5""\x89""\xA9""\xEF""\xBC""\x9A""", 6);
BVal t60 = bl_op(BOP_ADD, t59, gv__ue7_uaf_uae, 33);
t58[0] = t60;
BVal t61 = bl_call(t57, t58, 1, 33);
(void)t61;
bl_ln = 36;
BVal t62 = bl_str("", 0);
if (bl_truth(t62)) {
bl_ln = 37;
BVal t63 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t64[1];
BVal t65 = bl_str("\xE7""\xA9""\xBA""\xE4""\xB8""\xB2""\xE6""\x98""\xAF""\xE7""\x9C""\x9F""", 12);
t64[0] = t65;
BVal t66 = bl_call(t63, t64, 1, 37);
(void)t66;
} else {
bl_ln = 39;
BVal t67 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t68[1];
BVal t69 = bl_str("\xE7""\xA9""\xBA""\xE4""\xB8""\xB2""\xE6""\x98""\xAF""\xE5""\x81""\x87""", 12);
t68[0] = t69;
BVal t70 = bl_call(t67, t68, 1, 39);
(void)t70;
}
bl_ln = 41;
BVal t71 = bl_num(0);
if (bl_truth(t71)) {
bl_ln = 42;
BVal t72 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t73[1];
BVal t74 = bl_str("0 \xE6""\x98""\xAF""\xE7""\x9C""\x9F""", 8);
t73[0] = t74;
BVal t75 = bl_call(t72, t73, 1, 42);
(void)t75;
} else {
bl_ln = 44;
BVal t76 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t77[1];
BVal t78 = bl_str("0 \xE6""\x98""\xAF""\xE5""\x81""\x87""", 8);
t77[0] = t78;
BVal t79 = bl_call(t76, t77, 1, 44);
(void)t79;
}
bl_ln = 46;
BVal t80 = bl_newlist();
BVal t81 = bl_num(1);
bl_list_add(t80, t81);
if (bl_truth(t80)) {
bl_ln = 47;
BVal t82 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t83[1];
BVal t84 = bl_str("\xE9""\x9D""\x9E""\xE7""\xA9""\xBA""\xE5""\x88""\x97""\xE8""\xA1""\xA8""\xE6""\x98""\xAF""\xE7""\x9C""\x9F""", 18);
t83[0] = t84;
BVal t85 = bl_call(t82, t83, 1, 47);
(void)t85;
}
bl_ln = 51;
BVal t86 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t87[1];
BVal t88 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t89[1];
BVal t90 = bl_num(1);
t89[0] = t90;
BVal t91 = bl_call(t88, t89, 1, 51);
BVal t92 = bl_str(" ", 1);
BVal t93 = bl_op(BOP_ADD, t91, t92, 51);
BVal t94 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t95[1];
BVal t96 = bl_str("a", 1);
t95[0] = t96;
BVal t97 = bl_call(t94, t95, 1, 51);
BVal t98 = bl_op(BOP_ADD, t93, t97, 51);
BVal t99 = bl_str(" ", 1);
BVal t100 = bl_op(BOP_ADD, t98, t99, 51);
BVal t101 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t102[1];
BVal t103 = bl_newlist();
BVal t104 = bl_num(1);
bl_list_add(t103, t104);
t102[0] = t103;
BVal t105 = bl_call(t101, t102, 1, 51);
BVal t106 = bl_op(BOP_ADD, t100, t105, 51);
BVal t107 = bl_str(" ", 1);
BVal t108 = bl_op(BOP_ADD, t106, t107, 51);
BVal t109 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t110[1];
BVal t111 = bl_getnative("\xE5""\x8D""\xB0""");
t110[0] = t111;
BVal t112 = bl_call(t109, t110, 1, 51);
BVal t113 = bl_op(BOP_ADD, t108, t112, 51);
t87[0] = t113;
BVal t114 = bl_call(t86, t87, 1, 51);
(void)t114;
bl_ln = 52;
BVal t115 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t116[1];
BVal t117 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t118[1];
BVal t119 = bl_null();
t118[0] = t119;
BVal t120 = bl_call(t117, t118, 1, 52);
t116[0] = t120;
BVal t121 = bl_call(t115, t116, 1, 52);
(void)t121;
bl_ln = 55;
BVal t122 = bl_str("B.L.\xE7""\x9C""\x9F""\xE5""\xA5""\xBD""\xE7""\x94""\xA8""", 13);
gv__ue8_uaf_u8d = t122;
bl_ln = 56;
BVal t123 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t124[1];
BVal t125 = bl_num(0);
BVal t126 = bl_index(gv__ue8_uaf_u8d, t125, 56);
BVal t127 = bl_num(1);
BVal t128 = bl_un(BOP_NEG, t127, 56);
BVal t129 = bl_index(gv__ue8_uaf_u8d, t128, 56);
BVal t130 = bl_op(BOP_ADD, t126, t129, 56);
t124[0] = t130;
BVal t131 = bl_call(t123, t124, 1, 56);
(void)t131;
bl_ln = 59;
bl_ln = 62;
BVal t132 = bl_num(0);
BVal t133;
if (!bl_truth(t132)) {
t133 = t132;
} else {
BVal t134[1];
BVal t135 = bl_call(gf__ue4_ubc_u9a_ue7_u82_ub8, t134, 0, 62);
t133 = t135;
}
if (bl_truth(t133)) {
bl_ln = 63;
BVal t136 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t137[1];
BVal t138 = bl_str("\xE4""\xB8""\x8D""\xE8""\xAF""\xA5""\xE5""\x88""\xB0""\xE8""\xBF""\x99""", 12);
t137[0] = t138;
BVal t139 = bl_call(t136, t137, 1, 63);
(void)t139;
} else {
bl_ln = 65;
BVal t140 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t141[1];
BVal t142 = bl_str("\xE7""\x9F""\xAD""\xE8""\xB7""\xAF""\xE7""\x94""\x9F""\xE6""\x95""\x88""", 12);
t141[0] = t142;
BVal t143 = bl_call(t140, t141, 1, 65);
(void)t143;
}
    return 0;
}
