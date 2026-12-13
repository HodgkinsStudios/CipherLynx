import concurrent.futures as cf, pathlib as p, hashlib as h, subprocess as sp, os, csv, tempfile
import argparse, shutil, sys
parser=__import__('argparse').ArgumentParser(description='Compare two-second startup metrics and frame hash for private Lynx ROMs')
parser.add_argument('--baseline-probe',required=True,type=p.Path);parser.add_argument('--candidate-probe',required=True,type=p.Path);parser.add_argument('--rom-dir',required=True,type=p.Path);parser.add_argument('--bios',required=True,type=p.Path);parser.add_argument('--output',required=True,type=p.Path);parser.add_argument('--workers',type=int,default=4);parser.add_argument('--only-lnx',action='store_true');parser.add_argument('--ticks',type=int,default=32000000,help='master ticks (16 MHz)');args=parser.parse_args()
if args.ticks<=0 or args.workers<=0:parser.error('ticks and workers must be positive')
base=p.Path(tempfile.mkdtemp(prefix='cipherlynx-matrix-'));roms=sorted(r.resolve() for r in args.rom_dir.iterdir() if r.is_file() and (not args.only_lnx or r.read_bytes()[:4]==b'LYNX'));ticks=str(args.ticks);probes={'base':args.baseline_probe.resolve(),'new':args.candidate_probe.resolve()}

def run(job):
 i,rom=job; out=[]; fmt=rom.read_bytes()[:10]; bios=str(args.bios.resolve()) if fmt[:4]==b'LYNX' else '-'
 for label in ('base','new'):
  root=base/'runs'/str(i)/label;root.mkdir(parents=True,exist_ok=True);env=dict(os.environ,XDG_DATA_HOME=str(root/'data'));prefix=root/'capture'
  try:
   r=sp.run([str(probes[label]),bios,str(rom),ticks,str(prefix),'--capture-ticks',ticks,'--audio-stats'],capture_output=True,text=True,timeout=100,env=env)
   frame=p.Path(f'{prefix}_{ticks}.ppm');out.append((r.returncode,r.stdout.strip(),r.stderr.strip(),h.sha256(frame.read_bytes()).hexdigest() if frame.exists() else ''))
  except Exception as e:out.append((-1,'',str(e),''))
 result='MATCH' if out[0]==out[1] and out[0][0]==0 else 'MATCH_ERROR' if out[0]==out[1] else 'DIFFERENT'
 return [rom.name,h.sha256(rom.read_bytes()).hexdigest(),bios!='-',result,*out[0],*out[1]]
if not roms:parser.error('no input images found')
failed=False
with args.output.open('x') as f,cf.ThreadPoolExecutor(max_workers=args.workers) as e:
 w=csv.writer(f);w.writerow(['rom','sha256','bios','comparison','baseline_exit','baseline_stats','baseline_error','baseline_frame_sha256','upgrade_exit','upgrade_stats','upgrade_error','upgrade_frame_sha256']);f.flush()
 for row in e.map(run,enumerate(roms)):
  w.writerow(row);f.flush();failed |= row[3]!='MATCH' and not (row[3]=='MATCH_ERROR' and (args.rom_dir/row[0]).stat().st_size==512 and row[4]==3)

shutil.rmtree(base)

sys.exit(1 if failed else 0)
