import struct,hashlib,random,subprocess,sys,tempfile,shutil
from collections import Counter
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
if len(sys.argv) != 2:
    raise SystemExit("usage: python3 compare.py /path/to/libduel_eng.prx")
binary=Path(sys.argv[1]).read_bytes();assert hashlib.sha256(binary).hexdigest()=='6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
MASK=0xffffffff
CTX=0x201000;SP=0x208000;STOP=0xffffffff
FUNCTIONS={0x65ae0:272,0xa2e18:148,0xa3118:92,0xc45c8:40,0x780d8:144,0x7835c:32,0xeea04:32,0xeea44:32}
ENDPOINTS={0x654b0,0xcd700,0xa3174,0x48f78,0xca1ac,0x780d8,0xeb5a8}
def s(v):return v if v<0x80000000 else v-0x100000000
def original(case):
 base,off,response,coordinate,args,initial=case
 m={base+k:v for k,v in initial.items()};r=[0]*32;r[2]=0x12345678;r[4:12]=args;r[29]=base+SP;r[31]=STOP;trace=[]
 def rd(a,n):return sum(m.get((a+i)&MASK,0)<<(8*i) for i in range(n))
 def wr(a,n,v):
  for i in range(n):m[(a+i)&MASK]=(v>>(8*i))&255
 def step(w):
  op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;d=(w>>11)&31;sa=(w>>6)&31;fn=w&63;imm=w&65535;delta=imm if imm<32768 else imm-65536
  if op==0:
   if fn==0:r[d]=r[rt]<<sa
   elif fn==2:r[d]=r[rt]>>sa
   elif fn==3:r[d]=s(r[rt])>>sa
   elif fn==33:r[d]=r[rs]+r[rt]
   elif fn==35:r[d]=r[rs]-r[rt]
   elif fn==36:r[d]=r[rs]&r[rt]
   elif fn==37:r[d]=r[rs]|r[rt]
   else:raise ValueError(('special',hex(w)))
  elif op==9:r[rt]=r[rs]+delta
  elif op==10:r[rt]=int(s(r[rs])<delta)
  elif op==12:r[rt]=r[rs]&imm
  elif op==13:r[rt]=r[rs]|imm
  elif op==15:r[rt]=(imm<<16)+(base if off==0xa3118 else 0)
  elif op in (35,36,37):r[rt]=rd(r[rs]+delta,{35:4,36:1,37:2}[op])
  elif op in (40,41,43):wr(r[rs]+delta,{40:1,41:2,43:4}[op],r[rt])
  elif op==31 and fn==0:r[rt]=(r[rs]>>sa)&((1<<(d+1))-1)
  else:raise ValueError(('instruction',hex(w),hex(off)))
  r[:]=[v&MASK for v in r];r[0]=0
 def fetch(pc):
  assert off<=pc<off+FUNCTIONS[off],(hex(off),hex(pc))
  return struct.unpack_from('<I',binary,pc+0x60)[0]
 def endpoint(target):
  trace.extend([target]+r[4:8]);a0,a1,a2,a3=r[4:8]
  if target==0x654b0:trace.extend(rd(a0+i,1) for i in range(24));return response
  if target==0xa3174:wr(a2,4,coordinate);return response&1
  if target==0x48f78:return response&2
  if target==0xca1ac:return response&4
  if target in (0x780d8,0xcd700):return response
  if target==0xeb5a8:wr(a2+20,4,response);wr(a2+24,4,coordinate);return 0
  raise ValueError(hex(target))
 pc=off
 for _ in range(1000):
  if pc==STOP:break
  w=fetch(pc);op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;imm=w&65535;delta=imm if imm<32768 else imm-65536
  if op in (4,5,20,21,1):
   if op==1:assert rt==1;taken=s(r[rs])>=0
   else:taken=(r[rs]==r[rt])==(op in (4,20))
   if taken or op in (1,4,5):step(fetch(pc+4))
   pc=pc+4+4*delta if taken else pc+8
  elif op in (2,3) or (op==0 and w&63==8):
   target=(w&0x3ffffff)*4 if op in (2,3) else r[rs]
   if op==3:r[31]=pc+8
   step(fetch(pc+4))
   if op in (2,3):assert target in ENDPOINTS;r[2]=endpoint(target);pc=r[31]
   else:pc=target
  else:step(w);pc+=4
 else:raise AssertionError('budget')
 assert r[29]==base+SP
 return [r[2],len(trace),*trace,*[rd(base+CTX+i,1) for i in range(544)]]

