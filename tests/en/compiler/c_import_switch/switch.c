/* Every shape of switch the lowering tells apart. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

static int fall(int x) {
    int r = 0;
    switch (x) {
    case 1: r += 1;
    case 2: r += 2; break;
    case 3: case 4: r += 4;
    case 5: { r += 5; return r; }
    default: r = 100;
    case 7: r++; break;
    case -3: if (x) { r = 9; break; } else return 3;
    }
    return r;
}

static int ranges(int x) {
    switch (x) {
    case -10 ... -3: return 1;
    case 'a' ... 'z': return 2;
    case -2147483647 - 1: return 3;
    case 2147483000 ... 2147483647: return 4;
    }
    return 0;
}

static int wide(long long x) {
    switch (x) {
    case -9223372036854775807ll - 1: return 1;
    case 0x100000001ll: return 2;
    case 1ll << 40 ... (1ll << 41): return 3;
    default: return 0;
    }
}

static int huge(__int128 x) {
    switch (x) { case 5: return 1; case -7: return 2; case 100 ... 200: return 3; default: return 4; }
}

/* A loop whose body holds the labels. */
static int duff(const char *s, int n) {
    int r = 0, k = (n + 3) / 4;
    switch (n % 4) {
    case 0: do { r += *s++;
    case 3:      r += *s++ * 2;
    case 2:      r += *s++ * 3;
    case 1:      r += *s++ * 5;
            } while (--k > 0);
    }
    return r;
}

static int steps(int x) {
    int r = 0;
again:
    switch (x) {
    case 0: r += 1; x = 3; goto again;
    case 3: r += 10; break;
    case -4: r += 3; x++; goto again;
    case -3: x = 0; goto again;
    case 50 ... 60: x -= 50; goto again;
    default: goto out;
    }
    r += 100;
out:
    return r;
}

/* continue inside a switch is the loop's. */
static int nested(int a, int b) {
    int r = 0;
    for (int i = 0; i < 4; i++) {
        switch (a + i) {
        case 1:
            switch (b) { case 0: r += 10; break; case 1: continue; default: r += 7; }
            r += 1;
            break;
        case 2: continue;
        case 3: r += 100; break;
        }
        r += 1000;
    }
    return r;
}

