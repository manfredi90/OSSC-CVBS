Scanconverter output timing and frame lock simulation
=====================================================

`tb_lb.v`: `rtl/scanconverter.v` with a behavioral line buffer (`stubs.v`: 2
lines of 2048, as the hardware's layout 0) and the output clock of the FPGA
PLL moved by the phase steps of `rtl/pll_trim.v`, closed loop. Input lines
tagged with their field / line number (frontend timing: frame change at the
start of input line 1, field B 263 lines later); output HSYNC / VSYNC edges,
resyncs and lags are logged to `sc_out.txt`, the picture line reads to
`lb_out.txt`, the read position at every pixel of one line to `x_out.txt`.

`cases.c`: 15 sources x 8 outputs (15kHz, Line2x - 4x, with and without
pillarbox), line length, PLL settings and trim from the firmware's own
`cvx_clock.c`. `runall.py` runs them and checks: one resync (the first lock),
all lines and fields of the same length, vsync position (field parity of 480i
/ 576i), every output line one whole input line in order (`anlb.py`), lag.

    python3 mkcopy.py      # copy of the RTL for the simulator (SV array initializers removed)
    verilator --binary --timing -O3 -CFLAGS "-O3" -Wno-fatal -Wno-lint -Wno-style --top-module tb \
        -I../../rtl tb_lb.v sc_sim.v stubs.v ../../rtl/pll_trim.v -o tblb
    gcc -O2 -I ../../software/sys_controller/inc -o cases cases.c ../../software/sys_controller/src/cvx_clock.c -lm
    python3 runall.py                          # all the cases
    python3 runall.py "^2x_" +JIT=12           # Line2x, noisy input frame starts (+-12 clocks)
    python3 runall.py SNES drift=60            # source clock moves by 60ppm, the firmware follows
    python3 runall.py SNES drift=60,nofollow   # the same with the CPU busy: FPGA loop alone
    python3 runall.py Wii jump=100000          # source frame moves: one resync, then locked
    python3 runall.py . locked                 # line-locked sample clock

`../pll/tb_pll.v`: PLL reconfiguration chain and phase steps with Altera's
simulation model (`altera_mf.v` of a Quartus installation, not included).
