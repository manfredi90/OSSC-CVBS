// Simulation cases with the firmware's own clock code (cvx_clock.c): prints
// one line per source and output: name | tb plusargs | Y_RPT | output h_total
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../../software/sys_controller/inc/cvx_clock.h"
static const struct { const char *n; double lp; int lines, ilace, pal, sh; } S[] = {
 {"SNES", 27e6*1364/21477272.7, 262, 0, 0, 0}, {"NES", 27e6*1364/21477272.7*(341*262-0.5)/(341*262), 262, 0, 0, 3},
 {"MegaDrive", 27e6*3420/53693175, 262, 0, 0, 0}, {"PCE263", 1716.0, 263, 0, 0, 0}, {"PS1", 27e6*3413/53693175, 263, 0, 0, 0},
 {"1716.5", 1716.5, 262, 0, 0, 0}, {"1717.0", 1717.0, 262, 0, 0, 0}, {"Wii480i", 1716, 525, 1, 0, 0}, {"480i1716.5", 1716.499, 525, 1, 0, 0},
 {"PAL576i", 1728, 625, 1, 1, 0}, {"576i1728.5", 1728.499, 625, 1, 1, 0}, {"SNESPAL", 27e6*1364/21281370, 312, 0, 1, 0},
 {"MDPAL", 27e6*3420/53203424, 313, 0, 1, 0}, {"PS1PAL", 27e6*3406/53203424, 314, 0, 1, 0}, {"C64PAL", 27e6*504/7881984., 312, 0, 1, 0}};
static const struct { const char *n; int rpt, h, hp, n0, m0, c0; const char *a, *ap; } O[] = {
 // positions as get_pure_lm_mode() makes them from the 240p / 288p / 480i / 576i
 // presets (pillarbox: h x4/3, HBP includes the black side)
 {"15kHz", 0, 1716, 1728, 1,1,1, "+HACT=1440 +HSL=124 +HBP=114 +VSL=3 +VBP=15", "+HACT=1440 +HSL=126 +HBP=138 +VSL=3 +VBP=19"},
 {"15kPB", 0, 2288, 2304, 3,120,30, "+HACT=1440 +HSL=165 +HBP=392 +VSL=3 +VBP=15", "+HACT=1440 +HSL=168 +HBP=424 +VSL=3 +VBP=19"},
 {"2x", 1, 858, 864, 1,1,1, "+HACT=720 +HSL=62 +HBP=57 +IHSKIP=1 +IHACT=720 +VSL=6 +VBP=30", "+HACT=720 +HSL=63 +HBP=69 +IHSKIP=1 +IHACT=720 +VSL=6 +VBP=38"},
 {"2xPB", 1, 1144, 1152, 3,120,30, "+HACT=720 +HSL=83 +HBP=196 +IHSKIP=1 +IHACT=720 +VSL=6 +VBP=30", "+HACT=720 +HSL=84 +HBP=212 +IHSKIP=1 +IHACT=720 +VSL=6 +VBP=38"},
 {"3x", 2, 858, 864, 3,90,20, "+HACT=720 +HSL=62 +HBP=57 +IHSKIP=1 +IHACT=720 +VSL=9 +VBP=45", "+HACT=720 +HSL=63 +HBP=69 +IHSKIP=1 +IHACT=720 +VSL=9 +VBP=57"},
 {"3xPB", 2, 1144, 1152, 3,120,20, "+HACT=720 +HSL=83 +HBP=196 +IHSKIP=1 +IHACT=720 +VSL=9 +VBP=45", "+HACT=720 +HSL=84 +HBP=212 +IHSKIP=1 +IHACT=720 +VSL=9 +VBP=57"},
 {"4x", 3, 1430, 1440, 3,100,10, "+HACT=1280 +HSL=32 +HBP=80 +IHACT=1440 +XSTEP=32 +VSL=12 +VBP=60", "+HACT=1280 +HSL=32 +HBP=80 +IHACT=1440 +XSTEP=32 +VSL=12 +VBP=76"},
 {"4xPB", 3, 1430, 1440, 3,100,10, "+HACT=960 +HSL=32 +HBP=240 +IHACT=1440 +XSTEP=128 +VSL=12 +VBP=60", "+HACT=960 +HSL=32 +HBP=240 +IHACT=1440 +XSTEP=128 +VSL=12 +VBP=76"}};
int main() {
    for (int o = 0; o < 8; o++) for (unsigned i = 0; i < sizeof(S)/sizeof(S[0]); i++) {
        cvx_clock_t k; memset(&k, 0, sizeof k);
        int pal = S[i].pal, hs = (O[o].rpt == 1 || O[o].rpt == 2);
        k.fp = llround(S[i].lp*S[i].lines*64); k.lines = S[i].lines; k.rpt = O[o].rpt; k.h_pre = pal ? O[o].hp : O[o].h;
        k.n0 = O[o].n0; k.m0 = O[o].m0; k.c0 = O[o].c0;
        if (!cvx_solve(&k)) { printf("%s_%s||%d|0\n", O[o].n, S[i].n, k.rpt); continue; }
        printf("%s_%s|+FP=%u +LINES=%d +IPROG=%d +N=%d +M=%d +C=%d +FF=%d +HTOT=%d +ILACE=%d +YRPT=%d +VTOT=%d +VACT=%d +IVACT=%d +IVBP=%d +IHSL=%d +IHBP=%d +SHORT=%d %s|%d|%d\n",
            O[o].n, S[i].n, k.fp, k.lines, !S[i].ilace, k.n, k.m, k.c, (int)cvx_ff(cvx_rate(&k, k.fp)), k.h, S[i].ilace && (k.rpt % 2 == 0), k.rpt,
            (S[i].ilace && (k.rpt % 2)) ? k.lines*(k.rpt+1)/2 : k.lines*(k.rpt+1), (pal?288:240)*(k.rpt+1), pal?288:240, pal?19:15,
            (pal?126:124)/(hs?2:1), (pal?138:114)/(hs?2:1), S[i].sh, pal ? O[o].ap : O[o].a, k.rpt, k.h);
    }
}
