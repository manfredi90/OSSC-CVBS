// CVBS firmware 1.2.1: output clock of the 27MHz crystal modes.
//
// One rule for every source and output: the FPGA PLL always at the nominal
// clock of the output (27 / 40.5 / 90MHz...), every output line the same whole
// number of clocks, the nearest to the source line, every output frame the
// same number of lines. The rest, half a clock per line at most (< 600ppm),
// is made up by the output clock itself, with phase steps of the PLL output
// (rtl/pll_trim.v). The PLL is not reconfigured when the source changes.
//
// 0.46-1.2 had no trim: the PLL ratio alone had to be within ~70ppm of the
// source, so that both the clock (up to 1%) and the line length (up to 2%)
// were off the standard ones, even with a source at exactly the standard
// timings, and the rest was made up by shorter back porch lines.
#include "cvx_clock.h"

uint32_t cvx_fp_from(uint64_t pcnt_sum, uint32_t n, int progressive) {
    // pcnt_field is per field
    return (uint32_t)(((pcnt_sum << (progressive ? 6 : 7)) + n/2) / n);
}

int32_t cvx_rate(const cvx_clock_t *k, uint32_t fp) {
    // offset of the output frame period without trim (t / m) from the source
    // one, over the offset of one step per clock: 1/8 of a VCO period
    // (27MHz x m/n) per 27MHz clock
    int64_t t = (int64_t)(k->rpt+1)*k->h*k->lines*64*k->n*k->c;     // < 2^38
    int64_t num = (t - (int64_t)fp*k->m) * 524288;
    int64_t den = (int64_t)fp*k->n;
    return (int32_t)((num + ((num < 0) ? -den : den)/2) / den);
}

int32_t cvx_ff(int32_t rate) {
    // pll_trim.v adds 4 per clock of lag: with the offset lowered by
    // 4 * CVX_LATE the output settles CVX_LATE clocks after the input
    return rate - 4*CVX_LATE;
}

int cvx_solve(cvx_clock_t *k) {
    uint64_t d = (uint64_t)(k->rpt+1)*k->lines*64*k->n0*k->c0;
    int32_t r;

    // nearest line length at the nominal clock, within 2% of the preset
    k->h = (uint16_t)(((uint64_t)k->fp*k->m0 + d/2) / d);
    if (((uint32_t)k->h*50 < (uint32_t)k->h_pre*49) || ((uint32_t)k->h*50 > (uint32_t)k->h_pre*51))
        return 0;

    // PLL settings of the nominal clock with the highest phase comparator
    // frequency, then the lowest VCO one (longer steps: more range); limits
    // of the 0.46 solver (VCO 650-1250MHz, M <= 200, N <= 5)
    for (k->n = 1; k->n <= 5; k->n++) {
        for (k->m = (uint16_t)((650UL*k->n + 26)/27); (k->m <= 200) && (27UL*k->m <= 1250UL*k->n); k->m++) {
            uint32_t a = (uint32_t)k->m*k->n0*k->c0, b = (uint32_t)k->n*k->m0;
            if (a % b)
                continue;
            k->c = (uint16_t)(a / b);
            if ((k->c < 2) || (k->c > 510))
                continue;
            r = cvx_rate(k, k->fp);
            if ((r <= CVX_RATE_SOLVE) && (r >= -CVX_RATE_SOLVE))
                return 1;
        }
    }
    return 0;
}
