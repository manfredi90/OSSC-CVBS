#ifndef CVX_CLOCK_H_
#define CVX_CLOCK_H_

#include <stdint.h>

// CVBS firmware 1.2.1: output clock of the 27MHz crystal modes (cvx_clock.c;
// no hardware access, also built on the PC by sim/scan)

// PLL phase step rate (rtl/pll_trim.v), steps per 27MHz clock x65536
#define CVX_RATE_MAX    9000    // register value (steps >= 5 clocks apart with the error term)
#define CVX_RATE_SOLVE  8600    // largest one at the setup
#define CVX_LATE        96      // output late by this many clocks (see cvx_ff)

typedef struct {
    uint32_t fp;        // source frame period, 27MHz clocks x64 (interlaced: both fields)
    uint16_t lines;     // source lines per frame
    uint8_t  rpt;       // output lines per source line - 1
    uint16_t h_pre;     // preset output line length
    uint16_t n0, m0, c0;    // nominal output clock: 27MHz x m0/(n0*c0)
    uint16_t h;         // result: output line length and PLL settings
    uint16_t n, m, c;
} cvx_clock_t;

// frame period from <n> field periods
uint32_t cvx_fp_from(uint64_t pcnt_sum, uint32_t n, int progressive);
// step rate needed with the line length and PLL set (positive: faster)
int32_t cvx_rate(const cvx_clock_t *k, uint32_t fp);
// line length and PLL settings for the source, 0 if none
int cvx_solve(cvx_clock_t *k);
// register value for a rate (keeps the output CVX_LATE clocks late)
int32_t cvx_ff(int32_t rate);

#endif
