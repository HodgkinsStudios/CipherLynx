#!/usr/bin/env python3
"""Run bounded private Lynx probes; never copies firmware or cartridges."""
import argparse
import concurrent.futures
import csv
from pathlib import Path
import subprocess

FIELDS = ['steps','master_ticks','pc','stopped','frames','sprite_jobs','colors','fallback','cart_strobes','audio']

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--probe',type=Path,required=True)
    p.add_argument('--bios',required=True,help='Firmware path, or - for direct BS93 boot')
    p.add_argument('--rom-dir',type=Path,required=True)
    p.add_argument('--output-dir',type=Path,required=True)
    p.add_argument('--seconds',type=int,default=5)
    p.add_argument('--workers',type=int,default=4)
    p.add_argument('--timeout',type=int,default=180)
    p.add_argument('--experimental-lcd-contention',action='store_true')
    p.add_argument('--input-plan',type=Path,help='Sorted time_ms,button,0-or-1 events; # comments allowed')
    a=p.parse_args()
    if min(a.seconds,a.workers,a.timeout)<1: p.error('duration, workers and timeout must be positive')
    a.output_dir.mkdir(parents=True,exist_ok=True)
    # Select only recognized LNX/BS93 headers, not BIOS or unknown raw dumps.
    files=[]
    for path in sorted(a.rom_dir.iterdir()):
        if path.is_file():
            with path.open('rb') as f: h=f.read(10)
            if h[:4]==b'LYNX' or h[6:10]==b'BS93': files.append(path)
    def probe(pair):
        i,path=pair
        try:
            r=subprocess.run([str(a.probe.resolve()),'-' if a.bios=='-' else str(Path(a.bios).resolve()),str(path.resolve()),str(a.seconds*16000000),str(a.output_dir/f'{i:03}.ppm')]+(['--experimental-lcd-contention'] if a.experimental_lcd_contention else [])+(['--input-plan',str(a.input_plan.resolve())] if a.input_plan else []),capture_output=True,text=True,timeout=a.timeout)
            values=r.stdout.strip().split(',')
            if r.returncode or len(values)!=len(FIELDS): return [i,path.name,r.returncode or -1]+['']*len(FIELDS)+[r.stderr.strip() or r.stdout.strip()]
            return [i,path.name,0]+values+['']
        except (subprocess.TimeoutExpired,OSError) as e: return [i,path.name,-1]+['']*len(FIELDS)+[str(e)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.workers) as pool, (a.output_dir/'matrix.csv').open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['index','file','returncode']+FIELDS+['error'])
        for row in pool.map(probe,enumerate(files)): w.writerow(row);f.flush()
    print(f'Probed {len(files)} recognized files. Results: {a.output_dir / "matrix.csv"}')

if __name__=='__main__': main()
