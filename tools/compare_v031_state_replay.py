import os, pathlib as P, ctypes as C, hashlib as H, csv, concurrent.futures as F
import argparse, tempfile, sys
parser=argparse.ArgumentParser(description="Compare exact framebuffer, PCM and state replay for private Lynx media across two builds")
parser.add_argument('--baseline-lib',required=True,type=P.Path);parser.add_argument('--candidate-lib',required=True,type=P.Path)
parser.add_argument('--rom-dir',required=True,type=P.Path);parser.add_argument('--bios',required=True,action='append',type=P.Path)
parser.add_argument('--output',required=True,type=P.Path);parser.add_argument('--workers',type=int,default=4)
args=parser.parse_args()
base=P.Path(tempfile.mkdtemp(prefix='cipherlynx-replay-'));roms=sorted(p.resolve() for p in args.rom_dir.iterdir() if p.is_file() and (p.read_bytes()[:4]==b'LYNX' or p.read_bytes()[6:10]==b'BS93'));bioses=[p.resolve() for p in args.bios];libs={'base':args.baseline_lib.resolve(),'new':args.candidate_lib.resolve()}

class API:
 def __init__(self,path):
  self.l=C.CDLL(str(path));V=C.c_void_p;S=C.c_size_t;I=C.c_int;U=C.c_uint;B=C.c_char_p
  for name,rest,args in [('create',V,[]),('destroy',None,[V]),('load_bios',I,[V,B,B,S]),('load_cartridge',I,[V,B,B,S]),('frame',I,[V]),('copy_framebuffer',I,[V,V,S]),('audio_stereo_available',S,[V]),('audio_stereo_read',S,[V,V,S]),('audio_available',S,[V]),('audio_read',S,[V,V,S]),('state_size',S,[V]),('save_state',S,[V,V,S]),('load_state',I,[V,V,S,B,S]),('set_button',None,[V,U,I])]:
   f=getattr(self.l,'cl_machine_'+name);f.restype=rest;f.argtypes=args;setattr(self,name,f)
 def snapshot(self,m):
  size=self.state_size(m);assert size;buf=C.create_string_buffer(size);assert self.save_state(m,buf,size)==size;return buf.raw
 def framehash(self,m,frames):
  pixels=(C.c_uint32*(160*102))();audio=(C.c_int16*8192)();mono=(C.c_int16*4096)();hs=H.sha256();ha=H.sha256()
  for i in range(frames):
   self.set_button(m,4,int(i%5==1));assert self.frame(m)==3;assert self.copy_framebuffer(m,pixels,len(pixels))==0;hs.update(bytes(pixels))
   while self.audio_stereo_available(m):
    n=self.audio_stereo_read(m,audio,len(audio)//2);assert n;ha.update(C.string_at(audio,n*4))
   while self.audio_available(m):assert self.audio_read(m,mono,len(mono))
  return hs.hexdigest(),ha.hexdigest()
 def run(self,rom,bios):
  m=self.create();assert m;err=C.create_string_buffer(1024)
  try:
   assert self.load_bios(m,os.fsencode(bios),err,len(err))==0,err.value
   assert self.load_cartridge(m,os.fsencode(rom),err,len(err))==0,err.value
   f,a=self.framehash(m,15);st=self.snapshot(m);r1=self.framehash(m,1);state1=self.snapshot(m);assert self.load_state(m,st,len(st),err,len(err))==0,err.value;r2=self.framehash(m,1);state2=self.snapshot(m)
   return (f,a,H.sha256(st).hexdigest(),r1==r2 and state1==state2,H.sha256(state1).hexdigest())
  finally:self.destroy(m)
def run(job):
 i,rom,bios=job;out=[]
 for lab in ('base','new'):
  os.environ['XDG_DATA_HOME']=str(base/'replay'/str(i)/lab)
  try:out.append(API(libs[lab]).run(rom,bios))
  except Exception as e:out.append(('ERROR',repr(e)))
 return [rom.name,H.sha256(rom.read_bytes()).hexdigest(),H.sha256(bios.read_bytes()).hexdigest(),'MATCH' if out[0]==out[1] and len(out[0])==5 and out[0][3] else 'ERROR_OR_DIFFERENCE',repr(out[0]),repr(out[1])]
if not roms:parser.error('no runnable media found')
failed=False
with args.output.open('x') as f,F.ProcessPoolExecutor(max_workers=args.workers) as e:
 w=csv.writer(f);w.writerow(['rom','rom_sha256','bios_sha256','result','baseline_frame_pcm_state_replay','upgrade_frame_pcm_state_replay']);f.flush()
 for row in e.map(run,[(i,r,b) for i,(r,b) in enumerate((r,b) for r in roms for b in bioses)]):
  w.writerow(row);f.flush();failed |= row[3]!='MATCH'

import shutil
shutil.rmtree(base)

sys.exit(1 if failed else 0)
