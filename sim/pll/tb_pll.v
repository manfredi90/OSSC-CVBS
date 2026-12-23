// FPGA PLL with Altera's own simulation model (altera_mf.v, not included:
// from a Quartus installation): the reconfiguration chain of the firmware
// (ds_pll_make), then the phase steps of pll_trim.v at a fixed rate. Logs the
// output edges: direction and size of the steps, no lost / extra clock.
`timescale 1ps/1ps
module tb;
reg clk = 0;                    // 27MHz scanclk / inclk0
reg tvp = 0;                    // inclk1, same frequency
always #18518.5 clk = ~clk;
initial #5000 forever #18518.5 tvp = ~tvp;
integer N, M, C, FF, k, f, i;
reg areset = 1, clksw = 0, cfgupd = 0, scanena = 0, sdata = 0;
wire active, c0, locked, sdone, pstep, pud, pdone;
reg en = 0;
reg [14:0] ff = 0;
reg [143:0] chain; integer pos;
pll_trim trim (.clk(clk), .en(en), .ff(ff), .err(10'sd0), .phasestep(pstep), .phaseupdown(pud));
pll_2x dut (.areset(areset), .clkswitch(clksw), .configupdate(cfgupd), .inclk0(clk), .inclk1(tvp),
    .phasecounterselect(3'b000), .phasestep(pstep), .phaseupdown(pud), .phasedone(pdone),
    .scanclk(clk), .scanclkena(scanena), .scandata(sdata), .activeclock(active), .c0(c0), .locked(locked), .scandataout(), .scandone(sdone));
task put(input [31:0] v, input integer n); integer j; for (j = n-1; j >= 0; j = j-1) begin chain[pos] = v[j]; pos = pos + 1; end endtask
task cnt(input integer c); if (c <= 1) begin put(1,1); put(0,17); end else begin put(0,1); put((c+1)/2,8); put(c&1,1); put(c/2,8); end endtask
integer nst = 0, minhi = 1000, minlo = 1000, hi = 0, lo = 0, ndone = 0;
always @(posedge clk) begin
    if (pstep) begin if (hi == 0 && nst > 1 && lo < minlo) minlo = lo; hi = hi + 1; lo = 0; end
    else begin if (hi != 0) begin if (hi < minhi) minhi = hi; end hi = 0; lo = lo + 1; end
end
always @(posedge pstep) nst = nst + 1;
always @(posedge pdone) ndone = ndone + 1;
integer edges = 0; time t0, tl; reg log = 0; integer pmin = 1000000, pmax = 0;
always @(posedge c0) if (log) begin
    if (edges == 0) t0 = $time; else begin if ($time - tl < pmin) pmin = $time - tl; if ($time - tl > pmax) pmax = $time - tl; end
    tl = $time; edges = edges + 1;
end
real per, per0;
task meas(input integer us); begin
    edges = 0; pmin = 1000000; pmax = 0; nst = 0; log = 1; #(us * 1000000); log = 0; per = (tl - t0) * 1.0 / (edges - 1); end endtask
initial begin
    if (!$value$plusargs("N=%d", N)) N = 3;
    if (!$value$plusargs("M=%d", M)) M = 100;
    if (!$value$plusargs("C=%d", C)) C = 10;
    if (!$value$plusargs("FF=%d", FF)) FF = 4000;
    #200000 areset = 0; #20000000;
    pos = 0; put(32'h01001, 18); cnt(N); cnt(M); cnt(C); for (k = 0; k < 4; k = k + 1) cnt(1);
    @(negedge clk) scanena = 1;
    for (k = 143; k >= 0; k = k - 1) begin sdata = chain[k]; @(negedge clk); end
    scanena = 0; @(negedge clk); cfgupd = 1; @(negedge clk); cfgupd = 0;
    // (the model needs a few output clocks to load C0 before the reset)
    wait (sdone); #2000000 areset = 1; #100000 areset = 0;
    #60000000;
    meas(100); per0 = per;
    $display("N %0d M %0d C %0d: locked %b, period %.2f ps (expected %.2f), min %0d max %0d", N, M, C, locked, per, 37037.0*N*C/M, pmin, pmax);
    ff = FF; en = 1; #2000000; meas(200);
    $display("  FF %0d: %0d steps, phasestep high >= %0d low >= %0d clocks; frequency %+.1f ppm (expected %+.1f), period min %0d max %0d (VCO/8 = %.1f ps)", FF, nst, minhi, minlo,
        (per0/per - 1.0)*1e6, (FF/65536.0)*(37037.0*N/M/8)/37037.0*1e6, pmin, pmax, 37037.0*N/M/8);
    ff = -FF; #2000000; meas(200);
    $display("  FF %0d: frequency %+.1f ppm, period min %0d max %0d", -FF, (per0/per - 1.0)*1e6, pmin, pmax);
    $finish;
end
endmodule
