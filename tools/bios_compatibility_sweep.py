#!/usr/bin/env python3
"""Bounded multi-BIOS Lynx sweep; no game/firmware bytes copied to reports."""
import argparse
import concurrent.futures
import csv
import hashlib
import os
from pathlib import Path
import subprocess

MASTER_HZ = 16_000_000
FIELDS = ['requested_ticks', 'steps', 'master_ticks', 'pc', 'stopped', 'frames',
          'sprite_jobs', 'colors', 'fallback', 'cart_strobes', 'audio',
          'pcm_samples', 'pcm_nonzero', 'pcm_peak', 'pcm_abs_sum']

def image_format(path):
    with path.open('rb') as f:
        head = f.read(10)
    if head[:4] == b'LYNX':
        return 'LNX'
    if head[6:10] == b'BS93':
        return 'BS93'
    return None

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--bios', action='append', default=[], metavar='LABEL=PATH',
                        help='Repeat for each BIOS dump. A fresh no-BIOS run is always included.')
    parser.add_argument('--rom-dir', type=Path, required=True)
    parser.add_argument('--output-dir', type=Path, required=True)
    parser.add_argument('--capture-ticks', default='32000000,80000000,160000000,320000000',
                        help='Strictly increasing master-clock capture ticks, last is run budget')
    parser.add_argument('--workers', type=int, default=4)
    parser.add_argument('--timeout', type=int, default=180)
    parser.add_argument('--input-plan', type=Path)
    parser.add_argument('--include', action='append', default=[], help='Optional case-insensitive filename substring (repeatable)')
    args = parser.parse_args()
    try:
        ticks = [int(t) for t in args.capture_ticks.split(',')]
    except ValueError:
        parser.error('capture ticks must be integers')
    if not ticks or len(ticks) > 1000 or ticks[0] < 1 or any(a >= b for a,b in zip(ticks,ticks[1:])) or ticks[-1] > (1<<64)-1:
        parser.error('capture ticks must be positive, unique, increasing uint64 values')
    if min(args.workers,args.timeout) < 1:
        parser.error('workers and timeout must be positive')
    modes = {}
    for spec in args.bios:
        label, sep, raw = spec.partition('=')
        if not sep or not raw or not label or label == 'none' or label in modes or not all(c.isascii() and (c.isalnum() or c in '_-') for c in label):
            parser.error('unique safe BIOS labels (other than none) must use LABEL=PATH')
        path = Path(raw).resolve()
        if not path.is_file() or path.stat().st_size != 512:
            parser.error(f'{label}: BIOS must be an existing 512-byte file')
        modes[label] = str(path)
    modes['none'] = '-'
    files = []
    for path in sorted(args.rom_dir.iterdir()):
        if path.is_file():
            kind = image_format(path)
            if kind and (not args.include or any(x.casefold() in path.name.casefold() for x in args.include)):
                files.append((path.resolve(), kind, hashlib.sha256(path.read_bytes()).hexdigest()))
    # Refuse output collisions rather than overwriting previous evidence.
    args.output_dir.mkdir(parents=True,exist_ok=True)
    out = args.output_dir.resolve()
    if (out/'matrix.csv').exists():
        parser.error('output directory already contains matrix.csv; select a fresh directory')
    def run(task):
        i,path,kind,digest,label,bios = task
        prefix = out/f'{i:03}_{label}'
        env = os.environ.copy()
        # Isolate EEPROM saves from other ROMs, BIOS modes and user state.
        env['XDG_DATA_HOME'] = str(out/'isolated'/prefix.name)
        base = [i,path.name,kind,digest,label]
        cmd = [str(args.probe.resolve()),bios,str(path),str(ticks[-1]),str(prefix),
               '--capture-ticks',','.join(map(str,ticks)),'--audio-stats']
        if args.input_plan:
            cmd += ['--input-plan',str(args.input_plan.resolve())]
        try:
            result = subprocess.run(cmd,capture_output=True,text=True,timeout=args.timeout,env=env)
            if result.returncode:
                expected = (label == 'none' and kind == 'LNX' and result.returncode == 3 and
                            'Load the 512-byte Atari Lynx BIOS first' in result.stderr)
                status = 'expected_bios_required' if expected else 'error'
                return [base+[status,result.returncode]+['']*len(FIELDS)+['',result.stderr.strip()]]
            lines = [x.split(',') for x in result.stdout.strip().splitlines()]
            if len(lines) != len(ticks) or any(len(row)!=len(FIELDS) or int(row[0])!=t for row,t in zip(lines,ticks)):
                raise ValueError('malformed probe capture output')
            rows = []
            for vals,t in zip(lines,ticks):
                frame = Path(f'{prefix}_{t}.ppm')
                digest = hashlib.sha256(frame.read_bytes()).hexdigest()
                status = 'stopped' if vals[4] != '0' else 'fallback' if vals[8] != '0' else 'completed' if int(vals[2]) >= t else 'short_run'
                rows.append(base+[status,0]+vals+[digest,''])
            return rows
        except (subprocess.TimeoutExpired,OSError,ValueError) as exc:
            return [base+['error',-1]+['']*len(FIELDS)+['',str(exc)]]
    jobs = [(i,path,kind,digest,label,bios) for i,(path,kind,digest) in enumerate(files) for label,bios in modes.items()]
    with (out/'matrix.csv').open('x',newline='') as f, concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool:
        writer = csv.writer(f)
        writer.writerow(['index','name','format','rom_sha256','bios_mode','status','returncode']+FIELDS+['frame_sha256','error'])
        for rows in pool.map(run,jobs):
            writer.writerows(rows);f.flush()
    print(f'{len(files)} recognized images, {len(jobs)} fresh machine runs; {out / "matrix.csv"}')

if __name__ == '__main__':
    main()