def cases():
 rng=random.Random(741)
 for base in (0x09e6b800,0x08a00000):
  for off in FUNCTIONS:
   for i in range(128):
    vals=[rng.getrandbits(32) for _ in range(8)];response=rng.getrandbits(32);coordinate=rng.getrandbits(32);initial={CTX+j:rng.randrange(256) for j in range(544)}
    if off==0x65ae0: vals[0]=rng.getrandbits(32);vals[1]=[0,1,511,512,0xffffffff][i%5]
    elif off==0xa2e18:vals[0]=base+CTX;initial[CTX+7]=[0,1,4,5,127,255][i%6]
    elif off==0xa3118:
     vals[0]=base+CTX;idx=[0,1,4,5,6,127,128,255,65535,0xffffffff,0xfffffffe,0x7fffffff][i%12];vals[1]=idx
     # Negative inline indices stay within the surrounding fixture; wrap case
     # is exercised by a high signed-positive index and nonzero token.
     token=rng.randrange(65536);initial[CTX+18]=token&255;initial[CTX+19]=token>>8
     if idx>=0x80000000:addr=(CTX+8+2*idx)&MASK
     elif idx<5:addr=CTX+8+2*idx
     else:
      total=(token+idx-5)&MASK;rem=s(total)%128 if s(total)>=0 else -((-s(total))%128);addr=0x10ce78+2*rem
     initial[addr]=rng.randrange(256);initial[addr+1]=rng.randrange(256)
    elif off in (0x780d8,0x7835c):vals[0]=base+CTX;response=i%8
    elif off==0xc45c8:vals[0]=[0,1,2,0xffffffff][i%4];vals[3]=[0,65535,65536,0xffffffff][i%4]
    yield base,off,response,coordinate,vals,initial
allcases=list(cases())
lines=[]
for base,off,res,coord,args,initial in allcases:
 lines.append(' '.join(f'{v:x}' for v in [base,off,res,coord,*args,len(initial),*[v for pair in initial.items() for v in pair]]))
with tempfile.TemporaryDirectory() as tmp:
    temp = Path(tmp)
    for name in ("effect_admission.cpp", "effect_operands.cpp", "effect_target_resolution.cpp", "field_statistics.cpp"):
        shutil.copyfile(ROOT/"decomp/libduel_eng"/name,temp/name)
    shutil.copyfile(HERE/"duel_data.h",temp/"duel_data.h")
    shutil.copyfile(HERE/"driver.cpp",temp/"driver.cpp")
    exe=temp/"driver"
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", *map(str,temp.glob("*.cpp")), "-o",str(exe)],check=True)
    p=subprocess.run([str(exe)],input='\n'.join(lines)+'\n',text=True,capture_output=True,check=True)
assert len(p.stdout.splitlines())==len(allcases)
counts=Counter()
for case,line in zip(allcases,p.stdout.splitlines()):
 actual=list(map(lambda x:int(x,16),line.split()));expected=original(case)
 if actual!=expected:
  print('MISMATCH',hex(case[1]),case[:5], 'actual',actual[:2+actual[1]], 'expected',expected[:2+expected[1]])
  print('diffs',[(i,x,y) for i,(x,y) in enumerate(zip(actual,expected)) if x!=y][:10]);raise SystemExit(1)
 counts[case[1]]+=1
print('PASS',sum(counts.values()),{hex(k):v for k,v in counts.items()})
