/* 这个文件由 B.L. 编译器自动生成，别手改，改 .bl 再重新编 */
#include "blrt.h"
#include <windows.h>

static BVal gv__ue8_ua1_ua8;
static BVal gv__ue8_uae_ua1_ue6_u95_ub0;
static BVal gv__ue5_u92_u8c;
static BVal gv_i;
static BVal gv_k;
static BVal gv__ue5_ua4_u96;
static BVal gv_j;
static BVal gv__ue7_ub4_uaf_ue8_uae_ua1;
static BVal gv__ue7_uac_ua6;
static BVal gf__ue9_u98_ub6_ue4_ub9_u98;
static BVal gf__ue6_u96_u90_ue6_ub3_ua2;
static BVal gf__ue5_u8a_ua0_ue4_ub8_u80;
static BVal gf__ue7_ubf_ubb_ue5_u80_u8d;

static BVal fn__ue9_u98_ub6_ue4_ub9_u98(BVal *a, int n);
static BVal fn__ue6_u96_u90_ue6_ub3_ua2(BVal *a, int n);
static BVal fn__ue5_u8a_ua0_ue4_ub8_u80(BVal *a, int n);
static BVal fn__ue7_ubf_ubb_ue5_u80_u8d(BVal *a, int n);

static BVal fn__ue9_u98_ub6_ue4_ub9_u98(BVal *a, int n) {
    (void)n; (void)a;
    BVal v_n = a[0];
bl_ln = 30;
BVal t1 = bl_num(1);
BVal t2 = bl_op(BOP_LE, v_n, t1, 30);
if (bl_truth(t2)) {
bl_ln = 31;
BVal t3 = bl_num(1);
return t3;
}
bl_ln = 33;
BVal t4[1];
BVal t5 = bl_num(1);
BVal t6 = bl_op(BOP_SUB, v_n, t5, 33);
t4[0] = t6;
BVal t7 = bl_call(gf__ue9_u98_ub6_ue4_ub9_u98, t4, 1, 33);
BVal t8 = bl_op(BOP_MUL, v_n, t7, 33);
return t8;
    return bl_null();
}

static BVal fn__ue6_u96_u90_ue6_ub3_ua2(BVal *a, int n) {
    (void)n; (void)a;
    BVal v_a = a[0];
bl_ln = 38;
BVal t1 = bl_num(2);
BVal t2 = bl_op(BOP_LT, v_a, t1, 38);
if (bl_truth(t2)) {
bl_ln = 39;
return v_a;
}
bl_ln = 41;
BVal t3[1];
BVal t4 = bl_num(1);
BVal t5 = bl_op(BOP_SUB, v_a, t4, 41);
t3[0] = t5;
BVal t6 = bl_call(gf__ue6_u96_u90_ue6_ub3_ua2, t3, 1, 41);
BVal t7[1];
BVal t8 = bl_num(2);
BVal t9 = bl_op(BOP_SUB, v_a, t8, 41);
t7[0] = t9;
BVal t10 = bl_call(gf__ue6_u96_u90_ue6_ub3_ua2, t7, 1, 41);
BVal t11 = bl_op(BOP_ADD, t6, t10, 41);
return t11;
    return bl_null();
}

static BVal fn__ue5_u8a_ua0_ue4_ub8_u80(BVal *a, int n) {
    (void)n; (void)a;
bl_ln = 48;
BVal t1 = bl_num(1);
BVal t2 = bl_op(BOP_ADD, gv__ue8_uae_ua1_ue6_u95_ub0, t1, 48);
gv__ue8_uae_ua1_ue6_u95_ub0 = t2;
bl_ln = 49;
return gv__ue8_uae_ua1_ue6_u95_ub0;
    return bl_null();
}

static BVal fn__ue7_ubf_ubb_ue5_u80_u8d(BVal *a, int n) {
    (void)n; (void)a;
    BVal v_x = a[0];
bl_ln = 111;
BVal t1 = bl_num(2);
BVal t2 = bl_op(BOP_MUL, v_x, t1, 111);
v_x = t2;
bl_ln = 112;
return v_x;
    return bl_null();
}

