/* One or two instructions of every name in SVE, SVE2, SME and SME2, each with
   the word it stands for. The program jumps over them, so a processor without
   them runs it. Each function returns 0, or the number of the first
   instruction that has another word. */
#define TEXT(text, word) text "\n"
#define WORD(text, word) word,
#if defined(__aarch64__)
#define CHECKED(name, processor, list) \
int name(void) { \
    static const unsigned int expected[] = { list(WORD) }; \
    const unsigned int *found; \
    int i; \
    __asm__("adr %0, 77f\n" "b 78f\n" ".arch " processor "\n" "77:\n" list(TEXT) "78:" : "=r"(found)); \
    for (i = 0; i < (int)(sizeof expected / 4); i++) { if (found[i] != expected[i]) return i + 1; } \
    return 0; \
}
#else
#define CHECKED(name, processor, list) int name(void) { return 0; }
#endif

#define SVE(I) \
    I("fmov z0.h, #1.8750e-01", 0x2579c900) \
    I("fmov z0.d, p0/m, #-3.0e+00", 0x05d0d100) \
    I("mov z1.b, b0", 0x05212001) \
    I("mov z0.d, #-1, lsl #8", 0x25f8ffe0) \
    I("movs p0.b, p0.b", 0x25c04000) \
    I("not p1.b, p0/z, p0.b", 0x25004201) \
    I("nots p1.b, p0/z, p0.b", 0x25404201) \
    I("abs z0.b, p7/m, z0.b", 0x0416bc00) \
    I("add z0.h, z31.h, z0.h", 0x046003e0) \
    I("add z0.d, z0.d, #0x8000", 0x25e0f000) \
    I("addpl x0, x2, #0", 0x04625000) \
    I("addvl x0, x2, #0", 0x04225000) \
    I("adr z0.d, [z0.d, z0.d, sxtw #3]", 0x0420ac00) \
    I("adr z0.d, [z31.d, z0.d]", 0x04e0a3e0) \
    I("and z1.s, z1.s, #0x1", 0x05800001) \
    I("and z3.d, p0/m, z3.d, z0.d", 0x04da0003) \
    I("ands p0.b, p0/z, p0.b, p4.b", 0x25444000) \
    I("andv b0, p7, z0.b", 0x041a3c00) \
    I("asr z0.h, z31.h, z0.d", 0x046083e0) \
    I("asr z0.s, p2/m, z0.s, #16", 0x04408a00) \
    I("asrd z0.b, p0/m, z0.b, #7", 0x04048120) \
    I("asrr z3.b, p0/m, z3.b, z0.b", 0x04148003) \
    I("bic z3.b, p0/m, z3.b, z0.b", 0x041b0003) \
    I("bic z3.d, p0/m, z3.d, z0.d", 0x04db0003) \
    I("bics p0.b, p0/z, p15.b, p0.b", 0x254041f0) \
    I("brka p0.b, p15/z, p0.b", 0x25107c00) \
    I("brkas p0.b, p15/z, p0.b", 0x25507c00) \
    I("brkb p0.b, p15/z, p0.b", 0x25907c00) \
    I("brkbs p0.b, p15/z, p0.b", 0x25d07c00) \
    I("brkn p0.b, p0/z, p3.b, p0.b", 0x25184060) \
    I("brkns p0.b, p0/z, p3.b, p0.b", 0x25584060) \
    I("brkpa p0.b, p0/z, p15.b, p0.b", 0x2500c1e0) \
    I("brkpas p0.b, p0/z, p15.b, p0.b", 0x2540c1e0) \
    I("brkpb p0.b, p0/z, p15.b, p0.b", 0x2500c1f0) \
    I("brkpbs p0.b, p0/z, p15.b, p0.b", 0x2540c1f0) \
    I("clasta z3.h, p0, z3.h, z0.h", 0x05688003) \
    I("clasta x3, p0, x3, z0.d", 0x05f0a003) \
    I("clastb z3.h, p0, z3.h, z0.h", 0x05698003) \
    I("clastb x3, p0, x3, z0.d", 0x05f1a003) \
    I("cls z0.b, p7/m, z0.b", 0x0418bc00) \
    I("clz z0.b, p7/m, z0.b", 0x0419bc00) \
    I("cmpeq p0.h, p0/z, z31.h, z0.d", 0x244023e0) \
    I("cmpeq p0.d, p0/z, z3.d, #0", 0x25c08060) \
    I("cmpge p0.h, p0/z, z31.h, z0.d", 0x244043e0) \
    I("cmpge p0.d, p0/z, z3.d, #0", 0x25c00060) \
    I("cmpgt p0.h, p0/z, z31.h, z0.d", 0x244043f0) \
    I("cmpgt p0.d, p0/z, z3.d, #0", 0x25c00070) \
    I("cmphi p0.h, p2/z, z0.h, z0.h", 0x24400810) \
    I("cmphi p0.s, p0/z, z0.s, #63", 0x24afc010) \
    I("cmphs p0.h, p2/z, z0.h, z0.h", 0x24400800) \
    I("cmphs p0.s, p0/z, z0.s, #63", 0x24afc000) \
    I("cmple p0.h, p0/z, z31.h, z0.d", 0x244063f0) \
    I("cmple p0.d, p0/z, z3.d, #0", 0x25c02070) \
    I("cmplo p0.h, p0/z, z31.h, z0.d", 0x2440e3e0) \
    I("cmplo p0.s, p0/z, z0.s, #63", 0x24afe000) \
    I("cmpls p0.h, p0/z, z31.h, z0.d", 0x2440e3f0) \
    I("cmpls p0.s, p0/z, z0.s, #63", 0x24afe010) \
    I("cmplt p0.h, p0/z, z31.h, z0.d", 0x244063e0) \
    I("cmplt p0.d, p0/z, z3.d, #0", 0x25c02060) \
    I("cmpne p0.h, p0/z, z31.h, z0.d", 0x244023f0) \
    I("cmpne p0.d, p0/z, z3.d, #0", 0x25c08070) \
    I("cnot z0.b, p7/m, z0.b", 0x041bbc00) \
    I("cnt z0.b, p7/m, z0.b", 0x041abc00) \
    I("cntb xzr, pow2", 0x0420e01f) \
    I("cntb x0", 0x0420e3e0) \
    I("cntd xzr, pow2", 0x04e0e01f) \
    I("cntd x0", 0x04e0e3e0) \
    I("cnth xzr, pow2", 0x0460e01f) \
    I("cnth x0", 0x0460e3e0) \
    I("cntp xzr, p0, p0.b", 0x2520801f) \
    I("cntp x0, p0, p3.d", 0x25e08060) \
    I("cntw xzr, pow2", 0x04a0e01f) \
    I("cntw x0", 0x04a0e3e0) \
    I("compact z0.s, p7, z0.s", 0x05a19c00) \
    I("ctermeq wzr, w0", 0x25a023e0) \
    I("ctermeq xzr, x0", 0x25e023e0) \
    I("ctermne wzr, w0", 0x25a023f0) \
    I("ctermne xzr, x0", 0x25e023f0) \
    I("decb xzr, pow2", 0x0430e41f) \
    I("decb x0", 0x0430e7e0) \
    I("decd z0.d, vl16", 0x04f0c520) \
    I("decd x0", 0x04f0e7e0) \
    I("dech z0.h, vl16", 0x0470c520) \
    I("dech x0", 0x0470e7e0) \
    I("decp z1.s, p0.s", 0x25ad8001) \
    I("decp x0, p2.d", 0x25ed8840) \
    I("decw z0.s, vl16", 0x04b0c520) \
    I("decw x0", 0x04b0e7e0) \
    I("dupm z0.s, #0x7f", 0x05c000c0) \
    I("dupm z0.b, #0xe3", 0x05c01e80) \
    I("eor z1.s, z1.s, #0x1", 0x05400001) \
    I("eor z3.d, p0/m, z3.d, z0.d", 0x04d90003) \
    I("eors p0.b, p0/z, p0.b, p4.b", 0x25444200) \
    I("eorv b0, p7, z0.b", 0x04193c00) \
    I("ext z0.b, z0.b, z0.b, #127", 0x052f1c00) \
    I("fabd z3.h, p0/m, z3.h, z0.h", 0x65488003) \
    I("fabs z0.h, p7/m, z0.h", 0x045cbc00) \
    I("facge p0.h, p2/z, z0.h, z0.h", 0x6540c810) \
    I("facgt p0.h, p2/z, z0.h, z0.h", 0x6540e810) \
    I("fadd z0.s, z31.s, z0.s", 0x658003e0) \
    I("fadd v13.2s, v3.2s, v15.2s", 0x0e2fd46d) \
    I("fadda h3, p0, h3, z0.h", 0x65582003) \
    I("faddv h0, p7, z0.h", 0x65403c00) \
    I("fcadd z0.s, p0/m, z0.s, z4.s, #90", 0x64808080) \
    I("fcadd v13.4s, v3.4s, v15.4s, #90", 0x6e8fe46d) \
    I("fcmla z0.s, p0/m, z0.s, z31.s, #0", 0x649f0000) \
    I("fcmla v2.4s, v14.4s, v4.s[1], #90", 0x6f8439c2) \
    I("fcmeq p0.s, p7/z, z0.s, #0.0", 0x65923c00) \
    I("fcmeq p0.s, p0/z, z31.s, z0.s", 0x658063e0) \
    I("fcmge p0.s, p7/z, z0.s, #0.0", 0x65903c00) \
    I("fcmge p0.s, p2/z, z0.s, z0.s", 0x65804800) \
    I("fcmgt p0.s, p7/z, z0.s, #0.0", 0x65903c10) \
    I("fcmgt p0.s, p2/z, z0.s, z0.s", 0x65804810) \
    I("fcmle p0.h, p7/z, z0.h, #0.0", 0x65513c10) \
    I("fcmlt p0.h, p7/z, z0.h, #0.0", 0x65513c00) \
    I("fcmne p0.s, p7/z, z0.s, #0.0", 0x65933c00) \
    I("fcmne p0.s, p0/z, z31.s, z0.s", 0x658063f0) \
    I("fcmuo p0.h, p0/z, z31.h, z0.h", 0x6540c3e0) \
    I("fcvt z0.s, p7/m, z0.h", 0x6589bc00) \
    I("fcvt z0.s, p7/m, z0.d", 0x65cabc00) \
    I("fcvtzs z0.s, p7/m, z0.h", 0x655cbc00) \
    I("fcvtzs z0.d, p7/m, z0.s", 0x65dcbc00) \
    I("fcvtzu z0.s, p7/m, z0.h", 0x655dbc00) \
    I("fcvtzu z0.d, p7/m, z0.s", 0x65ddbc00) \
    I("fdiv z3.h, p0/m, z3.h, z0.h", 0x654d8003) \
    I("fdivr z3.h, p0/m, z3.h, z0.h", 0x654c8003) \
    I("fexpa z0.h, z2.h", 0x0460b840) \
    I("fmad z0.h, p0/m, z31.h, z0.h", 0x656083e0) \
    I("fmax z3.s, p0/m, z3.s, z0.s", 0x65868003) \
    I("fmax z0.s, p7/m, z0.s, #0.0", 0x659e9c00) \
    I("fmaxnm z3.s, p0/m, z3.s, z0.s", 0x65848003) \
    I("fmaxnm z0.s, p7/m, z0.s, #0.0", 0x659c9c00) \
    I("fmaxnmv h0, p7, z0.h", 0x65443c00) \
    I("fmaxv h0, p7, z0.h", 0x65463c00) \
    I("fmin z3.s, p0/m, z3.s, z0.s", 0x65878003) \
    I("fmin z0.s, p7/m, z0.s, #0.0", 0x659f9c00) \
    I("fminnm z3.s, p0/m, z3.s, z0.s", 0x65858003) \
    I("fminnm z0.s, p7/m, z0.s, #0.0", 0x659d9c00) \
    I("fminnmv h0, p7, z0.h", 0x65453c00) \
    I("fminv h0, p7, z0.h", 0x65473c00) \
    I("fmla z0.s, p0/m, z31.s, z0.s", 0x65a003e0) \
    I("fmla z0.s, z0.s, z4.s[1]", 0x64ac0000) \
    I("fmls z0.s, p0/m, z31.s, z0.s", 0x65a023e0) \
    I("fmls z0.s, z0.s, z4.s[1]", 0x64ac0400) \
    I("fmsb z0.h, p0/m, z31.h, z0.h", 0x6560a3e0) \
    I("fmul z0.s, z31.s, z0.s", 0x65800be0) \
    I("fmul z0.s, z0.s, z4.s[1]", 0x64ac2000) \
    I("fmulx z3.h, p0/m, z3.h, z0.h", 0x654a8003) \
    I("fneg z0.h, p7/m, z0.h", 0x045dbc00) \
    I("fnmad z0.h, p0/m, z31.h, z0.h", 0x6560c3e0) \
    I("fnmla z0.h, p0/m, z31.h, z0.h", 0x656043e0) \
    I("fnmls z0.h, p0/m, z31.h, z0.h", 0x656063e0) \
    I("fnmsb z0.h, p0/m, z31.h, z0.h", 0x6560e3e0) \
    I("frecpe z0.h, z2.h", 0x654e3040) \
    I("frecps z0.h, z31.h, z0.h", 0x65401be0) \
    I("frecpx z0.h, p7/m, z0.h", 0x654cbc00) \
    I("frinta z0.h, p7/m, z0.h", 0x6544bc00) \
    I("frinti z0.h, p7/m, z0.h", 0x6547bc00) \
    I("frintm z0.h, p7/m, z0.h", 0x6542bc00) \
    I("frintn z0.h, p7/m, z0.h", 0x6540bc00) \
    I("frintp z0.h, p7/m, z0.h", 0x6541bc00) \
    I("frintx z0.h, p7/m, z0.h", 0x6546bc00) \
    I("frintz z0.h, p7/m, z0.h", 0x6543bc00) \
    I("frsqrte z0.h, z2.h", 0x654f3040) \
    I("frsqrts z0.h, z31.h, z0.h", 0x65401fe0) \
    I("fscale z3.h, p0/m, z3.h, z0.h", 0x65498003) \
    I("fsqrt z0.h, p7/m, z0.h", 0x654dbc00) \
    I("fsub z0.s, z31.s, z0.s", 0x658007e0) \
    I("fsub z0.s, p7/m, z0.s, #0.5", 0x65999c00) \
    I("fsubr z3.s, p0/m, z3.s, z0.s", 0x65838003) \
    I("fsubr z0.s, p7/m, z0.s, #0.5", 0x659b9c00) \
    I("ftmad z0.h, z0.h, z0.h, #3", 0x65538000) \
    I("ftsmul z0.h, z31.h, z0.h", 0x65400fe0) \
    I("ftssel z0.h, z31.h, z0.h", 0x0460b3e0) \
    I("incb xzr, pow2", 0x0430e01f) \
    I("incb x0", 0x0430e3e0) \
    I("incd z0.d, vl16", 0x04f0c120) \
    I("incd x0", 0x04f0e3e0) \
    I("inch z0.h, vl16", 0x0470c120) \
    I("inch x0", 0x0470e3e0) \
    I("incp z1.s, p0.s", 0x25ac8001) \
    I("incp x0, p2.d", 0x25ec8840) \
    I("incw z0.s, vl16", 0x04b0c120) \
    I("incw x0", 0x04b0e3e0) \
    I("index z0.b, wzr, w0", 0x04204fe0) \
    I("index z0.d, #-1, x0", 0x04e04be0) \
    I("insr z0.b, wzr", 0x05243be0) \
    I("insr z0.s, s2", 0x05b43840) \
    I("lasta wzr, p0, z0.b", 0x0520a01f) \
    I("lasta s0, p7, z0.s", 0x05a29c00) \
    I("lastb wzr, p0, z0.b", 0x0521a01f) \
    I("lastb s0, p7, z0.s", 0x05a39c00) \
    I("ld1b {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x840043e0) \
    I("ld1b {z0.d}, p7/z, [z0.d]", 0xc420dc00) \
    I("ld1d {z0.d}, p0/z, [sp, x0, lsl #3]", 0xa5e043e0) \
    I("ld1d {z0.d}, p7/z, [z0.d]", 0xc5a0dc00) \
    I("ld1h {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x848043e0) \
    I("ld1h {z0.d}, p7/z, [z0.d]", 0xc4a0dc00) \
    I("ld1rb {z0.b}, p0/z, [sp]", 0x844083e0) \
    I("ld1rb {z0.d}, p0/z, [sp]", 0x8440e3e0) \
    I("ld1rd {z0.d}, p2/z, [x0]", 0x85c0e800) \
    I("ld1rh {z0.h}, p0/z, [sp]", 0x84c0a3e0) \
    I("ld1rh {z0.d}, p0/z, [sp]", 0x84c0e3e0) \
    I("ld1rsb {z0.d}, p0/z, [sp]", 0x85c083e0) \
    I("ld1rsb {z0.h}, p0/z, [sp]", 0x85c0c3e0) \
    I("ld1rsh {z0.d}, p0/z, [sp]", 0x854083e0) \
    I("ld1rsh {z0.s}, p0/z, [sp]", 0x8540a3e0) \
    I("ld1rsw {z0.d}, p2/z, [x0]", 0x84c08800) \
    I("ld1rqb {z0.b}, p0/z, [sp]", 0xa40023e0) \
    I("ld1rqb {z0.b}, p0/z, [x3, x0]", 0xa4000060) \
    I("ld1rqd {z0.d}, p0/z, [sp]", 0xa58023e0) \
    I("ld1rqd {z0.d}, p7/z, [x0, x0, lsl #3]", 0xa5801c00) \
    I("ld1rqh {z0.h}, p0/z, [sp]", 0xa48023e0) \
    I("ld1rqh {z0.h}, p7/z, [x0, x0, lsl #1]", 0xa4801c00) \
    I("ld1rqw {z0.s}, p0/z, [sp]", 0xa50023e0) \
    I("ld1rqw {z0.s}, p7/z, [x0, x0, lsl #2]", 0xa5001c00) \
    I("ld1rw {z0.s}, p0/z, [sp]", 0x8540c3e0) \
    I("ld1rw {z0.d}, p0/z, [sp]", 0x8540e3e0) \
    I("ld1sb {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x840003e0) \
    I("ld1sb {z0.d}, p7/z, [z0.d]", 0xc4209c00) \
    I("ld1sh {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x848003e0) \
    I("ld1sh {z0.d}, p7/z, [z0.d]", 0xc4a09c00) \
    I("ld1sw {z0.d}, p0/z, [sp, x0, lsl #2]", 0xa48043e0) \
    I("ld1sw {z0.d}, p7/z, [z0.d]", 0xc5209c00) \
    I("ld1w {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x850043e0) \
    I("ld1w {z0.d}, p7/z, [z0.d]", 0xc520dc00) \
    I("ld2b {z0.b-z1.b}, p0/z, [sp, x0]", 0xa420c3e0) \
    I("ld2b {z0.b-z1.b}, p0/z, [x0, #14, mul vl]", 0xa427e000) \
    I("ld2d {z0.d-z1.d}, p0/z, [sp, x0, lsl #3]", 0xa5a0c3e0) \
    I("ld2d {z0.d-z1.d}, p0/z, [x0, #14, mul vl]", 0xa5a7e000) \
    I("ld2h {z0.h-z1.h}, p0/z, [sp, x0, lsl #1]", 0xa4a0c3e0) \
    I("ld2h {z0.h-z1.h}, p0/z, [x0, #14, mul vl]", 0xa4a7e000) \
    I("ld2w {z0.s-z1.s}, p0/z, [sp, x0, lsl #2]", 0xa520c3e0) \
    I("ld2w {z0.s-z1.s}, p0/z, [x0, #14, mul vl]", 0xa527e000) \
    I("ld3b {z0.b-z2.b}, p0/z, [sp, x0]", 0xa440c3e0) \
    I("ld3b {z0.b-z2.b}, p0/z, [x0, #21, mul vl]", 0xa447e000) \
    I("ld3d {z0.d-z2.d}, p0/z, [sp, x0, lsl #3]", 0xa5c0c3e0) \
    I("ld3d {z0.d-z2.d}, p0/z, [x0, #21, mul vl]", 0xa5c7e000) \
    I("ld3h {z0.h-z2.h}, p0/z, [sp, x0, lsl #1]", 0xa4c0c3e0) \
    I("ld3h {z0.h-z2.h}, p0/z, [x0, #21, mul vl]", 0xa4c7e000) \
    I("ld3w {z0.s-z2.s}, p0/z, [sp, x0, lsl #2]", 0xa540c3e0) \
    I("ld3w {z0.s-z2.s}, p0/z, [x0, #21, mul vl]", 0xa547e000) \
    I("ld4b {z0.b-z3.b}, p0/z, [sp, x0]", 0xa460c3e0) \
    I("ld4b {z0.b-z3.b}, p0/z, [x0, #28, mul vl]", 0xa467e000) \
    I("ld4d {z0.d-z3.d}, p0/z, [sp, x0, lsl #3]", 0xa5e0c3e0) \
    I("ld4d {z0.d-z3.d}, p0/z, [x0, #28, mul vl]", 0xa5e7e000) \
    I("ld4h {z0.h-z3.h}, p0/z, [sp, x0, lsl #1]", 0xa4e0c3e0) \
    I("ld4h {z0.h-z3.h}, p0/z, [x0, #28, mul vl]", 0xa4e7e000) \
    I("ld4w {z0.s-z3.s}, p0/z, [sp, x0, lsl #2]", 0xa560c3e0) \
    I("ld4w {z0.s-z3.s}, p0/z, [x0, #28, mul vl]", 0xa567e000) \
    I("ldff1b {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x840063e0) \
    I("ldff1b {z0.d}, p7/z, [z0.d]", 0xc420fc00) \
    I("ldff1d {z0.d}, p0/z, [sp, x0, lsl #3]", 0xa5e063e0) \
    I("ldff1d {z0.d}, p7/z, [z0.d]", 0xc5a0fc00) \
    I("ldff1h {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x848063e0) \
    I("ldff1h {z0.d}, p7/z, [z0.d]", 0xc4a0fc00) \
    I("ldff1sb {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x840023e0) \
    I("ldff1sb {z0.d}, p7/z, [z0.d]", 0xc420bc00) \
    I("ldff1sh {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x848023e0) \
    I("ldff1sh {z0.d}, p7/z, [z0.d]", 0xc4a0bc00) \
    I("ldff1sw {z0.d}, p0/z, [sp, x0, lsl #2]", 0xa48063e0) \
    I("ldff1sw {z0.d}, p7/z, [z0.d]", 0xc520bc00) \
    I("ldff1w {z0.s}, p0/z, [sp, z0.s, uxtw]", 0x850063e0) \
    I("ldff1w {z0.d}, p7/z, [z0.d]", 0xc520fc00) \
    I("ldnf1b {z0.b}, p0/z, [sp]", 0xa410a3e0) \
    I("ldnf1b {z0.d}, p0/z, [x0, #7, mul vl]", 0xa477a000) \
    I("ldnf1d {z0.d}, p2/z, [x0]", 0xa5f0a800) \
    I("ldnf1h {z0.h}, p0/z, [sp]", 0xa4b0a3e0) \
    I("ldnf1h {z0.d}, p0/z, [x0, #7, mul vl]", 0xa4f7a000) \
    I("ldnf1sb {z0.d}, p0/z, [sp]", 0xa590a3e0) \
    I("ldnf1sb {z0.h}, p0/z, [x0, #7, mul vl]", 0xa5d7a000) \
    I("ldnf1sh {z0.d}, p0/z, [sp]", 0xa510a3e0) \
    I("ldnf1sh {z0.s}, p0/z, [x0, #7, mul vl]", 0xa537a000) \
    I("ldnf1sw {z0.d}, p2/z, [x0]", 0xa490a800) \
    I("ldnf1w {z0.s}, p0/z, [sp]", 0xa550a3e0) \
    I("ldnf1w {z0.d}, p0/z, [x0, #7, mul vl]", 0xa577a000) \
    I("ldnt1b {z0.b}, p0/z, [x3, x0]", 0xa400c060) \
    I("ldnt1d {z0.d}, p0/z, [sp, x0, lsl #3]", 0xa580c3e0) \
    I("ldnt1d {z0.d}, p0/z, [x0, #7, mul vl]", 0xa587e000) \
    I("ldnt1h {z0.h}, p0/z, [sp, x0, lsl #1]", 0xa480c3e0) \
    I("ldnt1h {z0.h}, p0/z, [x0, #7, mul vl]", 0xa487e000) \
    I("ldnt1w {z0.s}, p7/z, [x0, x0, lsl #2]", 0xa500dc00) \
    I("ldr p0, [sp]", 0x858003e0) \
    I("ldr pn11, [x14, #211, mul vl]", 0x859a0dcb) \
    I("lsl z0.h, z31.h, z0.d", 0x04608fe0) \
    I("lsl z0.s, p2/m, z0.s, #16", 0x04438a00) \
    I("lslr z3.b, p0/m, z3.b, z0.b", 0x04178003) \
    I("lsr z0.h, z31.h, z0.d", 0x046087e0) \
    I("lsr z0.s, p2/m, z0.s, #16", 0x04418a00) \
    I("lsrr z3.b, p0/m, z3.b, z0.b", 0x04158003) \
    I("mad z0.b, p0/m, z31.b, z0.b", 0x041fc000) \
    I("mla z0.b, p0/m, z31.b, z0.b", 0x040043e0) \
    I("mls z0.b, p0/m, z31.b, z0.b", 0x040063e0) \
    I("msb z0.b, p0/m, z31.b, z0.b", 0x041fe000) \
    I("mul z0.b, z0.b, #-1", 0x2530dfe0) \
    I("mul z3.s, p0/m, z3.s, z0.s", 0x04900003) \
    I("nand p0.b, p0/z, p15.b, p0.b", 0x258043f0) \
    I("nands p0.b, p0/z, p15.b, p0.b", 0x25c043f0) \
    I("neg z0.b, p7/m, z0.b", 0x0417bc00) \
    I("nor p0.b, p0/z, p15.b, p0.b", 0x258043e0) \
    I("nors p0.b, p0/z, p15.b, p0.b", 0x25c043e0) \
    I("orn p0.b, p0/z, p15.b, p0.b", 0x258041f0) \
    I("orns p0.b, p0/z, p15.b, p0.b", 0x25c041f0) \
    I("orr z1.s, z1.s, #0x1", 0x05000001) \
    I("orr z3.d, p0/m, z3.d, z0.d", 0x04d80003) \
    I("orrs p0.b, p0/z, p0.b, p4.b", 0x25c44000) \
    I("orv b0, p7, z0.b", 0x04183c00) \
    I("pfalse p15.b", 0x2518e40f) \
    I("pfirst p0.b, p15, p0.b", 0x2558c1e0) \
    I("pnext p0.b, p15, p0.b", 0x2519c5e0) \
    I("prfb pldl3strm, p0, [x0, x0]", 0x8400c005) \
    I("prfb pldl1keep, p7, [z0.d]", 0xc400fc00) \
    I("prfd pldl3strm, p0, [x0, z0.s, uxtw #3]", 0x84206005) \
    I("prfd pstl3strm, p0, [z0.d]", 0xc580e00d) \
    I("prfh pldl3strm, p0, [x0, z0.s, uxtw #1]", 0x84202005) \
    I("prfh pstl3strm, p0, [z0.d]", 0xc480e00d) \
    I("prfw pldl3strm, p0, [x0, z0.s, uxtw #2]", 0x84204005) \
    I("prfw pldl1keep, p7, [z0.d]", 0xc500fc00) \
    I("ptest p0, p2.b", 0x2550c040) \
    I("ptrue p0.b, vl16", 0x2518e120) \
    I("ptrue p0.d, mul3", 0x25d8e3c0) \
    I("ptrues p0.b, vl16", 0x2519e120) \
    I("ptrues p0.d, mul3", 0x25d9e3c0) \
    I("punpkhi p0.h, p2.b", 0x05314040) \
    I("punpklo p0.h, p2.b", 0x05304040) \
    I("rbit z0.b, p7/m, z0.b", 0x05279c00) \
    I("rdffr p15.b", 0x2519f00f) \
    I("rdffrs p0.b, p2/z", 0x2558f040) \
    I("rdvl x0, #31", 0x04bf53e0) \
    I("rev p0.h, p2.h", 0x05744040) \
    I("rev z0.s, z2.s", 0x05b83840) \
    I("revb z0.h, p7/m, z0.h", 0x05649c00) \
    I("revh z0.s, p7/m, z0.s", 0x05a59c00) \
    I("revw z0.d, p7/m, z0.d", 0x05e69c00) \
    I("sabd z3.b, p0/m, z3.b, z0.b", 0x040c0003) \
    I("saddv d0, p7, z0.b", 0x04003c00) \
    I("scvtf z0.h, p7/m, z0.s", 0x6554bc00) \
    I("scvtf z0.s, p7/m, z0.d", 0x65d4bc00) \
    I("sdiv z3.s, p0/m, z3.s, z0.s", 0x04940003) \
    I("sdivr z3.s, p0/m, z3.s, z0.s", 0x04960003) \
    I("sdot z0.s, z31.b, z0.b", 0x448003e0) \
    I("sel z0.b, p0, z0.b, z4.b", 0x0524c000) \
    I("setffr", 0x252c9000) \
    I("smax z0.b, z0.b, #-1", 0x2528dfe0) \
    I("smax z3.s, p0/m, z3.s, z0.s", 0x04880003) \
    I("smaxv b0, p7, z0.b", 0x04083c00) \
    I("smin z0.b, z0.b, #-1", 0x252adfe0) \
    I("smin z3.s, p0/m, z3.s, z0.s", 0x048a0003) \
    I("sminv b0, p7, z0.b", 0x040a3c00) \
    I("smulh z3.b, p0/m, z3.b, z0.b", 0x04120003) \
    I("splice z3.b, p0, z3.b, z0.b", 0x052c8003) \
    I("sqadd z0.h, z31.h, z0.h", 0x046013e0) \
    I("sqadd z0.d, z0.d, #32512", 0x25e4efe0) \
    I("sqdecb xzr, pow2", 0x0430f81f) \
    I("sqdecb x0, w0", 0x0420fbe0) \
    I("sqdecd z0.d, vl16", 0x04e0c920) \
    I("sqdecd x0, w0", 0x04e0fbe0) \
    I("sqdech z0.h, vl16", 0x0460c920) \
    I("sqdech x0, w0", 0x0460fbe0) \
    I("sqdecp z1.s, p0.s", 0x25aa8001) \
    I("sqdecp x0, p15.d, w0", 0x25ea89e0) \
    I("sqdecw z0.s, vl16", 0x04a0c920) \
    I("sqdecw x0, w0", 0x04a0fbe0) \
    I("sqincb xzr, pow2", 0x0430f01f) \
    I("sqincb x0, w0", 0x0420f3e0) \
    I("sqincd z0.d, vl16", 0x04e0c120) \
    I("sqincd x0, w0", 0x04e0f3e0) \
    I("sqinch z0.h, vl16", 0x0460c120) \
    I("sqinch x0, w0", 0x0460f3e0) \
    I("sqincp z1.s, p0.s", 0x25a88001) \
    I("sqincp x0, p15.d, w0", 0x25e889e0) \
    I("sqincw z0.s, vl16", 0x04a0c120) \
    I("sqincw x0, w0", 0x04a0f3e0) \
    I("sqsub z0.h, z31.h, z0.h", 0x04601be0) \
    I("sqsub z0.d, z0.d, #32512", 0x25e6efe0) \
    I("st1b {z0.b}, p0, [sp, x0]", 0xe40043e0) \
    I("st1b {z0.d}, p0, [x0, #7, mul vl]", 0xe467e000) \
    I("st1d {z0.d}, p0, [sp, z0.d, uxtw]", 0xe58083e0) \
    I("st1d {z0.d}, p0, [x0, #7, mul vl]", 0xe5e7e000) \
    I("st1h {z0.d}, p0, [sp, z0.d, uxtw]", 0xe48083e0) \
    I("st1h {z0.d}, p0, [x0, #7, mul vl]", 0xe4e7e000) \
    I("st1w {z0.d}, p0, [sp, z0.d, uxtw]", 0xe50083e0) \
    I("st1w {z0.d}, p0, [x0, #7, mul vl]", 0xe567e000) \
    I("st2b {z0.b-z1.b}, p0, [sp, x0]", 0xe42063e0) \
    I("st2b {z0.b-z1.b}, p0, [x0, #14, mul vl]", 0xe437e000) \
    I("st2d {z0.d-z1.d}, p0, [sp, x0, lsl #3]", 0xe5a063e0) \
    I("st2d {z0.d-z1.d}, p0, [x0, #14, mul vl]", 0xe5b7e000) \
    I("st2h {z0.h-z1.h}, p0, [sp, x0, lsl #1]", 0xe4a063e0) \
    I("st2h {z0.h-z1.h}, p0, [x0, #14, mul vl]", 0xe4b7e000) \
    I("st2w {z0.s-z1.s}, p0, [sp, x0, lsl #2]", 0xe52063e0) \
    I("st2w {z0.s-z1.s}, p0, [x0, #14, mul vl]", 0xe537e000) \
    I("st3b {z0.b-z2.b}, p0, [sp, x0]", 0xe44063e0) \
    I("st3b {z0.b-z2.b}, p0, [x0, #21, mul vl]", 0xe457e000) \
    I("st3d {z0.d-z2.d}, p0, [sp, x0, lsl #3]", 0xe5c063e0) \
    I("st3d {z0.d-z2.d}, p0, [x0, #21, mul vl]", 0xe5d7e000) \
    I("st3h {z0.h-z2.h}, p0, [sp, x0, lsl #1]", 0xe4c063e0) \
    I("st3h {z0.h-z2.h}, p0, [x0, #21, mul vl]", 0xe4d7e000) \
    I("st3w {z0.s-z2.s}, p0, [sp, x0, lsl #2]", 0xe54063e0) \
    I("st3w {z0.s-z2.s}, p0, [x0, #21, mul vl]", 0xe557e000) \
    I("st4b {z0.b-z3.b}, p0, [sp, x0]", 0xe46063e0) \
    I("st4b {z0.b-z3.b}, p0, [x0, #28, mul vl]", 0xe477e000) \
    I("st4d {z0.d-z3.d}, p0, [sp, x0, lsl #3]", 0xe5e063e0) \
    I("st4d {z0.d-z3.d}, p0, [x0, #28, mul vl]", 0xe5f7e000) \
    I("st4h {z0.h-z3.h}, p0, [sp, x0, lsl #1]", 0xe4e063e0) \
    I("st4h {z0.h-z3.h}, p0, [x0, #28, mul vl]", 0xe4f7e000) \
    I("st4w {z0.s-z3.s}, p0, [sp, x0, lsl #2]", 0xe56063e0) \
    I("st4w {z0.s-z3.s}, p0, [x0, #28, mul vl]", 0xe577e000) \
    I("stnt1b {z0.b}, p0, [sp, x0]", 0xe40063e0) \
    I("stnt1b {z0.b}, p0, [x0, #7, mul vl]", 0xe417e000) \
    I("stnt1d {z0.d}, p0, [sp, x0, lsl #3]", 0xe58063e0) \
    I("stnt1d {z0.d}, p0, [x0, #7, mul vl]", 0xe597e000) \
    I("stnt1h {z0.h}, p0, [sp, x0, lsl #1]", 0xe48063e0) \
    I("stnt1h {z0.h}, p0, [x0, #7, mul vl]", 0xe497e000) \
    I("stnt1w {z0.s}, p0, [sp, x0, lsl #2]", 0xe50063e0) \
    I("stnt1w {z0.s}, p0, [x0, #7, mul vl]", 0xe517e000) \
    I("str p0, [sp]", 0xe58003e0) \
    I("str pn0, [x0, #255, mul vl]", 0xe59f1c00) \
    I("sub z0.h, z31.h, z0.h", 0x046007e0) \
    I("sub z0.d, z0.d, #0x8000", 0x25e1f000) \
    I("subr z0.h, z0.h, #32512", 0x2563efe0) \
    I("subr z3.s, p0/m, z3.s, z0.s", 0x04830003) \
    I("sunpkhi z0.h, z2.b", 0x05713840) \
    I("sunpklo z0.h, z2.b", 0x05703840) \
    I("sxtb z0.h, p7/m, z0.h", 0x0450bc00) \
    I("sxth z0.s, p7/m, z0.s", 0x0492bc00) \
    I("sxtw z0.d, p7/m, z0.d", 0x04d4bc00) \
    I("tbl z0.b, {z31.b}, z0.b", 0x052033e0) \
    I("trn1 p0.h, p15.h, p0.h", 0x056051e0) \
    I("trn1 z0.s, z31.s, z0.s", 0x05a073e0) \
    I("trn2 p0.h, p15.h, p0.h", 0x056055e0) \
    I("trn2 z0.s, z31.s, z0.s", 0x05a077e0) \
    I("uabd z3.b, p0/m, z3.b, z0.b", 0x040d0003) \
    I("uaddv d0, p7, z0.b", 0x04013c00) \
    I("ucvtf z0.h, p7/m, z0.s", 0x6555bc00) \
    I("ucvtf z0.s, p7/m, z0.d", 0x65d5bc00) \
    I("udiv z3.s, p0/m, z3.s, z0.s", 0x04950003) \
    I("udivr z3.s, p0/m, z3.s, z0.s", 0x04970003) \
    I("udot z0.s, z31.b, z0.b", 0x448007e0) \
    I("umax z0.h, z0.h, #128", 0x2569d000) \
    I("umax z3.s, p0/m, z3.s, z0.s", 0x04890003) \
    I("umaxv b0, p7, z0.b", 0x04093c00) \
    I("umin z0.h, z0.h, #128", 0x256bd000) \
    I("umin z3.s, p0/m, z3.s, z0.s", 0x048b0003) \
    I("uminv b0, p7, z0.b", 0x040b3c00) \
    I("umulh z3.b, p0/m, z3.b, z0.b", 0x04130003) \
    I("uqadd z0.h, z31.h, z0.h", 0x046017e0) \
    I("uqadd z0.d, z0.d, #32512", 0x25e5efe0) \
    I("uqdecb wzr, pow2", 0x0420fc1f) \
    I("uqdecb x0", 0x0430ffe0) \
    I("uqdecd z0.d, vl16", 0x04e0cd20) \
    I("uqdecd x0", 0x04f0ffe0) \
    I("uqdech z0.h, vl16", 0x0460cd20) \
    I("uqdech x0", 0x0470ffe0) \
    I("uqdecp z1.s, p0.s", 0x25ab8001) \
    I("uqdecp x0, p2.d", 0x25eb8c40) \
    I("uqdecw z0.s, vl16", 0x04a0cd20) \
    I("uqdecw x0", 0x04b0ffe0) \
    I("uqincb wzr, pow2", 0x0420f41f) \
    I("uqincb x0", 0x0430f7e0) \
    I("uqincd z0.d, vl16", 0x04e0c520) \
    I("uqincd x0", 0x04f0f7e0) \
    I("uqinch z0.h, vl16", 0x0460c520) \
    I("uqinch x0", 0x0470f7e0) \
    I("uqincp z1.s, p0.s", 0x25a98001) \
    I("uqincp x0, p2.d", 0x25e98c40) \
    I("uqincw z0.s, vl16", 0x04a0c520) \
    I("uqincw x0", 0x04b0f7e0) \
    I("uqsub z0.h, z31.h, z0.h", 0x04601fe0) \
    I("uqsub z0.d, z0.d, #32512", 0x25e7efe0) \
    I("uunpkhi z0.h, z2.b", 0x05733840) \
    I("uunpklo z0.h, z2.b", 0x05723840) \
    I("uxtb z0.h, p7/m, z0.h", 0x0451bc00) \
    I("uxth z0.s, p7/m, z0.s", 0x0493bc00) \
    I("uxtw z0.d, p7/m, z0.d", 0x04d5bc00) \
    I("uzp1 p0.h, p15.h, p0.h", 0x056049e0) \
    I("uzp1 z0.s, z31.s, z0.s", 0x05a06be0) \
    I("uzp2 p0.h, p15.h, p0.h", 0x05604de0) \
    I("uzp2 z0.s, z31.s, z0.s", 0x05a06fe0) \
    I("whilele p0.b, wzr, w0", 0x252007f0) \
    I("whilele p0.d, xzr, x0", 0x25e017f0) \
    I("whilelo p0.b, wzr, w0", 0x25200fe0) \
    I("whilelo p0.d, xzr, x0", 0x25e01fe0) \
    I("whilels p0.b, wzr, w0", 0x25200ff0) \
    I("whilels p0.d, xzr, x0", 0x25e01ff0) \
    I("whilelt p0.b, wzr, w0", 0x252007e0) \
    I("whilelt p0.d, xzr, x0", 0x25e017e0) \
    I("wrffr p15.b", 0x252891e0) \
    I("zip1 p0.h, p15.h, p0.h", 0x056041e0) \
    I("zip1 z0.s, z31.s, z0.s", 0x05a063e0) \
    I("zip2 p0.h, p15.h, p0.h", 0x056045e0) \
    I("zip2 z0.s, z31.s, z0.s", 0x05a067e0) \
    I("dup z0.b, #128", 0x2538d000) \
    I("dup z0.d, #-1, lsl #8", 0x25f8ffe0) \
    I("PFALSE PN0.B", 0x2518e400)
CHECKED(sve, "armv8-a+sve", SVE)

#define SVE2(I) \
    I("movprfx z0, z1", 0x0420bc20) \
    I("adclb z0.d, z0.d, z0.d", 0x4540d000) \
    I("adclt z0.s, z0.s, z0.s", 0x4500d400) \
    I("addhnb z0.b, z0.h, z0.h", 0x45606000) \
    I("addhnt z0.b, z0.h, z0.h", 0x45606400) \
    I("addp z0.d, p0/m, z0.d, z0.d", 0x44d1a000) \
    I("aesd z0.b, z0.b, z0.b", 0x4522e400) \
    I("aese z0.b, z0.b, z0.b", 0x4522e000) \
    I("aesimc z0.b, z0.b", 0x4520e400) \
    I("aesmc z0.b, z0.b", 0x4520e000) \
    I("bcax z0.d, z0.d, z0.d, z0.d", 0x04603800) \
    I("bsl z0.d, z0.d, z0.d, z0.d", 0x04203c00) \
    I("bsl1n z0.d, z0.d, z0.d, z0.d", 0x04603c00) \
    I("bsl2n z0.d, z0.d, z0.d, z0.d", 0x04a03c00) \
    I("bdep z0.b, z0.b, z0.b", 0x4500b400) \
    I("bext z0.b, z0.b, z0.b", 0x4500b000) \
    I("bgrp z0.b, z0.b, z0.b", 0x4500b800) \
    I("cadd z0.b, z0.b, z0.b, #270", 0x4500dc00) \
    I("cdot z0.s, z0.b, z0.b[0], #180", 0x44a04800) \
    I("cmla z0.s, z0.s, z0.s[0], #180", 0x44e06800) \
    I("cmla z0.s, z0.s, z0.s, #0", 0x44802000) \
    I("eor3 z0.d, z0.d, z0.d, z0.d", 0x04203800) \
    I("eorbt z0.b, z0.b, z0.b", 0x45009000) \
    I("eortb z0.b, z0.b, z0.b", 0x45009400) \
    I("ext z0.b, {z31.b-z0.b}, #0", 0x056003e0) \
    I("faddp z0.h, p0/m, z0.h, z0.h", 0x64508000) \
    I("fcvtlt z0.s, p0/m, z0.h", 0x6489a000) \
    I("fcvtnt z0.h, p0/m, z0.s", 0x6488a000) \
    I("fcvtx z0.s, p0/m, z2.d", 0x650aa040) \
    I("fcvtxnt z0.s, p0/m, z0.d", 0x640aa000) \
    I("flogb z0.h, p0/m, z0.h", 0x651aa000) \
    I("fmaxnmp z0.h, p0/m, z0.h, z0.h", 0x64548000) \
    I("fmaxp z0.h, p0/m, z0.h, z0.h", 0x64568000) \
    I("fminnmp z0.h, p0/m, z0.h, z0.h", 0x64558000) \
    I("fminp z0.h, p0/m, z0.h, z0.h", 0x64578000) \
    I("fmlalb z0.s, z0.h, z0.h[0]", 0x64a04000) \
    I("fmlalt z0.s, z0.h, z0.h[0]", 0x64a04400) \
    I("fmlslb z0.s, z0.h, z0.h[0]", 0x64a06000) \
    I("fmlslt z0.s, z0.h, z0.h[0]", 0x64a06400) \
    I("histcnt z0.s, p0/z, z0.s, z0.s", 0x45a0c000) \
    I("histseg z0.b, z0.b, z0.b", 0x4520a000) \
    I("ldnt1b {z0.d}, p0/z, [z0.d, x0]", 0xc400c000) \
    I("ldnt1d {z0.d}, p0/z, [z0.d, x0]", 0xc580c000) \
    I("ldnt1h {z0.d}, p0/z, [z0.d, x0]", 0xc480c000) \
    I("ldnt1sb {z0.s}, p0/z, [z0.s, x0]", 0x84008000) \
    I("ldnt1sh {z0.s}, p0/z, [z0.s, x0]", 0x84808000) \
    I("ldnt1sw {z0.d}, p0/z, [z0.d, x0]", 0xc5008000) \
    I("ldnt1w {z0.s}, p0/z, [z0.s, x0]", 0x8500a000) \
    I("match p0.b, p0/z, z0.b, z0.b", 0x45208000) \
    I("mla z0.h, z0.h, z0.h[0]", 0x44200800) \
    I("mls z0.h, z0.h, z0.h[0]", 0x44200c00) \
    I("mul z0.s, z0.s, z0.s[0]", 0x44a0f800) \
    I("mul z0.s, z0.s, z0.s", 0x04a06000) \
    I("nmatch p0.b, p0/z, z0.b, z0.b", 0x45208010) \
    I("nbsl z0.d, z0.d, z0.d, z0.d", 0x04e03c00) \
    I("pmul z0.b, z0.b, z0.b", 0x04206400) \
    I("pmullb z0.q, z0.d, z0.d", 0x45006800) \
    I("pmullt z0.q, z0.d, z0.d", 0x45006c00) \
    I("raddhnb z0.b, z0.h, z0.h", 0x45606800) \
    I("raddhnt z0.b, z0.h, z0.h", 0x45606c00) \
    I("rax1 z0.d, z0.d, z0.d", 0x4520f400) \
    I("rshrnb z0.b, z0.h, #8", 0x45281800) \
    I("rshrnt z0.b, z0.h, #8", 0x45281c00) \
    I("rsubhnb z0.b, z0.h, z0.h", 0x45607800) \
    I("rsubhnt z0.b, z0.h, z0.h", 0x45607c00) \
    I("saba z0.b, z0.b, z0.b", 0x4500f800) \
    I("sabalb z0.h, z0.b, z0.b", 0x4540c000) \
    I("sabalt z0.h, z0.b, z0.b", 0x4540c400) \
    I("sabdlb z0.h, z0.b, z0.b", 0x45403000) \
    I("sabdlt z0.h, z0.b, z0.b", 0x45403400) \
    I("sadalp z0.h, p0/m, z0.b", 0x4444a000) \
    I("saddlb z0.h, z0.b, z0.b", 0x45400000) \
    I("saddlbt z0.h, z0.b, z0.b", 0x45408000) \
    I("saddlt z0.h, z0.b, z0.b", 0x45400400) \
    I("saddwb z0.h, z0.h, z0.b", 0x45404000) \
    I("saddwt z0.h, z0.h, z0.b", 0x45404400) \
    I("sbclb z0.s, z0.s, z0.s", 0x4580d000) \
    I("sbclt z0.s, z0.s, z0.s", 0x4580d400) \
    I("shadd z0.b, p0/m, z0.b, z0.b", 0x44108000) \
    I("shrnb z0.b, z0.h, #8", 0x45281000) \
    I("shrnt z0.b, z0.h, #8", 0x45281400) \
    I("shsub z0.b, p0/m, z0.b, z0.b", 0x44128000) \
    I("shsubr z0.b, p0/m, z0.b, z0.b", 0x44168000) \
    I("sli z0.b, z0.b, #7", 0x450ff400) \
    I("sm4e z0.s, z0.s, z0.s", 0x4523e000) \
    I("sm4ekey z0.s, z0.s, z0.s", 0x4520f000) \
    I("smaxp z0.b, p0/m, z0.b, z0.b", 0x4414a000) \
    I("sminp z0.b, p0/m, z0.b, z0.b", 0x4416a000) \
    I("smlalb z0.s, z0.h, z0.h[0]", 0x44a08000) \
    I("smlalt z0.s, z0.h, z0.h[0]", 0x44a08400) \
    I("smlslb z0.s, z0.h, z0.h[0]", 0x44a0a000) \
    I("smlslt z0.s, z0.h, z0.h[0]", 0x44a0a400) \
    I("smulh z0.b, z0.b, z0.b", 0x04206800) \
    I("smullb z0.s, z0.h, z0.h[0]", 0x44a0c000) \
    I("smullt z0.s, z0.h, z0.h[0]", 0x44a0c400) \
    I("splice z0.b, p0, {z31.b-z0.b}", 0x052d83e0) \
    I("sqabs z0.b, p0/m, z0.b", 0x4408a000) \
    I("sqadd z0.b, p0/m, z0.b, z0.b", 0x44188000) \
    I("sqcadd z0.b, z0.b, z0.b, #90", 0x4501d800) \
    I("sqdmlalb z0.s, z0.h, z0.h[0]", 0x44a02000) \
    I("sqdmlalbt z0.h, z0.b, z0.b", 0x44400800) \
    I("sqdmlalt z0.s, z0.h, z0.h[0]", 0x44a02400) \
    I("sqdmlslb z0.s, z0.h, z0.h[0]", 0x44a03000) \
    I("sqdmlslbt z0.h, z0.b, z0.b", 0x44400c00) \
    I("sqdmlslt z0.s, z0.h, z0.h[0]", 0x44a03400) \
    I("sqdmulh z0.s, z0.s, z0.s[0]", 0x44a0f000) \
    I("sqdmulh z0.s, z0.s, z0.s", 0x04a07000) \
    I("sqdmullb z0.s, z0.h, z0.h[0]", 0x44a0e000) \
    I("sqdmullt z0.s, z0.h, z0.h[0]", 0x44a0e400) \
    I("sqneg z0.b, p0/m, z0.b", 0x4409a000) \
    I("sqrdcmlah z0.s, z0.s, z0.s[0], #180", 0x44e07800) \
    I("sqrdcmlah z0.s, z0.s, z0.s, #0", 0x44803000) \
    I("sqrdmlah z0.s, z0.s, z0.s[0]", 0x44a01000) \
    I("sqrdmlah z0.s, z0.s, z0.s", 0x44807000) \
    I("sqrdmlsh z0.s, z0.s, z0.s[0]", 0x44a01400) \
    I("sqrdmlsh z0.s, z0.s, z0.s", 0x44807400) \
    I("sqrdmulh z0.s, z0.s, z0.s[0]", 0x44a0f400) \
    I("sqrdmulh z0.s, z0.s, z0.s", 0x04a07400) \
    I("sqrshl z0.b, p0/m, z0.b, z0.b", 0x440a8000) \
    I("sqrshlr z0.b, p0/m, z0.b, z0.b", 0x440e8000) \
    I("sqrshrnb z0.b, z0.h, #8", 0x45282800) \
    I("sqrshrnt z0.b, z0.h, #8", 0x45282c00) \
    I("sqrshrunb z0.b, z0.h, #8", 0x45280800) \
    I("sqrshrunt z0.b, z0.h, #8", 0x45280c00) \
    I("sqshl z0.h, p0/m, z0.h, #15", 0x040683e0) \
    I("sqshl z0.s, p0/m, z0.s, z0.s", 0x44888000) \
    I("sqshlr z0.b, p0/m, z0.b, z0.b", 0x440c8000) \
    I("sqshlu z0.b, p0/m, z0.b, #7", 0x040f81e0) \
    I("sqshrnb z0.b, z0.h, #8", 0x45282000) \
    I("sqshrnt z0.b, z0.h, #8", 0x45282400) \
    I("sqshrunb z0.b, z0.h, #8", 0x45280000) \
    I("sqshrunt z0.b, z0.h, #8", 0x45280400) \
    I("sqsub z0.b, p0/m, z0.b, z0.b", 0x441a8000) \
    I("sqsubr z0.b, p0/m, z0.b, z0.b", 0x441e8000) \
    I("sqxtnb z0.b, z0.h", 0x45284000) \
    I("sqxtnt z0.b, z0.h", 0x45284400) \
    I("sqxtunb z0.b, z0.h", 0x45285000) \
    I("sqxtunt z0.b, z0.h", 0x45285400) \
    I("srhadd z0.b, p0/m, z0.b, z0.b", 0x44148000) \
    I("sri z0.b, z0.b, #1", 0x450ff000) \
    I("srshl z0.b, p0/m, z0.b, z0.b", 0x44028000) \
    I("srshlr z0.b, p0/m, z0.b, z0.b", 0x44068000) \
    I("srshr z0.b, p0/m, z0.b, #1", 0x040c81e0) \
    I("srsra z0.b, z0.b, #1", 0x450fe800) \
    I("sshllb z0.h, z0.b, #7", 0x450fa000) \
    I("sshllt z0.h, z0.b, #7", 0x450fa400) \
    I("ssra z0.b, z0.b, #1", 0x450fe000) \
    I("ssublb z0.h, z0.b, z0.b", 0x45401000) \
    I("ssublbt z0.h, z0.b, z0.b", 0x45408800) \
    I("ssublt z0.h, z0.b, z0.b", 0x45401400) \
    I("ssubltb z0.h, z0.b, z0.b", 0x45408c00) \
    I("ssubwb z0.h, z0.h, z0.b", 0x45405000) \
    I("ssubwt z0.h, z0.h, z0.b", 0x45405400) \
    I("stnt1b {z0.s}, p0, [z0.s, x0]", 0xe4402000) \
    I("stnt1d {z0.d}, p0, [z0.d, x0]", 0xe5802000) \
    I("stnt1h {z0.s}, p0, [z0.s, x0]", 0xe4c02000) \
    I("stnt1w {z0.s}, p0, [z0.s, x0]", 0xe5402000) \
    I("subhnb z0.b, z0.h, z0.h", 0x45607000) \
    I("subhnt z0.b, z0.h, z0.h", 0x45607400) \
    I("suqadd z0.b, p0/m, z0.b, z0.b", 0x441c8000) \
    I("tbl z0.b, {z31.b-z0.b}, z0.b", 0x05202be0) \
    I("tbx z0.b, z0.b, z0.b", 0x05202c00) \
    I("uaba z0.b, z0.b, z0.b", 0x4500fc00) \
    I("uabalb z0.h, z0.b, z0.b", 0x4540c800) \
    I("uabalt z0.h, z0.b, z0.b", 0x4540cc00) \
    I("uabdlb z0.h, z0.b, z0.b", 0x45403800) \
    I("uabdlt z0.h, z0.b, z0.b", 0x45403c00) \
    I("uadalp z0.h, p0/m, z0.b", 0x4445a000) \
    I("uaddlb z0.h, z0.b, z0.b", 0x45400800) \
    I("uaddlt z0.h, z0.b, z0.b", 0x45400c00) \
    I("uaddwb z0.h, z0.h, z0.b", 0x45404800) \
    I("uaddwt z0.h, z0.h, z0.b", 0x45404c00) \
    I("uhadd z0.b, p0/m, z0.b, z0.b", 0x44118000) \
    I("uhsub z0.b, p0/m, z0.b, z0.b", 0x44138000) \
    I("uhsubr z0.b, p0/m, z0.b, z0.b", 0x44178000) \
    I("umaxp z0.b, p0/m, z0.b, z0.b", 0x4415a000) \
    I("uminp z0.b, p0/m, z0.b, z0.b", 0x4417a000) \
    I("umlalb z0.s, z0.h, z0.h[0]", 0x44a09000) \
    I("umlalt z0.s, z0.h, z0.h[0]", 0x44a09400) \
    I("umlslb z0.s, z0.h, z0.h[0]", 0x44a0b000) \
    I("umlslt z0.s, z0.h, z0.h[0]", 0x44a0b400) \
    I("umulh z0.b, z0.b, z0.b", 0x04206c00) \
    I("umullb z0.s, z0.h, z0.h[0]", 0x44a0d000) \
    I("umullt z0.s, z0.h, z0.h[0]", 0x44a0d400) \
    I("uqadd z0.b, p0/m, z0.b, z0.b", 0x44198000) \
    I("uqrshl z0.b, p0/m, z0.b, z0.b", 0x440b8000) \
    I("uqrshlr z0.b, p0/m, z0.b, z0.b", 0x440f8000) \
    I("uqrshrnb z0.b, z0.h, #8", 0x45283800) \
    I("uqrshrnt z0.b, z0.h, #8", 0x45283c00) \
    I("uqshl z0.h, p0/m, z0.h, #15", 0x040783e0) \
    I("uqshl z0.s, p0/m, z0.s, z0.s", 0x44898000) \
    I("uqshlr z0.b, p0/m, z0.b, z0.b", 0x440d8000) \
    I("uqshrnb z0.b, z0.h, #8", 0x45283000) \
    I("uqshrnt z0.b, z0.h, #8", 0x45283400) \
    I("uqsub z0.b, p0/m, z0.b, z0.b", 0x441b8000) \
    I("uqsubr z0.b, p0/m, z0.b, z0.b", 0x441f8000) \
    I("uqxtnb z0.b, z0.h", 0x45284800) \
    I("uqxtnt z0.b, z0.h", 0x45284c00) \
    I("urecpe z0.s, p0/m, z0.s", 0x4480a000) \
    I("urhadd z0.b, p0/m, z0.b, z0.b", 0x44158000) \
    I("urshl z0.b, p0/m, z0.b, z0.b", 0x44038000) \
    I("urshlr z0.b, p0/m, z0.b, z0.b", 0x44078000) \
    I("urshr z0.b, p0/m, z0.b, #1", 0x040d81e0) \
    I("ursqrte z0.s, p0/m, z0.s", 0x4481a000) \
    I("ursra z0.b, z0.b, #1", 0x450fec00) \
    I("ushllb z0.h, z0.b, #7", 0x450fa800) \
    I("ushllt z0.h, z0.b, #7", 0x450fac00) \
    I("usqadd z0.b, p0/m, z0.b, z0.b", 0x441d8000) \
    I("usra z0.b, z0.b, #1", 0x450fe400) \
    I("usublb z0.h, z0.b, z0.b", 0x45401800) \
    I("usublt z0.h, z0.b, z0.b", 0x45401c00) \
    I("usubwb z0.h, z0.h, z0.b", 0x45405800) \
    I("usubwt z0.h, z0.h, z0.b", 0x45405c00) \
    I("whilege p0.b, xzr, x0", 0x252013e0) \
    I("whilege p0.s, w0, w0", 0x25a00000) \
    I("whilegt p0.b, xzr, x0", 0x252013f0) \
    I("whilegt p0.s, w0, w0", 0x25a00010) \
    I("whilehi p0.b, xzr, x0", 0x25201bf0) \
    I("whilehi p0.s, w0, w0", 0x25a00810) \
    I("whilehs p0.b, xzr, x0", 0x25201be0) \
    I("whilehs p0.s, w0, w0", 0x25a00800) \
    I("whilerw p0.b, x0, x0", 0x25203010) \
    I("whilewr p0.b, x0, x0", 0x25203000) \
    I("xar z0.b, z0.b, z0.b, #1", 0x042f3400)
CHECKED(sve2, "armv8-a+sve2+sve2-aes+sve2-sm4+sve2-sha3+sve2-bitperm", SVE2)

#define SVE2P1(I) \
    I("addqv v0.16b, p0, z16.b", 0x04052200) \
    I("andqv v0.16b, p0, z16.b", 0x041e2200) \
    I("smaxqv v0.16b, p0, z16.b", 0x040c2200) \
    I("umaxqv v0.16b, p0, z16.b", 0x040d2200) \
    I("sminqv v0.16b, p0, z16.b", 0x040e2200) \
    I("uminqv v0.16b, p0, z16.b", 0x040f2200) \
    I("dupq z10.b, z20.b[15]", 0x053f268a) \
    I("eorqv v0.16b, p0, z16.b", 0x041d2200) \
    I("extq z8.b, z8.b, z7.b[4]", 0x05672508) \
    I("faddqv v1.8h, p1, z8.h", 0x6450a501) \
    I("fmaxnmqv v1.8h, p1, z8.h", 0x6454a501) \
    I("fmaxqv v1.8h, p1, z8.h", 0x6456a501) \
    I("fminnmqv v1.8h, p1, z8.h", 0x6455a501) \
    I("fminqv v1.8h, p1, z8.h", 0x6457a501) \
    I("ld1q Z0.Q, p4/Z, [Z16.D, x0]", 0xc400b200) \
    I("ld2q {Z0.Q, Z1.Q}, p4/Z, [x0, #-4, MUL VL]", 0xa49ef000) \
    I("ld3q {Z0.Q, Z1.Q, Z2.Q}, p4/Z, [x0, #-4, MUL VL]", 0xa51ef000) \
    I("ld4q {Z0.Q, Z1.Q, Z2.Q, Z3.Q}, p4/Z, [x0, #-4, MUL VL]", 0xa59ef000) \
    I("st1q Z0.Q, p4, [Z16.D, x0]", 0xe4203200) \
    I("st2q {Z0.Q, Z1.Q}, p4, [x0, #-4, MUL VL]", 0xe44e1000) \
    I("st3q {Z0.Q, Z1.Q, Z2.Q}, p4, [x0, #-4, MUL VL]", 0xe48e1000) \
    I("st4q {Z0.Q, Z1.Q, Z2.Q, Z3.Q}, p4, [x0, #-4, MUL VL]", 0xe4ce1000)
CHECKED(sve2p1, "armv9.4-a+sve2p1", SVE2P1)

#define SME2P1(I) \
    I("movaz {z0.h - z1.h}, ZA1V.H [w14, 6:7]", 0xc046c2e0) \
    I("movaz {z0.s - z1.s}, ZA2H.S [w14, 2:3]", 0xc08642a0)
CHECKED(sme2p1, "armv9.4-a+sme2p1", SME2P1)

#define SME(I) \
    I("addha za2.s, p4/m, p5/m, z3.s", 0xc090b062) \
    I("addva za2.s, p4/m, p5/m, z3.s", 0xc091b062) \
    I("bfmopa za3.s, p6/m, p7/m, z4.h, z1.h", 0x8181f883) \
    I("bfmops za3.s, p6/m, p7/m, z4.h, z1.h", 0x8181f893) \
    I("fmopa za2.s, p4/m, p5/m, z3.s, z2.s", 0x8082b062) \
    I("fmops za0.s, p0/m, p1/m, z1.s, z4.s", 0x80842030) \
    I("smopa za2.s, p4/m, p5/m, z3.b, z2.b", 0xa082b062) \
    I("smops za2.s, p4/m, p5/m, z3.b, z2.b", 0xa082b072) \
    I("sumopa za2.s, p4/m, p5/m, z3.b, z2.b", 0xa0a2b062) \
    I("sumops za1.s, p6/m, p1/m, z2.b, z3.b", 0xa0a33851) \
    I("umopa za3.s, p6/m, p7/m, z4.b, z1.b", 0xa1a1f883) \
    I("umops za3.s, p6/m, p7/m, z4.b, z1.b", 0xa1a1f893) \
    I("usmopa za2.s, p5/m, p2/m, z3.b, z2.b", 0xa1825462) \
    I("usmops za3.s, p6/m, p7/m, z4.b, z1.b", 0xa181f893) \
    I("addspl x0, x2, #0", 0x04625800) \
    I("addsvl x0, x2, #0", 0x04225800) \
    I("rdsvl x0, #31", 0x04bf5be0) \
    I("mov z0.h, p0/m, za0v.h[w12, 0]", 0xc0428000) \
    I("mov za0h.d[w12, 0], p0/m, z0.d", 0xc0c00000) \
    I("zero {za}", 0xc00800ff) \
    I("zero {za0.h, za7.d}", 0xc00800d5) \
    I("ld1b {za0h.b[w15, 15]}, p7/z, [sp, xzr]", 0xe01f7fef) \
    I("ld1b {za0v.b[w15, 15]}, p7/z, [sp, x0]", 0xe000ffef) \
    I("ld1h {za1h.h[w15, 7]}, p7/z, [sp, xzr, lsl #1]", 0xe05f7fef) \
    I("ld1h {za1v.h[w15, 7]}, p7/z, [x0, x17, lsl #1]", 0xe051fc0f) \
    I("ld1w {za3h.s[w15, 3]}, p7/z, [sp, xzr, lsl #2]", 0xe09f7fef) \
    I("ld1w {za3v.s[w12, 3]}, p7/z, [x0, x1, lsl #2]", 0xe0819c0f) \
    I("ld1d {za7h.d[w15, 1]}, p7/z, [sp, xzr, lsl #3]", 0xe0df7fef) \
    I("ld1d {za7v.d[w15, 1]}, p7/z, [x0, x17, lsl #3]", 0xe0d1fc0f) \
    I("ld1q {za15h.q[w15, 0]}, p7/z, [sp, xzr, lsl #4]", 0xe1df7fef) \
    I("ld1q {za0v.q[w12, 0]}, p0/z, [x0, x1, lsl #4]", 0xe1c18000) \
    I("st1b {za0h.b[w15, 15]}, p7, [sp]", 0xe03f7fef) \
    I("st1b {za0v.b[w15, 15]}, p7, [sp]", 0xe03fffef) \
    I("st1h {za1h.h[w15, 7]}, p7, [sp]", 0xe07f7fef) \
    I("st1h {za1v.h[w15, 7]}, p7, [x0, x17, lsl #1]", 0xe071fc0f) \
    I("st1w {za3h.s[w15, 3]}, p7, [sp]", 0xe0bf7fef) \
    I("st1w {za3v.s[w15, 3]}, p7, [x0, x17, lsl #2]", 0xe0b1fc0f) \
    I("st1d {za7h.d[w15, 1]}, p7, [sp]", 0xe0ff7fef) \
    I("st1d {za7v.d[w15, 1]}, p7, [x0, x17, lsl #3]", 0xe0f1fc0f) \
    I("st1q {za15h.q[w15, 0]}, p7, [sp]", 0xe1ff7fef) \
    I("st1q {za15v.q[w15, 0]}, p7, [x0, x17, lsl #4]", 0xe1f1fc0f) \
    I("ldr za[w15, 0], [x17]", 0xe1006220) \
    I("str za[w15, 0], [x17]", 0xe1206220) \
    I("mrs x0, svcr", 0xd53b4240) \
    I("msr svcr, x0", 0xd51b4240) \
    I("smstart", 0xd503477f) \
    I("smstop", 0xd503467f) \
    I("psel p15, p9, p0.h[w14, 3]", 0x257a640f) \
    I("psel pn0, pn0, p0.s[w15, 0]", 0x25334000) \
    I("revd z3.q, p1/m, z5.q", 0x052e84a3) \
    I("sclamp z8.b, z1.b, z31.b", 0x441fc028) \
    I("uclamp z8.b, z1.b, z31.b", 0x441fc428) \
    I("movprfx z1, z4", 0x0420bc81) \
    I("PSEL PN0, PN0, P0.B[W12, 0]", 0x25244000)
CHECKED(sme, "armv8-a+sme", SME)

#define SME_F64(I) \
    I("fmopa za4.d, p7/m, p0/m, z5.d, z4.d", 0x80c41ca4) \
    I("fmops za5.d, p3/m, p2/m, z6.d, z3.d", 0x80c34cd5)
CHECKED(sme_f64, "armv8-a+sme-f64", SME_F64)

#define SME_F64F64(I) \
    I("fmopa za4.d, p7/m, p0/m, z5.d, z4.d", 0x80c41ca4) \
    I("fmops za5.d, p3/m, p2/m, z6.d, z3.d", 0x80c34cd5)
CHECKED(sme_f64f64, "armv8-a+sme-f64f64", SME_F64F64)

#define SME_I16I64(I) \
    I("addha za4.d, p7/m, p0/m, z5.d", 0xc0d01ca4) \
    I("addva za4.d, p7/m, p0/m, z5.d", 0xc0d11ca4) \
    I("smopa za6.d, p5/m, p4/m, z7.h, z2.h", 0xa0c294e6) \
    I("smops za4.d, p7/m, p0/m, z5.h, z4.h", 0xa0c41cb4) \
    I("sumopa za6.d, p5/m, p4/m, z7.h, z2.h", 0xa0e294e6) \
    I("sumops za6.d, p5/m, p4/m, z7.h, z2.h", 0xa0e294f6) \
    I("umopa za5.d, p3/m, p2/m, z6.h, z3.h", 0xa1e34cc5) \
    I("umops za5.d, p3/m, p2/m, z6.h, z3.h", 0xa1e34cd5) \
    I("usmopa za5.d, p3/m, p2/m, z6.h, z3.h", 0xa1c34cc5) \
    I("usmops za4.d, p7/m, p0/m, z5.h, z4.h", 0xa1c41cb4) \
    I("bfmopa za3.s, p6/m, p7/m, z4.h, z1.h", 0x8181f883) \
    I("bfmops za3.s, p6/m, p7/m, z4.h, z1.h", 0x8181f893)
CHECKED(sme_i16i64, "armv8-a+sme-i16i64", SME_I16I64)

#define SME_I64(I) \
    I("addha za4.d, p7/m, p0/m, z5.d", 0xc0d01ca4) \
    I("addva za4.d, p7/m, p0/m, z5.d", 0xc0d11ca4) \
    I("smopa za6.d, p5/m, p4/m, z7.h, z2.h", 0xa0c294e6) \
    I("smops za4.d, p7/m, p0/m, z5.h, z4.h", 0xa0c41cb4) \
    I("sumopa za6.d, p5/m, p4/m, z7.h, z2.h", 0xa0e294e6) \
    I("sumops za6.d, p5/m, p4/m, z7.h, z2.h", 0xa0e294f6) \
    I("umopa za5.d, p3/m, p2/m, z6.h, z3.h", 0xa1e34cc5) \
    I("umops za5.d, p3/m, p2/m, z6.h, z3.h", 0xa1e34cd5) \
    I("usmopa za5.d, p3/m, p2/m, z6.h, z3.h", 0xa1c34cc5) \
    I("usmops za4.d, p7/m, p0/m, z5.h, z4.h", 0xa1c41cb4) \
    I("bfmopa za3.s, p6/m, p7/m, z4.h, z1.h", 0x8181f883) \
    I("bfmops za3.s, p6/m, p7/m, z4.h, z1.h", 0x8181f893)
CHECKED(sme_i64, "armv8-a+sme-i64", SME_I64)

#define SME2(I) \
    I("whilege pn8.b, x16, x4, vlx2", 0x25244210) \
    I("mov {z0.b-z1.b}, za0h.b[w12, 14:15]", 0xc00600e0) \
    I("mov za0h.d[w12, 0:1], {z30.d-z31.d}", 0xc0c403c0) \
    I("fmax { z28.s - z31.s }, { z28.s - z31.s }, z0.s", 0xc1a0a91c) \
    I("fmax { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b91c) \
    I("fmaxnm { z28.s - z31.s }, { z28.s - z31.s }, z0.s", 0xc1a0a93c) \
    I("fmaxnm { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b93c) \
    I("fmin { z28.s - z31.s }, { z28.s - z31.s }, z0.s", 0xc1a0a91d) \
    I("fmin { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b91d) \
    I("fminnm { z28.s - z31.s }, { z28.s - z31.s }, z0.s", 0xc1a0a93d) \
    I("fminnm { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b93d) \
    I("smax { z28.h - z31.h }, { z28.h - z31.h }, z0.h", 0xc160a81c) \
    I("smax { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b81c) \
    I("smin { z28.h - z31.h }, { z28.h - z31.h }, z0.h", 0xc160a83c) \
    I("smin { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b83c) \
    I("sqdmulh { z28.h - z31.h }, { z28.h - z31.h }, z0.h", 0xc160ac1c) \
    I("sqdmulh { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0bc1c) \
    I("srshl { z28.h - z31.h }, { z28.h - z31.h }, z0.h", 0xc160aa3c) \
    I("srshl { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0ba3c) \
    I("umax { z28.h - z31.h }, { z28.h - z31.h }, z0.h", 0xc160a81d) \
    I("umax { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b81d) \
    I("umin { z28.h - z31.h }, { z28.h - z31.h }, z0.h", 0xc160a83d) \
    I("umin { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0b83d) \
    I("urshl { z28.h - z31.h }, { z28.h - z31.h }, z0.h", 0xc160aa3d) \
    I("urshl { z28.s - z31.s }, { z28.s - z31.s }, { z0.s - z3.s }", 0xc1a0ba3d) \
    I("fmla za.s[w8, 0, vgx4], { z0.s - z3.s }, z0.s[0]", 0xc1508000) \
    I("fmla za.s[w8, 7], { z0.s - z3.s }, { z0.s - z3.s }", 0xc1a11807) \
    I("FMLA ZA.S[W8, 0, VGX4], { Z0.S - Z3.S }, Z0.S[0]", 0xc1508000) \
    I("FMLA ZA.s[W8, 0, VGx4], { Z0.s - Z3.s }, { Z0.s - Z3.s }", 0xc1a11800) \
    I("fmls za.s[w8, 0, vgx4], { z0.s - z3.s }, z0.s[0]", 0xc1508010) \
    I("fmls za.s[w8, 7], { z0.s - z3.s }, { z0.s - z3.s }", 0xc1a1180f) \
    I("FMLS ZA.S[W8, 0, VGX4], { Z0.S - Z3.S }, Z0.S[0]", 0xc1508010) \
    I("FMLS ZA.s[W8, 0, VGx4], { Z0.s - Z3.s }, { Z0.s - Z3.s }", 0xc1a11808) \
    I("bfmlal za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc1909013) \
    I("bfmlal za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1a10813) \
    I("BFMLAL ZA.S[W8, 0:1], Z0.H, Z0.H[0]", 0xc1801010) \
    I("BFMLAL ZA.s[W8, 0:1, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1a10810) \
    I("bfmlsl za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc190901b) \
    I("bfmlsl za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1a1081b) \
    I("BFMLSL ZA.S[W8, 0:1], Z0.H, Z0.H[0]", 0xc1801018) \
    I("BFMLSL ZA.s[W8, 0:1, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1a10818) \
    I("fmlal za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc1909003) \
    I("fmlal za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1a10803) \
    I("FMLAL ZA.S[W8, 0:1], Z0.H, Z0.H[0]", 0xc1801000) \
    I("FMLAL ZA.s[W8, 0:1, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1a10800) \
    I("fmlsl za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc190900b) \
    I("fmlsl za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1a1080b) \
    I("FMLSL ZA.S[W8, 0:1], Z0.H, Z0.H[0]", 0xc1801008) \
    I("FMLSL ZA.s[W8, 0:1, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1a10808) \
    I("smlal za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc1d09003) \
    I("smlal za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e10803) \
    I("smlsl za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc1d0900b) \
    I("smlsl za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e1080b) \
    I("umlal za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc1d09013) \
    I("umlal za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e10813) \
    I("umlsl za.s[w8, 6:7], { z0.h - z3.h }, z0.h[0]", 0xc1d0901b) \
    I("umlsl za.s[w8, 6:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e1081b) \
    I("smlall za.s[w8, 4:7], { z0.b - z3.b }, z0.b[0]", 0xc1108001) \
    I("smlall za.s[w8, 4:7], { z0.b - z3.b }, { z0.b - z3.b }", 0xc1a10001) \
    I("smlsll za.s[w8, 4:7], { z0.b - z3.b }, z0.b[0]", 0xc1108009) \
    I("smlsll za.s[w8, 4:7], { z0.b - z3.b }, { z0.b - z3.b }", 0xc1a10009) \
    I("umlall za.s[w8, 4:7], { z0.b - z3.b }, z0.b[0]", 0xc1108011) \
    I("umlall za.s[w8, 4:7], { z0.b - z3.b }, { z0.b - z3.b }", 0xc1a10011) \
    I("umlsll za.s[w8, 4:7], { z0.b - z3.b }, z0.b[0]", 0xc1108019) \
    I("umlsll za.s[w8, 4:7], { z0.b - z3.b }, { z0.b - z3.b }", 0xc1a10019) \
    I("sumlall za.s[w8, 4:7], { z0.b - z3.b }, z0.b[0]", 0xc1108031) \
    I("sumlall za.s[w8, 0:3], { z31.b, z0.b }, z0.b", 0xc12003f4) \
    I("usmlall za.s[w8, 4:7], { z0.b - z3.b }, z0.b[0]", 0xc1108021) \
    I("usmlall za.s[w8, 4:7], { z0.b - z3.b }, { z0.b - z3.b }", 0xc1a10005) \
    I("bfdot za.s[w8, 0, vgx4], { z0.h - z3.h }, z0.h[0]", 0xc1509018) \
    I("bfdot za.s[w8, 7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1a11017) \
    I("BFDOT ZA.S[W8, 0, VGX4], { Z0.H - Z3.H }, Z0.H[0]", 0xc1509018) \
    I("BFDOT ZA.s[W8, 0, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1a11010) \
    I("fdot za.s[w8, 0, vgx4], { z0.h - z3.h }, z0.h[0]", 0xc1509008) \
    I("fdot z0.s, z0.h, z7.h[0]", 0x64274000) \
    I("FDOT ZA.S[W8, 0, VGX4], { Z0.H - Z3.H }, Z0.H[0]", 0xc1509008) \
    I("FDOT ZA.s[W8, 0, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1a11000) \
    I("usdot za.s[w8, 0, vgx4], { z0.b - z3.b }, z0.b[0]", 0xc1509028) \
    I("usdot za.s[w8, 7], { z0.b - z3.b }, { z0.b - z3.b }", 0xc1a1140f) \
    I("USDOT ZA.S[W8, 0, VGX4], { Z0.B - Z3.B }, Z0.B[0]", 0xc1509028) \
    I("USDOT ZA.s[W8, 0, VGx4], { Z0.b - Z3.b }, { Z0.b - Z3.b }", 0xc1a11408) \
    I("sdot za.s[w8, 0, vgx4], { z0.h - z3.h }, z0.h[0]", 0xc1509000) \
    I("sdot z0.s, z0.h, z7.h[0]", 0x4487c800) \
    I("SDOT ZA.S[W8, 0, VGX4], { Z0.H - Z3.H }, Z0.H[0]", 0xc1509000) \
    I("SDOT ZA.s[W8, 0, VGx4], { Z0.b - Z3.b }, { Z0.b - Z3.b }", 0xc1a11400) \
    I("udot za.s[w8, 0, vgx4], { z0.h - z3.h }, z0.h[0]", 0xc1509010) \
    I("udot z0.s, z0.h, z7.h[0]", 0x4487cc00) \
    I("UDOT ZA.S[W8, 0, VGX4], { Z0.H - Z3.H }, Z0.H[0]", 0xc1509010) \
    I("UDOT ZA.s[W8, 0, VGx4], { Z0.b - Z3.b }, { Z0.b - Z3.b }", 0xc1a11410) \
    I("sudot za.s[w8, 0, vgx4], { z0.b - z3.b }, z0.b[0]", 0xc1509038) \
    I("sudot za.s[w8, 0], { z31.b, z0.b }, z0.b", 0xc12017f8) \
    I("SUDOT ZA.s[W8, 0, VGx4], { Z0.b - Z3.b }, Z0.b[0]", 0xc1509038) \
    I("bfvdot za.s[w8, 0], { z0.h - z1.h }, z15.h[0]", 0xc15f0018) \
    I("BFVDOT ZA.s[W8, 0, VGx2], { Z0.h - Z1.h }, Z0.h[0]", 0xc1500018) \
    I("fvdot za.s[w8, 0], { z0.h - z1.h }, z15.h[0]", 0xc15f0008) \
    I("FVDOT ZA.s[W8, 0, VGx2], { Z0.h - Z1.h }, Z0.h[0]", 0xc1500008) \
    I("svdot za.s[w8, 0], { z0.h - z1.h }, z15.h[0]", 0xc15f0020) \
    I("SVDOT ZA.s[W8, 0, VGx2], { Z0.h - Z1.h }, Z0.h[0]", 0xc1500020) \
    I("uvdot za.s[w8, 0], { z0.h - z1.h }, z15.h[0]", 0xc15f0030) \
    I("UVDOT ZA.s[W8, 0, VGx2], { Z0.h - Z1.h }, Z0.h[0]", 0xc1500030) \
    I("ld1b { z0.b - z3.b }, pn8/z, [x0, #28, mul vl]", 0xa0478000) \
    I("ld1b { z0.b, z4.b, z8.b, z12.b }, pn8/z, [sp, x1]", 0xa10183e0) \
    I("LD1B { Z0.B, Z8.B }, PN8/Z, [X0]", 0xa1400000) \
    I("LD1B { Z0.B, Z8.B }, PN8/Z, [X0, X1]", 0xa1010000) \
    I("ldnt1b { z0.b - z3.b }, pn8/z, [x0, #28, mul vl]", 0xa0478001) \
    I("ldnt1b { z0.b, z4.b, z8.b, z12.b }, pn8/z, [sp, x1]", 0xa10183e8) \
    I("LDNT1B { Z0.B, Z8.B }, PN8/Z, [X0]", 0xa1400008) \
    I("LDNT1B { Z0.B, Z8.B }, PN8/Z, [X0, X1]", 0xa1010008) \
    I("st1b { z0.b - z3.b }, pn8, [x0, #28, mul vl]", 0xa0678000) \
    I("st1b { z0.b, z4.b, z8.b, z12.b }, pn8, [sp, x1]", 0xa12183e0) \
    I("ST1B { Z0.B, Z8.B }, PN8, [X0]", 0xa1600000) \
    I("ST1B { Z0.B, Z8.B }, PN8, [X0, X1]", 0xa1210000) \
    I("stnt1b { z0.b - z3.b }, pn8, [x0, #28, mul vl]", 0xa0678001) \
    I("stnt1b { z0.b, z4.b, z8.b, z12.b }, pn8, [sp, x1]", 0xa12183e8) \
    I("STNT1B { Z0.B, Z8.B }, PN8, [X0]", 0xa1600008) \
    I("STNT1B { Z0.B, Z8.B }, PN8, [X0, X1]", 0xa1210008) \
    I("suvdot za.s[w8, 0], { z0.b - z3.b }, z15.b[0]", 0xc15f8038) \
    I("SUVDOT ZA.s[W8, 0, VGx4], { Z0.b - Z3.b }, Z0.b[0]", 0xc1508038) \
    I("usvdot za.s[w8, 0], { z0.b - z3.b }, z15.b[0]", 0xc15f8028) \
    I("USVDOT ZA.s[W8, 0, VGx4], { Z0.b - Z3.b }, Z0.b[0]", 0xc1508028) \
    I("bmopa za0.s, p0/m, p0/m, z31.s, z0.s", 0x808003e8) \
    I("bmops za0.s, p0/m, p0/m, z31.s, z0.s", 0x808003f8) \
    I("smopa za0.s, p0/m, p0/m, z31.h, z0.h", 0xa08003e8) \
    I("smops za0.s, p0/m, p0/m, z31.h, z0.h", 0xa08003f8) \
    I("umopa za0.s, p0/m, p0/m, z31.h, z0.h", 0xa18003e8) \
    I("umops za0.s, p0/m, p0/m, z31.h, z0.h", 0xa18003f8) \
    I("fclamp { z28.s - z31.s }, z0.s, z0.s", 0xc1a0c81c) \
    I("fclamp z0.s, z0.s, z31.s", 0x64bf2400) \
    I("sclamp { z28.b - z31.b }, z0.b, z0.b", 0xc120cc1c) \
    I("uclamp { z28.b - z31.b }, z0.b, z0.b", 0xc120cc1d) \
    I("fcvtzs { z0.s, z1.s }, { z30.s - z31.s }", 0xc121e3c0) \
    I("fcvtzu { z0.s, z1.s }, { z30.s - z31.s }", 0xc121e3e0) \
    I("frinta { z0.s, z1.s }, { z30.s - z31.s }", 0xc1ace3c0) \
    I("frintm { z0.s, z1.s }, { z30.s - z31.s }", 0xc1aae3c0) \
    I("frintn { z0.s, z1.s }, { z30.s - z31.s }", 0xc1a8e3c0) \
    I("frintp { z0.s, z1.s }, { z30.s - z31.s }", 0xc1a9e3c0) \
    I("scvtf { z0.s, z1.s }, { z30.s - z31.s }", 0xc122e3c0) \
    I("ucvtf { z0.s, z1.s }, { z30.s - z31.s }", 0xc122e3e0) \
    I("bfcvt z0.h, { z30.s - z31.s }", 0xc160e3c0) \
    I("bfcvtn z0.h, { z30.s - z31.s }", 0xc160e3e0) \
    I("fcvt z0.h, { z30.s - z31.s }", 0xc120e3c0) \
    I("fcvtn z0.h, { z30.s - z31.s }", 0xc120e3e0) \
    I("sqcvt z0.h, { z30.s - z31.s }", 0xc123e3c0) \
    I("sqcvtu z0.h, { z30.s - z31.s }", 0xc163e3c0) \
    I("uqcvt z0.h, { z30.s - z31.s }", 0xc123e3e0) \
    I("sqcvtn z0.b, { z28.s - z31.s }", 0xc133e3c0) \
    I("sqcvtun z0.b, { z28.s - z31.s }", 0xc173e3c0) \
    I("uqcvtn z0.b, { z28.s - z31.s }", 0xc133e3e0) \
    I("sqrshr z0.h, {z0.s-z1.s}, #2", 0xc1eed400) \
    I("sqrshru z0.h, {z0.s-z1.s}, #16", 0xc1f0d400) \
    I("uqrshr z0.h, {z0.s-z1.s}, #16", 0xc1e0d420) \
    I("sqrshrn z0.b, { z0.s - z3.s }, #32", 0xc160dc00) \
    I("sqrshrun z0.b, { z0.s - z3.s }, #32", 0xc160dc40) \
    I("uqrshrn z0.b, { z0.s - z3.s }, #32", 0xc160dc20) \
    I("sunpk { z0.h - z3.h }, { z30.b - z31.b }", 0xc175e3c0) \
    I("sunpk { z0.d, z1.d }, z31.s", 0xc1e5e3e0) \
    I("uunpk { z0.h - z3.h }, { z30.b - z31.b }", 0xc175e3c1) \
    I("uunpk { z0.d, z1.d }, z31.s", 0xc1e5e3e1) \
    I("ld1d { z0.d - z3.d }, pn8/z, [x0, #28, mul vl]", 0xa047e000) \
    I("ld1d { z0.d, z4.d, z8.d, z12.d }, pn8/z, [sp, x1, lsl #3]", 0xa101e3e0) \
    I("LD1D { Z0.D, Z8.D }, PN8/Z, [X0]", 0xa1406000) \
    I("LD1D { Z0.D, Z8.D }, PN8/Z, [X0, X1, LSL #3]", 0xa1016000) \
    I("ldnt1d { z0.d - z3.d }, pn8/z, [x0, #28, mul vl]", 0xa047e001) \
    I("ldnt1d { z0.d, z4.d, z8.d, z12.d }, pn8/z, [sp, x1, lsl #3]", 0xa101e3e8) \
    I("LDNT1D { Z0.D, Z8.D }, PN8/Z, [X0]", 0xa1406008) \
    I("LDNT1D { Z0.D, Z8.D }, PN8/Z, [X0, X1, LSL #3]", 0xa1016008) \
    I("st1d { z0.d - z3.d }, pn8, [x0, #28, mul vl]", 0xa067e000) \
    I("st1d { z0.d, z4.d, z8.d, z12.d }, pn8, [sp, x1, lsl #3]", 0xa121e3e0) \
    I("ST1D { Z0.D, Z8.D }, PN8, [X0]", 0xa1606000) \
    I("ST1D { Z0.D, Z8.D }, PN8, [X0, X1, LSL #3]", 0xa1216000) \
    I("stnt1d { z0.d - z3.d }, pn8, [x0, #28, mul vl]", 0xa067e001) \
    I("stnt1d { z0.d, z4.d, z8.d, z12.d }, pn8, [sp, x1, lsl #3]", 0xa121e3e8) \
    I("STNT1D { Z0.D, Z8.D }, PN8, [X0]", 0xa1606008) \
    I("STNT1D { Z0.D, Z8.D }, PN8, [X0, X1, LSL #3]", 0xa1216008) \
    I("uzp { z0.h - z1.h }, z0.h, z31.h", 0xc17fd001) \
    I("uzp { z0.d - z3.d }, { z28.d - z31.d }", 0xc1f6e382) \
    I("zip { z0.h - z1.h }, z0.h, z31.h", 0xc17fd000) \
    I("zip { z0.d - z3.d }, { z28.d - z31.d }", 0xc1f6e380) \
    I("ld1h { z0.h - z3.h }, pn8/z, [x0, #28, mul vl]", 0xa047a000) \
    I("ld1h { z0.h, z4.h, z8.h, z12.h }, pn8/z, [sp, x1, lsl #1]", 0xa101a3e0) \
    I("LD1H { Z0.H, Z8.H }, PN8/Z, [X0]", 0xa1402000) \
    I("LD1H { Z0.H, Z8.H }, PN8/Z, [X0, X1, LSL #1]", 0xa1012000) \
    I("ldnt1h { z0.h - z3.h }, pn8/z, [x0, #28, mul vl]", 0xa047a001) \
    I("ldnt1h { z0.h, z4.h, z8.h, z12.h }, pn8/z, [sp, x1, lsl #1]", 0xa101a3e8) \
    I("LDNT1H { Z0.H, Z8.H }, PN8/Z, [X0]", 0xa1402008) \
    I("LDNT1H { Z0.H, Z8.H }, PN8/Z, [X0, X1, LSL #1]", 0xa1012008) \
    I("st1h { z0.h - z3.h }, pn8, [x0, #28, mul vl]", 0xa067a000) \
    I("st1h { z0.h, z4.h, z8.h, z12.h }, pn8, [sp, x1, lsl #1]", 0xa121a3e0) \
    I("ST1H { Z0.H, Z8.H }, PN8, [X0]", 0xa1602000) \
    I("ST1H { Z0.H, Z8.H }, PN8, [X0, X1, LSL #1]", 0xa1212000) \
    I("stnt1h { z0.h - z3.h }, pn8, [x0, #28, mul vl]", 0xa067a001) \
    I("stnt1h { z0.h, z4.h, z8.h, z12.h }, pn8, [sp, x1, lsl #1]", 0xa121a3e8) \
    I("STNT1H { Z0.H, Z8.H }, PN8, [X0]", 0xa1602008) \
    I("STNT1H { Z0.H, Z8.H }, PN8, [X0, X1, LSL #1]", 0xa1212008) \
    I("ld1w { z0.s - z3.s }, pn8/z, [x0, #28, mul vl]", 0xa047c000) \
    I("ld1w { z0.s, z4.s, z8.s, z12.s }, pn8/z, [sp, x1, lsl #2]", 0xa101c3e0) \
    I("LD1W { Z0.S, Z8.S }, PN8/Z, [X0]", 0xa1404000) \
    I("LD1W { Z0.S, Z8.S }, PN8/Z, [X0, X1, LSL #2]", 0xa1014000) \
    I("ldnt1w { z0.s - z3.s }, pn8/z, [x0, #28, mul vl]", 0xa047c001) \
    I("ldnt1w { z0.s, z4.s, z8.s, z12.s }, pn8/z, [sp, x1, lsl #2]", 0xa101c3e8) \
    I("LDNT1W { Z0.S, Z8.S }, PN8/Z, [X0]", 0xa1404008) \
    I("LDNT1W { Z0.S, Z8.S }, PN8/Z, [X0, X1, LSL #2]", 0xa1014008) \
    I("st1w { z0.s - z3.s }, pn8, [x0, #28, mul vl]", 0xa067c000) \
    I("st1w { z0.s, z4.s, z8.s, z12.s }, pn8, [sp, x1, lsl #2]", 0xa121c3e0) \
    I("ST1W { Z0.S, Z8.S }, PN8, [X0]", 0xa1604000) \
    I("ST1W { Z0.S, Z8.S }, PN8, [X0, X1, LSL #2]", 0xa1214000) \
    I("stnt1w { z0.s - z3.s }, pn8, [x0, #28, mul vl]", 0xa067c001) \
    I("stnt1w { z0.s, z4.s, z8.s, z12.s }, pn8, [sp, x1, lsl #2]", 0xa121c3e8) \
    I("STNT1W { Z0.S, Z8.S }, PN8, [X0]", 0xa1604008) \
    I("STNT1W { Z0.S, Z8.S }, PN8, [X0, X1, LSL #2]", 0xa1214008) \
    I("cntp xzr, pn0.b, vlx2", 0x2520821f) \
    I("cntp x0, pn15.d, vlx2", 0x25e083e0) \
    I("CNTP X11, PN13.b, VLx4", 0x252087ab) \
    I("CNTP X15, PN8.s, VLx4", 0x25a0870f) \
    I("pext p0.h, pn8[3]", 0x25607310) \
    I("pext { p15.d, p0.d }, pn8[0]", 0x25e0741f) \
    I("PEXT P0.H, PN8[0]", 0x25607010) \
    I("PEXT { P0.S - P1.S }, PN8[0]", 0x25a07410) \
    I("ptrue pn15.b", 0x25207817) \
    I("sel { z28.b - z31.b }, pn8, { z0.b - z3.b }, { z0.b - z3.b }", 0xc121801c) \
    I("whilege pn8.b, xzr, x0, vlx2", 0x252043f0) \
    I("whilege { p0.d - p1.d }, xzr, x0", 0x25e053f0) \
    I("WHILEGE PN8.h, X0, X0, VLx4", 0x25606010) \
    I("WHILEGE { P0.s - P1.s }, X0, X0", 0x25a05010) \
    I("whilegt pn8.b, xzr, x0, vlx2", 0x252043f8) \
    I("whilegt { p0.d - p1.d }, xzr, x0", 0x25e053f1) \
    I("WHILEGT PN8.h, X0, X0, VLx4", 0x25606018) \
    I("WHILEGT { P0.s - P1.s }, X0, X0", 0x25a05011) \
    I("whilehi pn8.b, xzr, x0, vlx2", 0x25204bf8) \
    I("whilehi { p0.d - p1.d }, xzr, x0", 0x25e05bf1) \
    I("WHILEHI PN8.h, X0, X0, VLx4", 0x25606818) \
    I("WHILEHI { P0.s - P1.s }, X0, X0", 0x25a05811) \
    I("whilehs pn8.b, xzr, x0, vlx2", 0x25204bf0) \
    I("whilehs { p0.d - p1.d }, xzr, x0", 0x25e05bf0) \
    I("WHILEHS PN8.h, X0, X0, VLx4", 0x25606810) \
    I("WHILEHS { P0.s - P1.s }, X0, X0", 0x25a05810) \
    I("whilele pn8.b, xzr, x0, vlx2", 0x252047f8) \
    I("whilele { p0.d - p1.d }, xzr, x0", 0x25e057f1) \
    I("WHILELE PN8.h, X0, X0, VLx4", 0x25606418) \
    I("WHILELE { P0.s - P1.s }, X0, X0", 0x25a05411) \
    I("whilelt pn8.b, xzr, x0, vlx2", 0x252047f0) \
    I("whilelt { p0.d - p1.d }, xzr, x0", 0x25e057f0) \
    I("WHILELT PN8.h, X0, X0, VLx4", 0x25606410) \
    I("WHILELT { P0.s - P1.s }, X0, X0", 0x25a05410) \
    I("whilelo pn8.b, xzr, x0, vlx2", 0x25204ff0) \
    I("whilelo { p0.d - p1.d }, xzr, x0", 0x25e05ff0) \
    I("WHILELO PN8.h, X0, X0, VLx4", 0x25606c10) \
    I("WHILELO { P0.s - P1.s }, X0, X0", 0x25a05c10) \
    I("whilels pn8.b, xzr, x0, vlx2", 0x25204ff8) \
    I("whilels { p0.d - p1.d }, xzr, x0", 0x25e05ff1) \
    I("WHILELS PN8.h, X0, X0, VLx4", 0x25606c18) \
    I("WHILELS { P0.s - P1.s }, X0, X0", 0x25a05c11) \
    I("zero { zt0 }", 0xc0480001) \
    I("ZERO { ZT0 }", 0xc0480001) \
    I("movt x15, zt0[40]", 0xc04c53ef) \
    I("MOVT X0, ZT0[0]", 0xc04c03e0) \
    I("ldr zt0, [x30]", 0xe11f83c0) \
    I("LDR ZT0, [X0]", 0xe11f8000) \
    I("str zt0, [x30]", 0xe13f83c0) \
    I("STR ZT0, [X0]", 0xe13f8000) \
    I("luti2 z0.h, zt0, z31[0]", 0xc0cc13e0) \
    I("luti2 { z28.h - z31.h }, zt0, z0[0]", 0xc08c901c) \
    I("LUTI2 Z0.B, ZT0, Z0[0]", 0xc0cc0000) \
    I("luti4 z0.h, zt0, z31[0]", 0xc0ca13e0) \
    I("luti4 { z28.h - z31.h }, zt0, z0[0]", 0xc08a901c) \
    I("LUTI4 Z0.b, ZT0, Z0[0]", 0xc0ca0000) \
    I("add za.s[w8, 0, vgx4], { z0.s - z3.s }", 0xc1a11c10) \
    I("add { z28.s - z31.s }, { z28.s - z31.s }, z0.s", 0xc1a0ab1c) \
    I("ADD ZA.S[W8, 0, VGX4], { Z0.S - Z3.S }", 0xc1a11c10) \
    I("ADD ZA.s[W8, 0, VGx4], { Z0.s - Z3.s }, { Z0.s - Z3.s }", 0xc1a11810) \
    I("sub za.s[w8, 0, vgx4], { z0.s - z3.s }", 0xc1a11c18) \
    I("sub za.s[w8, 7], { z0.s - z3.s }, { z0.s - z3.s }", 0xc1a1181f) \
    I("SUB ZA.S[W8, 0, VGX4], { Z0.S - Z3.S }", 0xc1a11c18) \
    I("SUB ZA.s[W8, 0, VGx4], { Z0.s - Z3.s }, { Z0.s - Z3.s }", 0xc1a11818) \
    I("fadd za.s[w11, 0], { z0.s - z3.s }", 0xc1a17c00) \
    I("FADD ZA.s[W8, 0, VGx4], { Z0.s - Z3.s }", 0xc1a11c00) \
    I("fsub za.s[w11, 0], { z0.s - z3.s }", 0xc1a17c08) \
    I("FSUB ZA.s[W8, 0, VGx4], { Z0.s - Z3.s }", 0xc1a11c08) \
    I("bfmlslb z0.s, z0.h, z0.h[7]", 0x64f86800) \
    I("movprfx z0, z1", 0x0420bc20) \
    I("bfmlslt z0.s, z0.h, z0.h[7]", 0x64f86c00)
CHECKED(sme2, "armv8-a+sme2", SME2)

#define SME2_SME_F64F64(I) \
    I("fadd za.d[w11, 0], { z0.d - z3.d }", 0xc1e17c00) \
    I("FADD ZA.d[W8, 0, VGx4], { Z0.d - Z3.d }", 0xc1e11c00) \
    I("fsub za.d[w11, 0], { z0.d - z3.d }", 0xc1e17c08) \
    I("FSUB ZA.d[W8, 0, VGx4], { Z0.d - Z3.d }", 0xc1e11c08) \
    I("fmla za.d[w8, 0, vgx4], { z0.d - z3.d }, z0.d[0]", 0xc1d08000) \
    I("fmla za.d[w8, 7], { z0.d - z3.d }, { z0.d - z3.d }", 0xc1e11807) \
    I("FMLA ZA.D[W8, 0, VGX4], { Z0.D - Z3.D }, Z0.D[0]", 0xc1d08000) \
    I("FMLA ZA.d[W8, 0, VGx4], { Z0.d - Z3.d }, { Z0.d - Z3.d }", 0xc1e11800) \
    I("fmls za.d[w8, 0, vgx4], { z0.d - z3.d }, z0.d[0]", 0xc1d08010) \
    I("fmls za.d[w8, 7], { z0.d - z3.d }, { z0.d - z3.d }", 0xc1e1180f) \
    I("FMLS ZA.D[W8, 0, VGX4], { Z0.D - Z3.D }, Z0.D[0]", 0xc1d08010) \
    I("FMLS ZA.d[W8, 0, VGx4], { Z0.d - Z3.d }, { Z0.d - Z3.d }", 0xc1e11808)
CHECKED(sme2_sme_f64f64, "armv8-a+sme2+sme-f64f64", SME2_SME_F64F64)

#define SME2_SME_I16I64(I) \
    I("add za.d[w8, 0, vgx4], { z0.d - z3.d }", 0xc1e11c10) \
    I("add za.d[w8, 7], { z0.d - z3.d }, { z0.d - z3.d }", 0xc1e11817) \
    I("ADD ZA.D[W8, 0, VGX4], { Z0.D - Z3.D }", 0xc1e11c10) \
    I("ADD ZA.d[W8, 0, VGx4], { Z0.d - Z3.d }, { Z0.d - Z3.d }", 0xc1e11810) \
    I("smlall za.d[w8, 4:7], { z0.h - z3.h }, z0.h[0]", 0xc1908001) \
    I("smlall za.d[w8, 4:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e10001) \
    I("smlsll za.d[w8, 4:7], { z0.h - z3.h }, z0.h[0]", 0xc1908009) \
    I("smlsll za.d[w8, 4:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e10009) \
    I("umlall za.d[w8, 4:7], { z0.h - z3.h }, z0.h[0]", 0xc1908011) \
    I("umlall za.d[w8, 4:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e10011) \
    I("umlsll za.d[w8, 4:7], { z0.h - z3.h }, z0.h[0]", 0xc1908019) \
    I("umlsll za.d[w8, 4:7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e10019) \
    I("sdot za.d[w8, 0, vgx4], { z0.h - z3.h }, z0.h[0]", 0xc1d08008) \
    I("sdot za.d[w8, 7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e11407) \
    I("SDOT ZA.D[W8, 0, VGX4], { Z0.H - Z3.H }, Z0.H[0]", 0xc1d08008) \
    I("SDOT ZA.d[W8, 0, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1e11400) \
    I("udot za.d[w8, 0, vgx4], { z0.h - z3.h }, z0.h[0]", 0xc1d08018) \
    I("udot za.d[w8, 7], { z0.h - z3.h }, { z0.h - z3.h }", 0xc1e11417) \
    I("UDOT ZA.D[W8, 0, VGX4], { Z0.H - Z3.H }, Z0.H[0]", 0xc1d08018) \
    I("UDOT ZA.d[W8, 0, VGx4], { Z0.h - Z3.h }, { Z0.h - Z3.h }", 0xc1e11410) \
    I("svdot za.d[w8, 0], { z0.h - z3.h }, z15.h[0]", 0xc1df8808) \
    I("SVDOT ZA.d[W8, 0, VGx4], { Z0.h - Z3.h }, Z0.h[0]", 0xc1d08808) \
    I("uvdot za.d[w8, 0], { z0.h - z3.h }, z15.h[0]", 0xc1df8818) \
    I("UVDOT ZA.d[W8, 0, VGx4], { Z0.h - Z3.h }, Z0.h[0]", 0xc1d08818)
CHECKED(sme2_sme_i16i64, "armv8-a+sme2+sme-i16i64", SME2_SME_I16I64)

/* Operands in the registers an array of SME is indexed by, and the names of
   the scalable state among the clobbers. */
int index_registers(void) {
#if defined(__aarch64__)
    unsigned int low, high;
    int a = 1, b = 2;
    __asm__("ldr %w0, 77f\n" "ldr %w1, 78f\n" "b 79f\n" "77: add %w2, %w2, #0\n" "78: add %w3, %w3, #0\n" "79:"
            : "=&r"(low), "=&r"(high) : "Uci"(a), "Ucj"(b) : "za", "zt0", "p0", "p15", "pn8", "ffr", "z8", "w8", "w12");
    if ((low & 31) < 9 || (low & 31) > 11) return 1;
    if ((high & 31) < 13 || (high & 31) > 15) return 2;
    if (((low >> 5) & 31) != (low & 31) || ((high >> 5) & 31) != (high & 31)) return 3;
#endif
    return 0;
}

int low_vector_registers(void) {
#if defined(__aarch64__)
    unsigned int first, second;
    float a = 1, b = 2;
    __asm__("ldr %w0, 77f\n" "ldr %w1, 78f\n" "b 79f\n" "77: fmov %s2, %s2\n" "78: fmov %s3, %s3\n" "79:"
            : "=&r"(first), "=&r"(second) : "y"(a), "x"(b)
            : "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v8", "v9", "v10", "v11", "v12", "v13", "v14");
    if ((first & 31) != 7) return 1;
    if ((second & 31) != 15) return 2;
#endif
    return 0;
}