static int large(int x) {
    switch (x) {
    case 0: x += 0;
    case 2: x += 1;
    case 4: x += 2; break;
    case 6: x += 3;
    case 8: x += 4;
    case 10: x += 5; break;
    case 12: x += 6;
    case 14: x += 7;
    case 16: x += 8; break;
    case 18: x += 9;
    case 20: x += 10;
    case 22: x += 11; break;
    case 24: x += 12;
    case 26: x += 13;
    case 28: x += 14; break;
    case 30: x += 15;
    case 32: x += 16;
    case 34: x += 17; break;
    case 36: x += 18;
    case 38: x += 19;
    case 40: x += 20; break;
    case 42: x += 21;
    case 44: x += 22;
    case 46: x += 23; break;
    case 48: x += 24;
    case 50: x += 25;
    case 52: x += 26; break;
    case 54: x += 27;
    case 56: x += 28;
    case 58: x += 29; break;
    case 60: x += 30;
    case 62: x += 31;
    case 64: x += 32; break;
    case 66: x += 33;
    case 68: x += 34;
    case 70: x += 35; break;
    case 72: x += 36;
    case 74: x += 37;
    case 76: x += 38; break;
    case 78: x += 39;
    case 80: x += 40;
    case 82: x += 41; break;
    case 84: x += 42;
    case 86: x += 43;
    case 88: x += 44; break;
    case 90: x += 45;
    case 92: x += 46;
    case 94: x += 47; break;
    case 96: x += 48;
    case 98: x += 49;
    case 100: x += 50; break;
    case 102: x += 51;
    case 104: x += 52;
    case 106: x += 53; break;
    case 108: x += 54;
    case 110: x += 55;
    case 112: x += 56; break;
    case 114: x += 57;
    case 116: x += 58;
    case 118: x += 59; break;
    case 120: x += 60;
    case 122: x += 61;
    case 124: x += 62; break;
    case 126: x += 63;
    case 128: x += 64;
    case 130: x += 65; break;
    case 132: x += 66;
    case 134: x += 67;
    case 136: x += 68; break;
    case 138: x += 69;
    case 140: x += 70;
    case 142: x += 71; break;
    case 144: x += 72;
    case 146: x += 73;
    case 148: x += 74; break;
    case 150: x += 75;
    case 152: x += 76;
    case 154: x += 77; break;
    case 156: x += 78;
    case 158: x += 79;
    case 160: x += 80; break;
    case 162: x += 81;
    case 164: x += 82;
    case 166: x += 83; break;
    case 168: x += 84;
    case 170: x += 85;
    case 172: x += 86; break;
    case 174: x += 87;
    case 176: x += 88;
    case 178: x += 89; break;
    case 180: x += 90;
    case 182: x += 91;
    case 184: x += 92; break;
    case 186: x += 93;
    case 188: x += 94;
    case 190: x += 95; break;
    case 192: x += 96;
    case 194: x += 97;
    case 196: x += 98; break;
    case 198: x += 99;
    case 200: x += 100;
    case 202: x += 101; break;
    case 204: x += 102;
    case 206: x += 103;
    case 208: x += 104; break;
    case 210: x += 105;
    case 212: x += 106;
    case 214: x += 107; break;
    case 216: x += 108;
    case 218: x += 109;
    case 220: x += 110; break;
    case 222: x += 111;
    case 224: x += 112;
    case 226: x += 113; break;
    case 228: x += 114;
    case 230: x += 115;
    case 232: x += 116; break;
    case 234: x += 117;
    case 236: x += 118;
    case 238: x += 119; break;
    case 240: x += 120;
    case 242: x += 121;
    case 244: x += 122; break;
    case 246: x += 123;
    case 248: x += 124;
    case 250: x += 125; break;
    case 252: x += 126;
    case 254: x += 127;
    case 256: x += 128; break;
    case 258: x += 129;
    case 260: x += 130;
    case 262: x += 131; break;
    case 264: x += 132;
    case 266: x += 133;
    case 268: x += 134; break;
    case 270: x += 135;
    case 272: x += 136;
    case 274: x += 137; break;
    case 276: x += 138;
    case 278: x += 139;
    case 280: x += 140; break;
    case 282: x += 141;
    case 284: x += 142;
    case 286: x += 143; break;
    case 288: x += 144;
    case 290: x += 145;
    case 292: x += 146; break;
    case 294: x += 147;
    case 296: x += 148;
    case 298: x += 149; break;
    case 300: x += 150;
    case 302: x += 151;
    case 304: x += 152; break;
    case 306: x += 153;
    case 308: x += 154;
    case 310: x += 155; break;
    case 312: x += 156;
    case 314: x += 157;
    case 316: x += 158; break;
    case 318: x += 159;
    case 320: x += 160;
    case 322: x += 161; break;
    case 324: x += 162;
    case 326: x += 163;
    case 328: x += 164; break;
    case 330: x += 165;
    case 332: x += 166;
    case 334: x += 167; break;
    case 336: x += 168;
    case 338: x += 169;
    case 340: x += 170; break;
    case 342: x += 171;
    case 344: x += 172;
    case 346: x += 173; break;
    case 348: x += 174;
    case 350: x += 175;
    case 352: x += 176; break;
    case 354: x += 177;
    case 356: x += 178;
    case 358: x += 179; break;
    case 360: x += 180;
    case 362: x += 181;
    case 364: x += 182; break;
    case 366: x += 183;
    case 368: x += 184;
    case 370: x += 185; break;
    case 372: x += 186;
    case 374: x += 187;
    case 376: x += 188; break;
    case 378: x += 189;
    case 380: x += 190;
    case 382: x += 191; break;
    case 384: x += 192;
    case 386: x += 193;
    case 388: x += 194; break;
    case 390: x += 195;
    case 392: x += 196;
    case 394: x += 197; break;
    case 396: x += 198;
    case 398: x += 199;
    case 400: x += 200; break;
    case 402: x += 201;
    case 404: x += 202;
    case 406: x += 203; break;
    case 408: x += 204;
    case 410: x += 205;
    case 412: x += 206; break;
    case 414: x += 207;
    case 416: x += 208;
    case 418: x += 209; break;
    case 420: x += 210;
    case 422: x += 211;
    case 424: x += 212; break;
    case 426: x += 213;
    case 428: x += 214;
    case 430: x += 215; break;
    case 432: x += 216;
    case 434: x += 217;
    case 436: x += 218; break;
    case 438: x += 219;
    case 440: x += 220;
    case 442: x += 221; break;
    case 444: x += 222;
    case 446: x += 223;
    case 448: x += 224; break;
    case 450: x += 225;
    case 452: x += 226;
    case 454: x += 227; break;
    case 456: x += 228;
    case 458: x += 229;
    case 460: x += 230; break;
    case 462: x += 231;
    case 464: x += 232;
    case 466: x += 233; break;
    case 468: x += 234;
    case 470: x += 235;
    case 472: x += 236; break;
    case 474: x += 237;
    case 476: x += 238;
    case 478: x += 239; break;
    case 480: x += 240;
    case 482: x += 241;
    case 484: x += 242; break;
    case 486: x += 243;
    case 488: x += 244;
    case 490: x += 245; break;
    case 492: x += 246;
    case 494: x += 247;
    case 496: x += 248; break;
    case 498: x += 249;
    case 500: x += 250;
    case 502: x += 251; break;
    case 504: x += 252;
    case 506: x += 253;
    case 508: x += 254; break;
    case 510: x += 255;
    case 512: x += 256;
    case 514: x += 257; break;
    case 516: x += 258;
    case 518: x += 259;
    case 520: x += 260; break;
    case 522: x += 261;
    case 524: x += 262;
    case 526: x += 263; break;
    case 528: x += 264;
    case 530: x += 265;
    case 532: x += 266; break;
    case 534: x += 267;
    case 536: x += 268;
    case 538: x += 269; break;
    case 540: x += 270;
    case 542: x += 271;
    case 544: x += 272; break;
    case 546: x += 273;
    case 548: x += 274;
    case 550: x += 275; break;
    case 552: x += 276;
    case 554: x += 277;
    case 556: x += 278; break;
    case 558: x += 279;
    case 560: x += 280;
    case 562: x += 281; break;
    case 564: x += 282;
    case 566: x += 283;
    case 568: x += 284; break;
    case 570: x += 285;
    case 572: x += 286;
    case 574: x += 287; break;
    case 576: x += 288;
    case 578: x += 289;
    case 580: x += 290; break;
    case 582: x += 291;
    case 584: x += 292;
    case 586: x += 293; break;
    case 588: x += 294;
    case 590: x += 295;
    case 592: x += 296; break;
    case 594: x += 297;
    case 596: x += 298;
    case 598: x += 299; break;
    default: x = -1;
    }
    return x;
}

