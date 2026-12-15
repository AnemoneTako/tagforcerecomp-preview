#!/usr/bin/env python3
"""Independent EU callback differential tests with controlled native leaves."""
import argparse
import hashlib
import pathlib
import random
import shutil
import struct
import subprocess
import tempfile
import zlib

HERE=pathlib.Path(__file__).resolve().parent
MASK=0xffffffff
BASES=(0,0x10000,0x1b800)
STACK=0x208000
STOP=0x20f000
SOURCE=0x200100
GROUPS={'107': ('conditional_dispatch.cpp', {5180: 60, 352188: 56, 354840: 56, 370144: 60, 373744: 64, 455092: 60, 456540: 60, 474252: 60, 535248: 60, 577340: 52}), '108': ('ordered_action_callbacks.cpp', {378664: 44, 392280: 64, 393052: 64, 393200: 64, 404860: 64, 542536: 48, 542832: 52, 563496: 60, 585724: 56, 596972: 48}), '109': ('chained_query_callbacks.cpp', {49128: 64, 51600: 60, 89056: 60, 105856: 64, 424528: 60, 467188: 60, 473860: 60, 484652: 60, 487996: 60, 583176: 40}), '110': ('native_context_mutations.cpp', {139076: 48, 144872: 12, 187868: 56, 284828: 64, 365232: 52, 492412: 52, 532144: 52, 583216: 56, 638936: 52, 1002636: 52}), '111': ('state_lookup_helpers.cpp', {53968: 64, 200444: 56, 424588: 52, 481392: 52, 488320: 56, 523376: 52, 525896: 56, 585516: 64, 624784: 36, 656468: 64})}

def signed(value):
    return value if value<0x80000000 else value-0x100000000

def load_prx(path):
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()=='6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
    shoff=struct.unpack_from('<I',data,32)[0]
    es,n=struct.unpack_from('<HH',data,46)
    sections=[struct.unpack_from('<10I',data,shoff+i*es) for i in range(n)]
    t,r=sections[2:4]
    assert t[4]==96 and r[1]==0x700000a0
    return data[t[4]:t[4]+t[5]],list(struct.iter_unpack('<II',data[r[4]:r[4]+r[5]]))

def relocate(text,records,base):
    selected={i for _,g in GROUPS.values() for start,size in g.items() for i in range(start,start+size,4)}
    out=bytearray(text)
    covered=set()
    for i,(high,kind) in enumerate(records):
        if high not in selected or kind!=5:continue
        low,k=records[i+1]
        assert k==6 and low in selected
        hi,=struct.unpack_from('<I',text,high)
        lo,=struct.unpack_from('<I',text,low)
        assert hi>>26==15
        half=lo&65535
        address=((hi&65535)<<16)+(half if half<32768 else half-65536)+base
        struct.pack_into('<I',out,high,(hi&0xffff0000)|(((address+0x8000)>>16)&65535))
        struct.pack_into('<I',out,low,(lo&0xffff0000)|(address&65535))
        covered.update((high,low))
    assert covered=={o for o,k in records if o in selected and k in (5,6)}
    return out

