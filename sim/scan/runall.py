#!/usr/bin/env python3
"""Runs the cases of cases.c (or those matching argv[1]) and checks each one:
- one resync at most (at the start), all output lines and all output fields of
  the same length, vsync at a line start (480i / 576i at 15kHz: line start and
  half a line in alternate fields);
- every output picture line shows one whole input line, in order;
- the lag of the output at the input frame starts (after the lock).
argv[2:]: extra tb plusargs, drift=<ppm>[,nofollow], jump=<clocks>, locked"""
import sys, os, re, subprocess, bisect, tempfile, concurrent.futures as cf
here = os.path.dirname(os.path.abspath(__file__))
def run(line, extra, skip=4):
    name, args, rpt, htot = line.strip().split('|'); htot = int(htot)
    if not args: return name, False, 'NO CLOCK'
    a = dict(x[1:].split('=') for x in args.split())
    nres = 1
    for x in extra:
        if x.startswith('drift='):      # source period off by <ppm> from frame 30, the firmware follows 20 frames later
            ppm = float(x[6:].split(',')[0]); fol = not x.endswith(',nofollow')
            args += ' +EVF=30 +EVFP=%d' % round(int(a['FP'])*(1 + ppm*1e-6))
            if fol: args += ' +EVFF=%d' % round(int(a['FF']) - ppm*1e-6*8*int(a['M'])/int(a['N'])*65536)
        if x.startswith('jump='):       # the source frame moves by <n> clocks at frame 30
            args += ' +EVF=30 +EVPH=' + x[5:]; nres = 2; skip = 45 if '+IPROG=1' in args else 100
        if x == 'locked':               # line-locked sample clock: exact line length
            h0 = int(a['HTOT']); lp = {0: 1716, 1: 1728}['+IHBP=138' in args or '+IHBP=69' in args]
            r = int(a['YRPT'])+1; h = lp*int(a['M'])//(int(a['N'])*int(a['C'])*r)
            args = args.replace('+HTOT=%d' % h0, '+HTOT=%d' % h).replace('+FP='+a['FP'], '+FP=%d' % (lp*64*int(a['LINES']))) + ' +RA=0'
            htot = h
    extra = [x for x in extra if x.startswith('+')]
    d = tempfile.mkdtemp()
    subprocess.run([os.environ.get('TB', here+'/obj_dir/tblb')] + args.split() + extra, cwd=d, stdout=subprocess.DEVNULL, check=True)
    lb = subprocess.run(['python3', here+'/anlb.py', rpt, str(skip)], cwd=d, capture_output=True, text=True).stdout.strip().split('\n')[-1]
    H, V, R, E = [], [], [], []
    for l in open(d+'/sc_out.txt'):
        k, t = l.split()
        {'H': H, 'V': V, 'R': R, 'E': E}.get(k, []).append(int(t))
    subprocess.run(['rm', '-r', d])
    first = R[-1] if R else 0
    H = [h for h in H if h > first + 3*htot]; V = [v for v in V if v > first + 3*htot]
    ll = sorted(set(b-a for a, b in zip(H, H[1:]))); fl = sorted(set(b-a for a, b in zip(V, V[1:])))
    par = [1 if v - H[bisect.bisect_right(H, v)-1] > htot//4 else 0 for v in V[1:]]
    il = '+ILACE=1' in args
    pok = all(a != b for a, b in zip(par, par[1:])) if il else not any(par)
    e = E[len(E)//2:]
    bad = int(re.search(r'bad lines (\d+)', lb).group(1)) if 'bad lines' in lb else -1
    # (480i / 576i with an odd line length: half a line is not whole, +-1 clock)
    ok = bool(fl) and len(R) <= nres and ll == [htot] and fl[-1] - fl[0] <= (il and htot % 2) and pok and bad == 0
    return name, ok, 'resyncs %d, lines %s, fields %s, vsync %s, lag max %d, settled %d..%d | %s' % (len(R), ll, fl, 'ok' if pok else 'WRONG', max(E, key=abs), min(e), max(e), lb)
if __name__ == '__main__':
    pat = sys.argv[1] if len(sys.argv) > 1 else '.'
    extra = sys.argv[2:]
    if not any(a.startswith('+NF') for a in extra): extra.append('+NF=60')
    cs = [l for l in subprocess.run([here+'/cases'], capture_output=True, text=True).stdout.split('\n') if l and re.search(pat, l.split('|')[0])]
    nb = 0
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        for n, ok, s in ex.map(lambda l: run(l, extra), cs):
            nb += not ok
            print('%-4s %-16s %s' % ('ok' if ok else 'BAD', n, s), flush=True)
    print('%d cases, %d bad' % (len(cs), nb))