int switch_shapes(void) {
    CHECK(fall(1) == 3 && fall(2) == 2 && fall(3) == 9 && fall(5) == 5 && fall(6) == 101 && fall(7) == 1 && fall(-3) == 9);
    CHECK(ranges(-10) == 1 && ranges(-2) == 0 && ranges('q') == 2 && ranges(-2147483647 - 1) == 3 && ranges(2147483647) == 4);
    CHECK(wide(-9223372036854775807ll - 1) == 1 && wide(1) == 0 && wide(0x100000001ll) == 2 && wide((1ll << 40) + 5) == 3);
    CHECK(huge(5) == 1 && huge(-7) == 2 && huge(150) == 3 && huge((__int128)5 << 64) == 4);
    return 0;
}

int switch_goto(void) {
    CHECK(duff("\1\1\1\1\1\1\1\1", 8) == 22 && duff("\1\1\1\1\1", 5) == 16 && duff("\1\1", 2) == 8);
    CHECK(steps(0) == 111 && steps(-4) == 114 && steps(54) == 0 && steps(50) == 111 && steps(9) == 0);
    CHECK(nested(0, 0) == 3111 && nested(0, 1) == 2100 && nested(0, 2) == 3108);
    return 0;
}

int switch_large(void) {
    /* The cases fall in threes: n, then the rest of its three. */
    for (int i = 0; i < 300; i++) {
        int want = i * 2;
        for (int k = i; ; k++) { want += k; if (k % 3 == 2) break; }
        CHECK(large(i * 2) == want);
        CHECK(large(i * 2 + 1) == -1);
    }
    return 0;
}