class Machine:
    def __init__(self,text,base,initial,args,result,patches):
        self.text,self.base,self.result=text,base,result
        self.r=[0]*32
        self.lo=0
        self.r[2]=initial
        self.r[4:12]=args
        self.r[29]=STACK
        self.r[31]=STOP
        self.mem=bytearray(0x210000)
        self.trace=[]
        self.executed=set()
        for a,v in patches.items():self.store(a,4,v)

    def load(self,a,n):
        assert 0<=a<=len(self.mem)-n,(hex(a),n)
        return int.from_bytes(self.mem[a:a+n],'little')

    def store(self,a,n,v):
        assert 0<=a<=len(self.mem)-n,(hex(a),n)
        self.mem[a:a+n]=(v&((1<<(8*n))-1)).to_bytes(n,'little')

    def digest(self):
        return zlib.crc32(self.mem[0x200000:0x201000],
                          zlib.crc32(self.mem[self.base+0x10c000:self.base+0x112900]))

    def step(self,pc,delay=False):
        off=pc-self.base
        assert off in self.allowed,hex(off)
        self.executed.add(off)
        w,=struct.unpack_from('<I',self.text,off)
        op,rs,rt,rd,sa,fn=w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,(w>>6)&31,w&63
        a,b=self.r[rs],self.r[rt]
        imm=w&65535
        si=imm if imm<32768 else imm-65536
        if op in (2,3,4,5,20,21) or (op==0 and fn==8):
            assert not delay
            if op in (2,3):
                if op==3:self.r[31]=pc+8
                target=self.base+((w&0x3ffffff)<<2)
                self.step(pc+4,True)
                return target
            if op==0:
                self.step(pc+4,True)
                return a
            taken=(a==b) if op in (4,20) else (a!=b)
            if taken or op in (4,5):self.step(pc+4,True)
            return pc+4+4*si if taken else pc+8
        dest=rt
        v=None
        if op==0:
            dest=rd
            if fn==0:v=b<<sa
            elif fn==2:v=b>>sa
            elif fn==4:v=b<<(a&31)
            elif fn==0x18:self.lo=(a*b)&MASK
            elif fn==0x12:v=self.lo
            elif fn==0x21:v=a+b
            elif fn==0x23:v=a-b
            elif fn==0x25:v=a|b
            elif fn==0x26:v=a^b
            elif fn==0x2a:v=int(signed(a)<signed(b))
            elif fn==0x2b:v=int(a<b)
            else:raise AssertionError((hex(off),hex(w)))
        elif op==31 and fn==0:v=(a>>sa)&((1<<(rd+1))-1)
        elif op==9:v=a+si
        elif op==10:v=int(signed(a)<si)
        elif op==11:v=int(a<(si&MASK))
        elif op==12:v=a&imm
        elif op==13:v=a|imm
        elif op==14:v=a^imm
        elif op==15:v=imm<<16
        elif op in (35,36,37):v=self.load((a+si)&MASK,{35:4,36:1,37:2}[op])
        elif op in (40,41,43):self.store((a+si)&MASK,{40:1,41:2,43:4}[op],b)
        else:raise AssertionError((hex(off),hex(w)))
        if v is not None and dest:self.r[dest]=v&MASK
        return pc+4

    def run(self,entry,size):
        self.allowed=set(range(entry,entry+size,4))
        pc=self.base+entry
        for _ in range(1000):
            if pc==STOP:
                assert self.r[29]==STACK
                return [self.r[2],self.digest(),len(self.trace)//12,*self.trace]
            off=pc-self.base
            if off not in self.allowed:
                self.trace.extend((off,*self.r[4:12],self.r[2],self.r[29],self.digest()))
                self.r[2]=self.result
                pc=self.r[31]
            else:pc=self.step(pc)
        raise AssertionError('instruction limit')

def fixtures(entry,base,rng):
    values=[0,1,2,3,4,5,7,8,1199,1200,7999,8000,0xffff,0x10000,0x7fffffff,0x80000000,MASK]
    for i in range(192):
        args=[rng.getrandbits(32) for _ in range(8)];args[0]=SOURCE
        for j in (1,2,3,4):args[j]=values[(i//(j+1))%len(values)]
        patches={SOURCE+j:rng.getrandbits(32) for j in range(-24,28,4)}
        source=((i%64)<<6)|(((i//32)%4)<<12)|(((i//2)%32)<<1)|(i&1)|(((i//16)%2)<<15)
        patches[SOURCE]=(patches[SOURCE]&0xffff)|(source<<16)
        patches[SOURCE+4]=(patches[SOURCE+4]&0x00ffffff)|((i%3)<<24)
        patches[SOURCE+8]=(patches[SOURCE+8]&0xffff)|(i%3<<16)
        patches[SOURCE+12]=(patches[SOURCE+12]&0xffff0000)|(i%4)
        patches[base+0x111c60]=(i//2)%3
        patches[base+0x10c384]=SOURCE if i%2 else 1
        patches[base+0x111cdc]=values[i%len(values)]
        patches[base+0x10c5a0]=i%3;patches[base+0x10c5a4]=(i//3)%3
        patches[base+0x10c5b4]=i%2;patches[base+0x10c5c0]=rng.randrange(11)
        patches[base+0x10c084]=rng.getrandbits(32)
        patches[base+0x10e4ec]=values[i%len(values)];patches[base+0x10f498]=values[(i//3)%len(values)]
        if entry==0x21f44:args[0]=[0x1a65,0x19a5,0x17c6,0,0xffffffff][i%5]
        if entry==0x4589c:
            args[0]=i%2;patches[base+0x10c088+4*args[0]]=i//2%2
        if entry in (0x9bfd8,0x7fc70):
            args[1]=SOURCE+0x100;patches[SOURCE+0x100]=rng.getrandbits(32);patches[SOURCE+0x108]=i%3
        if entry==0xd2d0:
            index=i%32;patches[SOURCE+20]=index;patches[base+0x110458+index*4]=rng.getrandbits(32)
        if entry==0x67a8c:
            patches[STACK-8]=i%2;patches[STACK-4]=(i//2)%2
        if entry==0x80648:
            patches[base+0x10ce6c]=SOURCE;args[0]=(i//2)%3;args[1]=11 if (i//3)%2 else 10
        if entry==0x98890:patches[SOURCE+20]=i%12
        if entry==0xa0454:
            args[0]=0x1234 if i%2 else 0x10000
            patches[base+0x10acb4+8*(i%94)]=0x1234
        yield rng.getrandbits(32),args,values[i%len(values)],patches

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('prx',type=pathlib.Path)
    p.add_argument('--group',choices=['all','auto',*GROUPS],default='auto')
    p.add_argument('--local',action='store_true')
    a=p.parse_args()
    assert __debug__
    src=HERE if a.local else HERE.parents[3]/'decomp/libduel_eng'
    groups=[g for g,(f,_) in GROUPS.items() if (src/f).is_file()] if a.group=='auto' else list(GROUPS) if a.group=='all' else [a.group]
    assert groups
    text,rel=load_prx(a.prx)
    relocated={base:relocate(text,rel,base) for base in BASES}
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)
        for f in [*(GROUPS[g][0] for g in groups),'effect_context.h','callback_query_helpers.h']:
            shutil.copyfile(src/f,path/f)
        for f in ('driver.cpp','duel_data.h'):shutil.copyfile(HERE/f,path/f)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),
                        *[str(path/GROUPS[g][0]) for g in groups],'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=reach=0
            for g in groups:
                for entry,size in GROUPS[g][1].items():
                    executed=set()
                    count=0
                    for base in BASES:
                        rng=random.Random(107+entry)
                        for i,(initial,args,result,patches) in enumerate(fixtures(entry,base,rng)):
                            case=[entry,base,initial,*args,result,len(patches)]
                            for k,v in patches.items():case.extend((k,v))
                            m=Machine(relocated[base],base,initial,args,result,patches)
                            expected=m.run(entry,size)
                            executed.update(m.executed)
                            proc.stdin.write(' '.join(map(str,case))+'\n')
                            proc.stdin.flush()
                            actual=list(map(int,proc.stdout.readline().split()))
                            assert actual==expected,(hex(entry),hex(base),i,expected,actual)
                            count+=1
                    assert len(executed)==size//4,(hex(entry),sorted(set(range(entry,entry+size,4))-executed))
                    print(f'PASS {entry:05x}: {count} comparisons; {len(executed)}/{size//4} instructions',flush=True)
                    total+=count
                    reach+=len(executed)
            proc.stdin.close()
            assert proc.wait()==0
    print(f'PASS {total} comparisons, {reach} native instructions reached')
if __name__=='__main__':main()
