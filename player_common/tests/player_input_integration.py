#!/usr/bin/env python3
"""Exercise real AVR input code against CUzeBox controller/keyboard models."""
import argparse,subprocess,shutil,tempfile
from pathlib import Path
parser=argparse.ArgumentParser();parser.add_argument('name');parser.add_argument('--project',type=Path,required=True);parser.add_argument('--harness',type=Path);parser.add_argument('--emulator-tree',type=Path);args=parser.parse_args()
name=args.name;project=args.project.resolve()
if not args.harness:
 assert args.emulator_tree,'Pass --harness or --emulator-tree'
 build=Path(tempfile.mkdtemp(prefix='player-input-harness-'))
 args.harness=build/'harness'
 source=Path(__file__).with_name('player_input_harness.c').resolve()
 makefile=build/'Makefile'
 makefile.write_text('include Makefile\n'+str(args.harness)+': '+str(source)+' main.c $(filter-out $(OBD)/main.o,$(OBJECTS))\n\t$(CC) -I. -o $@ $< $(filter-out $(OBD)/main.o,$(OBJECTS)) $(CFSPD) $(LINK)\n')
 with(build/'build.log').open('w')as out:subprocess.run(['make','-C',str(args.emulator_tree.resolve()),'-f',str(makefile),str(args.harness)],stdout=out,stderr=subprocess.STDOUT,check=True)
syms={}
for line in subprocess.check_output(['avr-nm',str(project/'default'/(name+'.elf'))],text=True).splitlines():
 p=line.split()
 if len(p)==3:syms[p[2].split('.lto_priv.')[0]]=int(p[0],16)&65535
folder=Path(tempfile.mkdtemp(prefix=name.lower()+'-keyboard-native-'));shutil.copy2(project/'default'/(name+'.uze'),folder/(name.upper()+'.UZE'))
proc=subprocess.Popen([str(args.harness.resolve()),str(folder/(name.upper()+'.UZE'))],cwd=folder,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=(folder/'emulator.log').open('w'),text=True,bufsize=1)
def cmd(s):
 proc.stdin.write(s+'\n');proc.stdin.flush()
 while True:
  line=proc.stdout.readline()
  if not line:raise RuntimeError('emulator stopped '+str(proc.wait(timeout=3))+' '+str(folder))
  if line.startswith('@'):return line[1:].strip()
  with(folder/'stdout.log').open('a')as out:out.write(line)
def read(s,n=1):return list(map(int,cmd('read '+str(syms.get(s,s))+' '+str(n)).split()))
def write(s,v):cmd('write '+str(syms.get(s,s))+' '+str(v))
def position(x,y):write('sprites',x);write(syms['sprites']+1,y)
def key(*scans):
 for code in scans:cmd('key '+format(code,'x'))
 cmd('frames '+str(len(scans)+4))
def mouse(port,buttons=0,dx=0,dy=0):
 def magnitude(v):return (128 if v<0 else 0)|abs(v)
 motion=magnitude(dx)|(magnitude(dy)<<8)
 # Virtual device packets carry bits in wire order, least-significant first.
 wire=int(f'{motion:016b}'[::-1],2)
 cmd(f'packet {port} {0x8000|buttons:x} {wire:x}')
try:
 cmd('frames 700');assert read('player_keyboard_present')==[1],('keyboard identification',folder)
 if name not in ['UzeSID','UzePOKEY']:assert read('play_state')[0]&3==3,('startup playback',folder)
 position(50,10);key(0xe0,0x74);assert read('sprites',2)==[58,10],('keyboard Right',read('sprites',2),folder)
 key(0xe0,0x72);assert read('sprites',2)==[58,18],('keyboard Down',folder)
 key(0xe0,0x75);assert read('sprites',2)==[58,10],('keyboard Up',folder)
 cmd('pad 0 80');cmd('frames 3');cmd('pad 0 0');cmd('frames 1');assert read('sprites')[0]==64,('joypad after keyboard',read('sprites',2),folder)
 # Repeated keyboard events must remain distinct even for adjacent make codes.
 key(0xe0,0x6b,0xe0,0x6b);assert read('sprites')[0]==48,('keyboard repeat',folder)
 # Joypad on P1 plus mouse on P2; identify hotplug before moving.
 cmd('device 1 2');mouse(1);cmd('frames 4');assert read('player_keyboard_present')==[0],('mouse mistaken for keyboard',folder)
 position(100,10);mouse(1,dx=7,dy=-5);cmd('frames 1');mouse(1)
 assert read('sprites',2)==[107,5],('P2 mouse signed motion',read('sprites',2),read('joypad2_status_lo',4),folder)
 position(248,0);mouse(1,buttons=0x200);cmd('frames 1');assert int.from_bytes(bytes(read('pad',2)),'little')==0x1000,('P2 left click aliases joypad X',folder)
 mouse(1,buttons=0x100);cmd('frames 1');assert int.from_bytes(bytes(read('pad',2)),'little')==0x2000,('P2 right click aliases joypad A',folder)
 mouse(1);position(100,10);cmd('pad 0 40');cmd('frames 2');cmd('pad 0 0');assert read('sprites')[0]==96,('simultaneous joypad and mouse',folder)
 # A controller on P2 must work and never synthesize keyboard shortcuts.
 cmd('device 1 1');cmd('packet 1 80 0');cmd('frames 3');cmd('packet 1 0 0');cmd('frames 1')
 assert read('sprites')[0]==102 and read('player_keyboard_present')==[0],('P2 joypad',read('sprites',2),folder)
 # Mouse on P1 plus keyboard on P2, including callbacks while mouse is read.
 cmd('device 0 2');mouse(0);cmd('device 1 3');cmd('frames 4');assert read('player_keyboard_present')==[1],('keyboard hotplug',folder)
 position(100,10);mouse(0,dx=-4,dy=3);cmd('frames 1');mouse(0)
 assert read('sprites',2)==[96,13],('P1 mouse signed motion with keyboard',read('sprites',2),folder)
 key(0xe0,0x74);assert read('sprites',2)==[104,13],('keyboard while P1 mouse connected',folder)
 position(248,0);mouse(0,buttons=0x200);cmd('frames 1');assert int.from_bytes(bytes(read('pad',2)),'little')==0x1000,('P1 mouse click',folder)
 mouse(0);position(2,2);mouse(0,dx=-127,dy=-127);cmd('frames 1');mouse(0);assert read('sprites',2)==[0,0],('negative pointer clamping',folder)
 # Clear raw movement before keyboard opens/closes the existing SD/cache UI.
 key(0x44);cmd('frames 180');assert read('render_lines_count')==[120],('keyboard Open',read('render_lines_count'),folder)
 key(0x76);cmd('frames 6');assert read('render_lines_count')[0]<=24,('keyboard Escape',read('render_lines_count'),folder)
 if name=='UzeSID':
  key(0x44);cmd('frames 90');position(48,36);key(0x5a);cmd('frames 120')
  assert read('play_state')[0]&2,('bundled SID playback',read('play_state'),folder)
  assert any(v!=128 for v in read('mix_buf',262)),('silent SID mixer',folder)
  before=read('ptime_sec')[0];cmd('frames 90');assert read('ptime_sec')[0]!=before,('SID timer',folder)
 cmd('q');print('PASS',name,'real keyboard wire protocol, arrows/repeat, joypads both ports, mouse motion/clicks both ports, keyboard+mouse, hotplug and clamping;',folder,flush=True)
finally:
 if proc.poll()is None:proc.terminate()
 proc.wait(timeout=5)
