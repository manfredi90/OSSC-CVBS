#!/usr/bin/env python3
"""Runs the cases of cases.c (or those matching argv[1]) and checks each one:
- one resync at most (at the start), all output lines and all output fields of
  the same length, vsync at a line start (480i / 576i at 15kHz: line start and
  half a line in alternate fields);
- every output picture line shows one whole input line, in order;
- the lag of the output at the input frame starts (after the lock).
Extra tb plusargs: argv[2:]"""
import sys, os, re, subprocess, bisect, tempfile, concurrent.futures as cf
here = os.path.dirname(os.path.abspath(__file__))
def run(line, extra, skip=4):
    name, args, rpt, htot = line.strip().split('|'); htot = int(htot)
    if not args: return name, False, 'NO CLOCK'
    d = tempfile.mkdtemp()
    subprocess.run([here+'/obj_dir/tblb'] + args.split() + extra, cwd=d, stdout=subprocess.DEVNULL, check=True)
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
    ok = len(R) <= 1 and ll == [htot] and len(fl) == 1 and pok and bad == 0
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