int main(void) {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    bl_ln = 0;
    gf__ue9_u98_ub6_ue4_ub9_u98 = bl_makefunc(fn__ue9_u98_ub6_ue4_ub9_u98, "\xE9""\x98""\xB6""\xE4""\xB9""\x98""", 1);
    gf__ue6_u96_u90_ue6_ub3_ua2 = bl_makefunc(fn__ue6_u96_u90_ue6_ub3_ua2, "\xE6""\x96""\x90""\xE6""\xB3""\xA2""", 1);
    gf__ue5_u8a_ua0_ue4_ub8_u80 = bl_makefunc(fn__ue5_u8a_ua0_ue4_ub8_u80, "\xE5""\x8A""\xA0""\xE4""\xB8""\x80""", 0);
    gf__ue7_ubf_ubb_ue5_u80_u8d = bl_makefunc(fn__ue7_ubf_ubb_ue5_u80_u8d, "\xE7""\xBF""\xBB""\xE5""\x80""\x8D""", 1);
bl_ln = 4;
BVal t1 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t2[1];
BVal t3 = bl_num(1);
BVal t4 = bl_num(2);
BVal t5 = bl_num(3);
BVal t6 = bl_op(BOP_MUL, t4, t5, 4);
BVal t7 = bl_op(BOP_ADD, t3, t6, 4);
t2[0] = t7;
BVal t8 = bl_call(t1, t2, 1, 4);
(void)t8;
bl_ln = 5;
BVal t9 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t10[1];
BVal t11 = bl_num(7);
BVal t12 = bl_num(2);
BVal t13 = bl_op(BOP_DIV, t11, t12, 5);
t10[0] = t13;
BVal t14 = bl_call(t9, t10, 1, 5);
(void)t14;
bl_ln = 6;
BVal t15 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t16[1];
BVal t17 = bl_num(2);
BVal t18 = bl_num(5);
BVal t19 = bl_op(BOP_SUB, t17, t18, 6);
t16[0] = t19;
BVal t20 = bl_call(t15, t16, 1, 6);
(void)t20;
bl_ln = 7;
BVal t21 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t22[1];
BVal t23 = bl_str("abc", 3);
BVal t24 = bl_num(1);
BVal t25 = bl_op(BOP_ADD, t23, t24, 7);
BVal t26 = bl_str("d", 1);
BVal t27 = bl_op(BOP_ADD, t25, t26, 7);
t22[0] = t27;
BVal t28 = bl_call(t21, t22, 1, 7);
(void)t28;
bl_ln = 8;
BVal t29 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t30[1];
BVal t31 = bl_null();
t30[0] = t31;
BVal t32 = bl_call(t29, t30, 1, 8);
(void)t32;
bl_ln = 11;
BVal t33 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t34[1];
BVal t35 = bl_num(1);
BVal t36 = bl_num(1);
BVal t37 = bl_op(BOP_EQ, t35, t36, 11);
t34[0] = t37;
BVal t38 = bl_call(t33, t34, 1, 11);
(void)t38;
bl_ln = 12;
BVal t39 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t40[1];
BVal t41 = bl_str("a", 1);
BVal t42 = bl_str("a", 1);
BVal t43 = bl_op(BOP_EQ, t41, t42, 12);
t40[0] = t43;
BVal t44 = bl_call(t39, t40, 1, 12);
(void)t44;
bl_ln = 13;
BVal t45 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t46[1];
BVal t47 = bl_num(1);
BVal t48 = bl_num(2);
BVal t49 = bl_op(BOP_NE, t47, t48, 13);
t46[0] = t49;
BVal t50 = bl_call(t45, t46, 1, 13);
(void)t50;
bl_ln = 14;
BVal t51 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t52[1];
BVal t53 = bl_num(2);
BVal t54 = bl_num(3);
BVal t55 = bl_op(BOP_LT, t53, t54, 14);
BVal t56;
if (!bl_truth(t55)) {
t56 = t55;
} else {
BVal t57 = bl_num(3);
BVal t58 = bl_num(3);
BVal t59 = bl_op(BOP_LE, t57, t58, 14);
t56 = t59;
}
t52[0] = t56;
BVal t60 = bl_call(t51, t52, 1, 14);
(void)t60;
bl_ln = 15;
BVal t61 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t62[1];
BVal t63 = bl_num(0);
BVal t64 = bl_un(BOP_NOT, t63, 15);
BVal t65;
if (bl_truth(t64)) {
t65 = t64;
} else {
BVal t66 = bl_num(0);
t65 = t66;
}
t62[0] = t65;
BVal t67 = bl_call(t61, t62, 1, 15);
(void)t67;
bl_ln = 16;
BVal t68 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t69[1];
BVal t70 = bl_num(1);
BVal t71;
if (!bl_truth(t70)) {
t71 = t70;
} else {
BVal t72 = bl_num(2);
t71 = t72;
}
t69[0] = t71;
BVal t73 = bl_call(t68, t69, 1, 16);
(void)t73;
bl_ln = 17;
BVal t74 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t75[1];
BVal t76 = bl_num(0);
BVal t77;
if (bl_truth(t76)) {
t77 = t76;
} else {
BVal t78 = bl_num(0);
t77 = t78;
}
t75[0] = t77;
BVal t79 = bl_call(t74, t75, 1, 17);
(void)t79;
bl_ln = 20;
BVal t80 = bl_newlist();
BVal t81 = bl_num(1);
bl_list_add(t80, t81);
BVal t82 = bl_num(2);
bl_list_add(t80, t82);
BVal t83 = bl_num(3);
bl_list_add(t80, t83);
gv__ue8_ua1_ua8 = t80;
bl_ln = 21;
BVal t84 = bl_getnative("\xE8""\xBF""\xBD""\xE5""\x8A""\xA0""");
BVal t85[2];
t85[0] = gv__ue8_ua1_ua8;
BVal t86 = bl_num(4);
t85[1] = t86;
BVal t87 = bl_call(t84, t85, 2, 21);
(void)t87;
bl_ln = 22;
BVal t88 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t89[1];
BVal t90 = bl_getnative("\xE9""\x95""\xBF""");
BVal t91[1];
t91[0] = gv__ue8_ua1_ua8;
BVal t92 = bl_call(t90, t91, 1, 22);
t89[0] = t92;
BVal t93 = bl_call(t88, t89, 1, 22);
(void)t93;
bl_ln = 23;
BVal t94 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t95[1];
BVal t96 = bl_num(0);
BVal t97 = bl_index(gv__ue8_ua1_ua8, t96, 23);
t95[0] = t97;
BVal t98 = bl_call(t94, t95, 1, 23);
(void)t98;
bl_ln = 24;
BVal t99 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t100[1];
BVal t101 = bl_num(1);
BVal t102 = bl_un(BOP_NEG, t101, 24);
BVal t103 = bl_index(gv__ue8_ua1_ua8, t102, 24);
t100[0] = t103;
BVal t104 = bl_call(t99, t100, 1, 24);
(void)t104;
bl_ln = 25;
BVal t105 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t106[1];
BVal t107 = bl_getnative("\xE5""\xBC""\xB9""\xE5""\x87""\xBA""");
BVal t108[1];
t108[0] = gv__ue8_ua1_ua8;
BVal t109 = bl_call(t107, t108, 1, 25);
t106[0] = t109;
BVal t110 = bl_call(t105, t106, 1, 25);
(void)t110;
bl_ln = 26;
BVal t111 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t112[1];
BVal t113 = bl_getnative("\xE9""\x95""\xBF""");
BVal t114[1];
t114[0] = gv__ue8_ua1_ua8;
BVal t115 = bl_call(t113, t114, 1, 26);
t112[0] = t115;
BVal t116 = bl_call(t111, t112, 1, 26);
(void)t116;
bl_ln = 29;
bl_ln = 35;
BVal t117 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t118[1];
BVal t119[1];
BVal t120 = bl_num(5);
t119[0] = t120;
BVal t121 = bl_call(gf__ue9_u98_ub6_ue4_ub9_u98, t119, 1, 35);
t118[0] = t121;
BVal t122 = bl_call(t117, t118, 1, 35);
(void)t122;
bl_ln = 37;
bl_ln = 43;
BVal t123 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t124[1];
BVal t125[1];
BVal t126 = bl_num(10);
t125[0] = t126;
BVal t127 = bl_call(gf__ue6_u96_u90_ue6_ub3_ua2, t125, 1, 43);
t124[0] = t127;
BVal t128 = bl_call(t123, t124, 1, 43);
(void)t128;
bl_ln = 46;
BVal t129 = bl_num(0);
gv__ue8_uae_ua1_ue6_u95_ub0 = t129;
bl_ln = 47;
bl_ln = 51;
BVal t130[1];
BVal t131 = bl_call(gf__ue5_u8a_ua0_ue4_ub8_u80, t130, 0, 51);
(void)t131;
bl_ln = 52;
BVal t132[1];
BVal t133 = bl_call(gf__ue5_u8a_ua0_ue4_ub8_u80, t132, 0, 52);
(void)t133;
bl_ln = 53;
BVal t134 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t135[1];
t135[0] = gv__ue8_uae_ua1_ue6_u95_ub0;
BVal t136 = bl_call(t134, t135, 1, 53);
(void)t136;
bl_ln = 56;
BVal t137 = bl_num(0);
gv__ue5_u92_u8c = t137;
bl_ln = 57;
BVal t138 = bl_getnative("\xE8""\x8C""\x83""\xE5""\x9B""\xB4""");
BVal t139[2];
BVal t140 = bl_num(0);
t139[0] = t140;
BVal t141 = bl_num(10);
t139[1] = t141;
BVal t142 = bl_call(t138, t139, 2, 57);
{
int t143 = 0, t144 = bl_iter_count(t142, 57);
for (; t143 < t144; t143++) {
gv_i = bl_iter_at(t142, t143, 57);
bl_ln = 58;
BVal t145 = bl_num(5);
BVal t146 = bl_op(BOP_EQ, gv_i, t145, 58);
if (bl_truth(t146)) {
bl_ln = 59;
continue;
}
bl_ln = 61;
BVal t147 = bl_num(8);
BVal t148 = bl_op(BOP_EQ, gv_i, t147, 61);
if (bl_truth(t148)) {
bl_ln = 62;
break;
}
bl_ln = 64;
BVal t149 = bl_op(BOP_ADD, gv__ue5_u92_u8c, gv_i, 64);
gv__ue5_u92_u8c = t149;
}
}
bl_ln = 66;
BVal t150 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t151[1];
t151[0] = gv__ue5_u92_u8c;
BVal t152 = bl_call(t150, t151, 1, 66);
(void)t152;
bl_ln = 68;
BVal t153 = bl_num(0);
gv_k = t153;
bl_ln = 69;
for (;;) {
BVal t154 = bl_num(3);
BVal t155 = bl_op(BOP_LT, gv_k, t154, 69);
if (!bl_truth(t155)) break;
bl_ln = 70;
BVal t156 = bl_num(1);
BVal t157 = bl_op(BOP_ADD, gv_k, t156, 70);
gv_k = t157;
}
bl_ln = 72;
BVal t158 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t159[1];
t159[0] = gv_k;
BVal t160 = bl_call(t158, t159, 1, 72);
(void)t160;
bl_ln = 75;
BVal t161 = bl_num(0);
gv__ue5_ua4_u96 = t161;
bl_ln = 76;
BVal t162 = bl_getnative("\xE8""\x8C""\x83""\xE5""\x9B""\xB4""");
BVal t163[2];
BVal t164 = bl_num(0);
t163[0] = t164;
BVal t165 = bl_num(3);
t163[1] = t165;
BVal t166 = bl_call(t162, t163, 2, 76);
{
int t167 = 0, t168 = bl_iter_count(t166, 76);
for (; t167 < t168; t167++) {
gv_i = bl_iter_at(t166, t167, 76);
bl_ln = 77;
BVal t169 = bl_getnative("\xE8""\x8C""\x83""\xE5""\x9B""\xB4""");
BVal t170[2];
BVal t171 = bl_num(0);
t170[0] = t171;
BVal t172 = bl_num(3);
t170[1] = t172;
BVal t173 = bl_call(t169, t170, 2, 77);
{
int t174 = 0, t175 = bl_iter_count(t173, 77);
for (; t174 < t175; t174++) {
gv_j = bl_iter_at(t173, t174, 77);
bl_ln = 78;
BVal t176 = bl_num(1);
BVal t177 = bl_op(BOP_EQ, gv_j, t176, 78);
if (bl_truth(t177)) {
bl_ln = 79;
break;
}
bl_ln = 81;
BVal t178 = bl_num(1);
BVal t179 = bl_op(BOP_ADD, gv__ue5_ua4_u96, t178, 81);
gv__ue5_ua4_u96 = t179;
}
}
}
}
bl_ln = 84;
BVal t180 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t181[1];
t181[0] = gv__ue5_ua4_u96;
BVal t182 = bl_call(t180, t181, 1, 84);
(void)t182;
bl_ln = 87;
BVal t183 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t184[1];
BVal t185 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t186[1];
BVal t187 = bl_num(1);
t186[0] = t187;
BVal t188 = bl_call(t185, t186, 1, 87);
t184[0] = t188;
BVal t189 = bl_call(t183, t184, 1, 87);
(void)t189;
bl_ln = 88;
BVal t190 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t191[1];
BVal t192 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t193[1];
BVal t194 = bl_str("s", 1);
t193[0] = t194;
BVal t195 = bl_call(t192, t193, 1, 88);
t191[0] = t195;
BVal t196 = bl_call(t190, t191, 1, 88);
(void)t196;
bl_ln = 89;
BVal t197 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t198[1];
BVal t199 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t200[1];
BVal t201 = bl_newlist();
BVal t202 = bl_num(1);
bl_list_add(t201, t202);
t200[0] = t201;
BVal t203 = bl_call(t199, t200, 1, 89);
t198[0] = t203;
BVal t204 = bl_call(t197, t198, 1, 89);
(void)t204;
bl_ln = 90;
BVal t205 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t206[1];
BVal t207 = bl_getnative("\xE7""\xB1""\xBB""\xE5""\x9E""\x8B""");
BVal t208[1];
BVal t209 = bl_getnative("\xE5""\x8D""\xB0""");
t208[0] = t209;
BVal t210 = bl_call(t207, t208, 1, 90);
t206[0] = t210;
BVal t211 = bl_call(t205, t206, 1, 90);
(void)t211;
bl_ln = 91;
BVal t212 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t213[1];
BVal t214 = bl_getnative("\xE6""\x95""\xB0""");
BVal t215[1];
BVal t216 = bl_str("12", 2);
t215[0] = t216;
BVal t217 = bl_call(t214, t215, 1, 91);
t213[0] = t217;
BVal t218 = bl_call(t212, t213, 1, 91);
(void)t218;
bl_ln = 92;
BVal t219 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t220[1];
BVal t221 = bl_getnative("\xE5""\xAD""\x97""");
BVal t222[1];
BVal t223 = bl_num(34);
t222[0] = t223;
BVal t224 = bl_call(t221, t222, 1, 92);
t220[0] = t224;
BVal t225 = bl_call(t219, t220, 1, 92);
(void)t225;
bl_ln = 93;
BVal t226 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t227[1];
BVal t228 = bl_getnative("\xE7""\xBB""\x9D""\xE5""\xAF""\xB9""\xE5""\x80""\xBC""");
BVal t229[1];
BVal t230 = bl_num(7);
BVal t231 = bl_un(BOP_NEG, t230, 93);
t229[0] = t231;
BVal t232 = bl_call(t228, t229, 1, 93);
t227[0] = t232;
BVal t233 = bl_call(t226, t227, 1, 93);
(void)t233;
bl_ln = 94;
BVal t234 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t235[1];
BVal t236 = bl_getnative("\xE7""\xBB""\x9D""\xE5""\xAF""\xB9""\xE5""\x80""\xBC""");
BVal t237[1];
BVal t238 = bl_num(7);
t237[0] = t238;
BVal t239 = bl_call(t236, t237, 1, 94);
t235[0] = t239;
BVal t240 = bl_call(t234, t235, 1, 94);
(void)t240;
bl_ln = 97;
BVal t241 = bl_num(0);
if (bl_truth(t241)) {
bl_ln = 97;
BVal t242 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t243[1];
BVal t244 = bl_str("\xE9""\x9B""\xB6""\xE6""\x98""\xAF""\xE7""\x9C""\x9F""", 9);
t243[0] = t244;
BVal t245 = bl_call(t242, t243, 1, 97);
(void)t245;
} else {
bl_ln = 97;
BVal t246 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t247[1];
BVal t248 = bl_str("\xE9""\x9B""\xB6""\xE6""\x98""\xAF""\xE5""\x81""\x87""", 9);
t247[0] = t248;
BVal t249 = bl_call(t246, t247, 1, 97);
(void)t249;
}
bl_ln = 98;
BVal t250 = bl_str("", 0);
if (bl_truth(t250)) {
bl_ln = 98;
BVal t251 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t252[1];
BVal t253 = bl_str("\xE7""\xA9""\xBA""\xE4""\xB8""\xB2""\xE6""\x98""\xAF""\xE7""\x9C""\x9F""", 12);
t252[0] = t253;
BVal t254 = bl_call(t251, t252, 1, 98);
(void)t254;
} else {
bl_ln = 98;
BVal t255 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t256[1];
BVal t257 = bl_str("\xE7""\xA9""\xBA""\xE4""\xB8""\xB2""\xE6""\x98""\xAF""\xE5""\x81""\x87""", 12);
t256[0] = t257;
BVal t258 = bl_call(t255, t256, 1, 98);
(void)t258;
}
bl_ln = 99;
BVal t259 = bl_newlist();
if (bl_truth(t259)) {
bl_ln = 99;
BVal t260 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t261[1];
BVal t262 = bl_str("\xE7""\xA9""\xBA""\xE8""\xA1""\xA8""\xE6""\x98""\xAF""\xE7""\x9C""\x9F""", 12);
t261[0] = t262;
BVal t263 = bl_call(t260, t261, 1, 99);
(void)t263;
} else {
bl_ln = 99;
BVal t264 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t265[1];
BVal t266 = bl_str("\xE7""\xA9""\xBA""\xE8""\xA1""\xA8""\xE6""\x98""\xAF""\xE5""\x81""\x87""", 12);
t265[0] = t266;
BVal t267 = bl_call(t264, t265, 1, 99);
(void)t267;
}
bl_ln = 100;
BVal t268 = bl_null();
if (bl_truth(t268)) {
bl_ln = 100;
BVal t269 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t270[1];
BVal t271 = bl_str("\xE7""\xA9""\xBA""\xE6""\x98""\xAF""\xE7""\x9C""\x9F""", 9);
t270[0] = t271;
BVal t272 = bl_call(t269, t270, 1, 100);
(void)t272;
} else {
bl_ln = 100;
BVal t273 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t274[1];
BVal t275 = bl_str("\xE7""\xA9""\xBA""\xE6""\x98""\xAF""\xE5""\x81""\x87""", 9);
t274[0] = t275;
BVal t276 = bl_call(t273, t274, 1, 100);
(void)t276;
}
bl_ln = 103;
BVal t277 = bl_str("", 0);
gv__ue7_ub4_uaf_ue8_uae_ua1 = t277;
bl_ln = 104;
BVal t278 = bl_str("B.L.", 4);
{
int t279 = 0, t280 = bl_iter_count(t278, 104);
for (; t279 < t280; t279++) {
gv__ue7_uac_ua6 = bl_iter_at(t278, t279, 104);
bl_ln = 105;
BVal t281 = bl_op(BOP_ADD, gv__ue7_ub4_uaf_ue8_uae_ua1, gv__ue7_uac_ua6, 105);
BVal t282 = bl_str("-", 1);
BVal t283 = bl_op(BOP_ADD, t281, t282, 105);
gv__ue7_ub4_uaf_ue8_uae_ua1 = t283;
}
}
bl_ln = 107;
BVal t284 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t285[1];
t285[0] = gv__ue7_ub4_uaf_ue8_uae_ua1;
BVal t286 = bl_call(t284, t285, 1, 107);
(void)t286;
bl_ln = 110;
bl_ln = 114;
BVal t287 = bl_getnative("\xE5""\x8D""\xB0""");
BVal t288[1];
BVal t289[1];
BVal t290 = bl_num(21);
t289[0] = t290;
BVal t291 = bl_call(gf__ue7_ubf_ubb_ue5_u80_u8d, t289, 1, 114);
t288[0] = t291;
BVal t292 = bl_call(t287, t288, 1, 114);
(void)t292;
    return 0;
}
