import os,time,subprocess as sp,pathlib as P,sys,tempfile,argparse,atexit
parser=argparse.ArgumentParser(description="Xvfb desktop smoke test using generated BS93 and BIOS fixture")
parser.add_argument("--baseline",required=True,type=P.Path);parser.add_argument("--candidate",required=True,type=P.Path);args=parser.parse_args()
args.baseline=args.baseline.resolve();args.candidate=args.candidate.resolve()
processes=[]
@atexit.register
def stop_processes():
 for proc in processes:
  if proc.poll() is None:proc.terminate();proc.wait(timeout=5)
from Xlib import X,XK,display
from Xlib.ext import xtest
D=display.Display(os.environ['DISPLAY']); R=D.screen().root
tmp=tempfile.TemporaryDirectory(prefix='cipherlynx-gui-');root=P.Path(tmp.name);rom=root/'synthetic.bll';rom.write_bytes(bytes([0x80,8,0x20,0,0,5])+b'BS93'+bytes([0xee,0x40,0,0x80,0xfb]));data=root/'data';env=dict(os.environ,SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',XDG_DATA_HOME=str(data),HOME=str(root/'home'))
appdata=data/'HodgkinsStudios/CipherLynx';config=appdata/'config/desktop.ini'
def children():
 return R.query_tree().children
def find(prefix):
 for win in children():
  try:
   if (win.get_wm_name() or '').startswith(prefix) and win.get_attributes().map_state==X.IsViewable:return win
  except Exception:pass
 return None
def wait_window(prefix,timeout=5):
 end=time.monotonic()+timeout
 while time.monotonic()<end:
  w=find(prefix)
  if w:return w
  time.sleep(.05)
 raise RuntimeError('window not found: '+prefix+' names='+str([(w.id,w.get_wm_name()) for w in children()]))
def focus(w):
 w.set_input_focus(X.RevertToParent,X.CurrentTime);D.sync();time.sleep(.15)
def key(k,ctrl=False,duration=.16):
 c=D.keysym_to_keycode(XK.string_to_keysym(k));assert c,k
 if ctrl:xtest.fake_input(D,X.KeyPress,D.keysym_to_keycode(XK.string_to_keysym('Control_L')))
 xtest.fake_input(D,X.KeyPress,c);D.sync();time.sleep(duration);xtest.fake_input(D,X.KeyRelease,c)
 if ctrl:xtest.fake_input(D,X.KeyRelease,D.keysym_to_keycode(XK.string_to_keysym('Control_L')))
 D.sync();time.sleep(.15)
def click(w,x,y):
 # translate actual window origin to root
 pos=w.query_tree();g=w.get_geometry();
 # Xvfb has no WM; top-level coordinates are root-relative.
 xtest.fake_input(D,X.MotionNotify,x=g.x+x,y=g.y+y);xtest.fake_input(D,X.ButtonPress,1);D.sync();time.sleep(.06);xtest.fake_input(D,X.ButtonRelease,1);D.sync();time.sleep(.15)
def menu(n,row=0,sub=None):
 key('F1',ctrl=True)
 for _ in range(n):key('Right')
 for _ in range(row):key('Down')
 key('Return')
 if sub is not None:
  for _ in range(sub):key('Down')
  key('Return')
def launch(binary):
 log=open(root/('baseline.log' if P.Path(binary)==args.baseline else 'candidate.log'),'w');p=sp.Popen([binary,str(rom)],env=env,stdout=log,stderr=sp.STDOUT);processes.append(p);w=wait_window('CipherLynx - synthetic' if P.Path(binary)==args.baseline else 'CipherLynx 0.3.1 - synthetic');focus(w);time.sleep(1.2);return p,w,log
def close(p,w,log):
 # send menu Quit; keyboard navigation only exists in upgraded binary; baseline window close via SDL_QUIT signal? use File menu pointer instead.
 menu(0,2);p.wait(timeout=5);log.close()
# Generate a v0.3.0 save state with the real old frontend.
p,w,log=launch(str(args.baseline));key('F5',duration=.65);time.sleep(.2);states=list((appdata/'SaveState').glob('*.state'));assert len(states)==1,states;print('PASS baseline GUI F5 creates state',flush=True)
# Quit via X11 WM_DELETE_WINDOW client message.
from Xlib.protocol import event
atom=D.intern_atom('WM_PROTOCOLS');delete=D.intern_atom('WM_DELETE_WINDOW');w.send_event(event.ClientMessage(window=w,client_type=atom,data=(32,[delete,X.CurrentTime,0,0,0])));D.sync();p.wait(timeout=5);log.close()
# Start upgrade with legacy desktop.ini and state.
p,w,log=launch(str(args.candidate));key('F8',duration=.65);time.sleep(.2);assert 'STATE LOADED' in (root/'candidate.log').read_text();print('PASS v0.3.0 state loaded by new GUI',flush=True)
# Select Settings -> Preferences, then Dark via keyboard.
menu(3);key('Down');key('Down');key('Down');key('Return');time.sleep(.2);assert 'desktop 2 1' in config.read_text(),config.read_text();print('PASS keyboard menu and dark appearance persistence',flush=True)
key('Down');key('Return');assert 'desktop 2 0' in config.read_text();print('PASS status-bar preference',flush=True);key('Escape')
# Preferences -> Input via tabs -> configure, remap A, save, return to preferences.
menu(3);key('Right');key('Right');key('Right');key('Down');key('Return');time.sleep(.2)
# A row index 4, geometry in window 1100x720.
click(w,560,183+4*26+10);key('C');click(w,650,662);assert 'bind 4 6 ' in config.read_text(),config.read_text();print('PASS mouse controller capture and save',flush=True);key('Escape');key('Escape')
# Native screenshot and capture hotkeys.
key('F9',duration=.65);key('F10',duration=.65);time.sleep(.5);key('F12',duration=.65);assert list((appdata/'Screenshots').glob('*.png'));assert list((appdata/'Videos').glob('*.avi'));print('PASS PNG and AVI capture hotkeys',flush=True)
# TAS start and stop through nested keyboard menu.
menu(4,1,0);time.sleep(.3);menu(4,1,1);assert list((appdata/'TAS').glob('*.tas'));print('PASS TAS nested menu and recording file',flush=True)
# Check fullscreen toggles without failure, return to windowed.
key('F11');time.sleep(.2);key('F11');assert 'FULLSCREEN FAILED' not in (root/'candidate.log').read_text();print('PASS fullscreen toggle commands (Xvfb)',flush=True)
# Native GTK chooser twice, cancel via Esc; app must remain responsive.
for i in range(2):
 key('o',ctrl=True);dlg=wait_window('Load Atari Lynx ROM');focus(dlg);key('Escape');time.sleep(.25);focus(w);assert p.poll() is None
print('PASS two successive GTK chooser cancellations',flush=True)
close(p,w,log);assert 'desktop 2 0' in config.read_text();print('PASS clean menu exit and persisted config',flush=True)

# launch final build
p,w,log=launch(str(args.candidate))
def text(t):
 for ch in t:
  sym={'/':'slash','-':'minus','_':'underscore','.':'period'}.get(ch,ch.lower());c=D.keysym_to_keycode(XK.string_to_keysym(sym));assert c,ch
  shift=ch=='_' or ch.isupper();sc=D.keysym_to_keycode(XK.string_to_keysym('Shift_L'))
  if shift:xtest.fake_input(D,X.KeyPress,sc)
  xtest.fake_input(D,X.KeyPress,c);xtest.fake_input(D,X.KeyRelease,c)
  if shift:xtest.fake_input(D,X.KeyRelease,sc)
 D.sync();time.sleep(.2)
def choose(title,path):
 dlg=wait_window(title);focus(dlg);key('l',ctrl=True);text(str(path));key('Return');time.sleep(.65);focus(w)
def assert_log(s):
 assert s in (root/'candidate.log').read_text(),(root/'candidate.log').read_text()
try:
 movie=next((appdata/'TAS').glob('*.tas'));menu(4,1,2);choose('View recorded inputs',movie);time.sleep(1);assert_log('TAS PLAYBACK');print('PASS native TAS file selection and playback',flush=True);time.sleep(.8)
 # ROM is paused at end of playback; menu reset returns to normal game.
 menu(1,1)
 # Rotation and screenshot dimensions.
 from PIL import Image
 for idx,wh in [(2,(102,160)),(3,(160,102)),(4,(102,160)),(1,(160,102))]:
  menu(2,3,idx);old=set((appdata/'Screenshots').glob('*.png'));key('F9',duration=.65);new=set((appdata/'Screenshots').glob('*.png'))-old;assert len(new)==1,new;assert Image.open(next(iter(new))).size==wh
 print('PASS four manual rotation modes and PNG dimensions',flush=True)
 menu(3,4,0);assert config.read_text().splitlines()[0].startswith('settings 1 ');menu(3,4,1);assert config.read_text().splitlines()[0].startswith('settings 2 ');print('PASS Lynx I and II model selection',flush=True)
 menu(4,2,0);click(w,150,151);text('0040');click(w,650,151);text('AB');click(w,500,200);cheat=next((appdata/'Cheats').glob('*.txt'));assert '0040 AB 1' in cheat.read_text(),cheat.read_text();print('PASS RAM cheat add and persistence',flush=True);key('Escape')
 fixture=root/"synthetic.img";fixture.write_bytes(bytes(512))
 menu(0,1);choose('Load Lynx BIOS',fixture);assert (appdata/'lynxboot.img').read_bytes()==fixture.read_bytes();print('PASS native BIOS chooser installs correct firmware bytes',flush=True)
 close(p,w,log);print('PASS clean exit',flush=True)
finally:
 if p.poll() is None:p.terminate();p.wait()

print("PASS complete virtual desktop smoke",flush=True)
