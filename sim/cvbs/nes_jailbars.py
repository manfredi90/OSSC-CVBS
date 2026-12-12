# NES / Famicom jailbars (GitHub issue #2): square wave chroma (--square),
# 227.33 cycles per line, 3-line notch; luma of the decoder output decimated
# 1:2 as the Line2x / Line3x line buffer; amplitude of the 13.5 - 3 fsc =
# 2.76MHz alias on the colour bars, without / with the anti-alias low-pass
import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cvbs_sim as cs
def measure(aa, extra=[]):
    os.environ['IVFLAGS'] = '-DAA' if aa else ''
    import subprocess, json
    sys.argv = ['cvbs_sim.py', '--std', 'ntsc', '--square', '--fh', str(3579545.45/227.3333), '--tri', '1', '--lines', '60', '--bw-mhz', '9', '--noise', '0'] + extra
    ap = cs.argparse.ArgumentParser()
    # copy of main()'s argument parsing: exec main up to parse_args
    src = open(cs.__file__).read()
    start = src.index('    ap = argparse.ArgumentParser()'); end = src.index('    args = ap.parse_args()')
    ns = {'argparse': cs.argparse, 'FSC': cs.FSC}
    exec('def _mk():\n' + src[start:end] + '    return ap\n', vars(cs), ns)
    args = ns['_mk']().parse_args(sys.argv[1:])
    R, G, B, starts, st, N, pal = cs.run(args)
    Y = 0.299*R + 0.587*G + 0.114*B
    res = []
    for ln in range(40, 50):
        s = starts[ln]
        fs_us = N / 63.556
        act0, act1 = 9.4, 63.556 - 1.5
        amps = []
        for bi in [2, 3, 4, 5, 6]:      # cyan, green, magenta, red, blue
            c = act0 + (bi + 0.5) * (act1 - act0) / 8
            a = s + int((c - 2.5) * fs_us); b = s + int((c + 2.5) * fs_us)
            for ph in (0, 1):            # both sample phases of the 1:2 line buffer
                y = Y[a + ph:b:2]; y = y - y.mean()
                n = len(y); t = np.arange(n) * 2 / 27e6
                z = np.abs(np.sum(y * np.exp(-2j*np.pi*2.76e6*t))) * 2 / n
                amps.append(z)
        res.append(max(amps))
    return np.mean(res), np.max(res)
for aa in (0, 1):
    for nm, extra in (('xtal', ['--xtal']), ('line-locked', [])):
        m, mx = measure(aa, extra)
        print(f"aa={aa} {nm:11s}: 2.76MHz alias in the luma (Line2x/3x 1:2), on the colour bars: mean {m:5.2f}  max {mx:5.2f} (8-bit levels)")
