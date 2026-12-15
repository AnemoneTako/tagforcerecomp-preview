"""Compare hand-written C++ with privately supplied EU PRX instructions.

Requires Unicorn. No game bytes are distributed with this test.
"""
import argparse
import ctypes as ct,random,struct,hashlib
from unicorn import *
from unicorn.mips_const import *
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--prx", required=True, help="Local extracted original EU libduel_eng.prx")
parser.add_argument("--library", required=True, help="Host native_driver shared library")
args = parser.parse_args()
data=open(args.prx,'rb').read()
assert hashlib.sha256(data).hexdigest()=='6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
lib=ct.CDLL(args.library)
CB=ct.CFUNCTYPE(None,ct.c_uint32,ct.POINTER(ct.c_uint32),ct.POINTER(ct.c_uint32),ct.POINTER(ct.c_uint32))
regs=[UC_MIPS_REG_0+i for i in range(32)]+[UC_MIPS_REG_HI,UC_MIPS_REG_LO]
trace=[];generator=None;mask=0;query=0;cpp=True;base=0

def mutation(off,values):
 global query
 trace.append((off,tuple(values),read(base+0x111c60,4)))
 result=((mask>>query)&1) if off==0xe0a38 else generator.getrandbits(32)
 if off==0xe0a38:query+=1
 for j in range(2,16):values[j]=generator.getrandbits(32)
 values[32]=generator.getrandbits(32);values[33]=generator.getrandbits(32);values[2]=result
 write(base+0x111c60,struct.pack('<I',generator.randrange(4)))
 for p in range(2):
  for z in range(5):write(base+0x10e4ec+p*4012+48+z*20,struct.pack('<I',generator.getrandbits(32)))
 return values

def read(addr,n):return ct.string_at(mem+addr,n) if cpp else bytes(u.mem_read(addr,n))
def write(addr,b):
 if cpp:ct.memmove(mem+addr,b,len(b))
 else:u.mem_write(addr,b)
@CB
def callback(off,r,hi,lo):
 values=mutation(off,list(r[:32])+[hi[0],lo[0]])
 for i in range(32):r[i]=values[i]
 hi[0],lo[0]=values[32:]
lib.init(callback);mem=ct.c_void_p.in_dll(lib,'g_mem').value
rng=random.Random(133);visited=set();callcounts=set()
for base in [0x9e6b800,0x9000000]:
 off=0xb97f4;size=304;end=0x8803000;sp=0x8810000
 u=Uc(UC_ARCH_MIPS,UC_MODE_MIPS32|UC_MODE_LITTLE_ENDIAN)
 u.mem_map(0x8800000,0x20000);u.mem_map(base&~4095,0x120000)
 code=bytearray(data[96+off:96+off+size])
 for i in range(0,size,4):
  w=struct.unpack_from('<I',code,i)[0];op=w>>26
  if op==3:w=(w&0xfc000000)|(((base+((w&0x3ffffff)<<2))>>2)&0x3ffffff)
  elif op==15 and w&65535==17:w=(w&0xffff0000)|((base+0x10e4ec+0x8000)>>16)
  elif op in (9,35) and w&65535 in (0x1c60,0xe4ec):w=(w&0xffff0000)|((w+base)&65535)
  struct.pack_into('<I',code,i,w)
 u.mem_write(base+off,bytes(code))
 for fn in [0xe0a38,0x49e40]:u.mem_write(base+fn,b'\x08\x00\xe0\x03\x00\x00\x00\x00')
 def hook(u,addr,n,t):
  if base+off<=addr<base+off+size:visited.add(addr-base-off)
  elif addr-base in (0xe0a38,0x49e40):
   values=mutation(addr-base,[u.reg_read(r)&0xffffffff for r in regs])
   for r,v in zip(regs,values):u.reg_write(r,v)
 u.hook_add(UC_HOOK_CODE,hook)
 for i in range(4096):
  initial=rng.randbytes(0x5000);stack=rng.randbytes(64)
  r=[rng.getrandbits(32) for _ in regs];r[0]=0;r[4:6]=(i>>2)&7,(i>>5)&7;r[29]=sp;r[31]=end
  mask=i&1023;query=0;generator=random.Random(i);trace=[];cpp=True
  write(base+0x10d800,initial);write(sp-32,stack);write(base+0x111c60,struct.pack('<I',i&3))
  arr=(ct.c_uint32*34)(*r);lib.run(base,arr)
  expected=tuple(arr);expectedTrace=trace[:];expectedData=read(base+0x10d800,0x5000);expectedStack=read(sp-32,64)
  query=0;generator=random.Random(i);trace=[];cpp=False
  write(base+0x10d800,initial);write(sp-32,stack);write(base+0x111c60,struct.pack('<I',i&3))
  for reg,v in zip(regs,r):u.reg_write(reg,v)
  u.emu_start(base+off,end,count=2000)
  assert u.reg_read(UC_MIPS_REG_PC)==end
  actual=tuple(u.reg_read(reg)&0xffffffff for reg in regs)
  assert expectedTrace==trace,(hex(base),i,'call trace')
  assert expected==actual,(hex(base),i,[(j,a,b) for j,(a,b) in enumerate(zip(expected,actual)) if a!=b])
  assert expectedData==read(base+0x10d800,0x5000)
  assert expectedStack==read(sp-32,64)
  callcounts.add(len(trace))
 print(hex(base),4096,'native instruction differential cases passed',flush=True)
assert visited==set(range(0,304,4)),sorted(set(range(0,304,4))-visited)
print('all 76 instruction offsets visited, call counts',sorted(callcounts))
