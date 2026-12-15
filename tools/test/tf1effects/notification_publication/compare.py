#!/usr/bin/env python3
"""Isolated EU notification, selection and packet-boundary differential tests.
The original PRX is supplied locally. No native binary bytes are distributed.
"""
import argparse
import hashlib
import pathlib
import random
import shutil
import struct
import subprocess
import tempfile
import zlib

MASK=0xffffffff
BASES=(0,0x10000,0x1b800)
STACK=0x208000
STOP=0x20f000
GROUPS={
    'boundaries':{0xc08c4:176,0xc0974:156,0xc0a10:132,0xc0a94:96,0xc0af4:148},
    'publication':{0x470f0:400,0xcd700:216,0xa9e94:388},
}
FILES={'boundaries':'notification_boundaries.cpp','publication':'request_publication.cpp'}
LEAVES=(0xefa80,0xcd700,0xd7f84,0xd7fd0,0xf7644,0xb8bc8,0x47280,0xf7588,0x5a18,0x5ab0,0x5b6c,0x5c68,0xf7468)

def signed(v):
    v &= MASK
    return v if v<0x80000000 else v-0x100000000

def load_prx(path):
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()=='6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
    shoff=struct.unpack_from('<I',data,32)[0]
    entsize,count=struct.unpack_from('<HH',data,46)
    sections=[struct.unpack_from('<10I',data,shoff+i*entsize) for i in range(count)]
    text=sections[2];rel=sections[3]
    assert text[4]==96 and rel[1]==0x700000a0
    return data[text[4]:text[4]+text[5]],list(struct.iter_unpack('<II',data[rel[4]:rel[4]+rel[5]]))

def relocate(text,records,base):
    selected={i for g in GROUPS.values() for start,size in g.items() for i in range(start,start+size,4)}
    out=bytearray(text)
    covered=set()
    for i,(high,kind) in enumerate(records):
        if high not in selected or kind!=5:continue
        low,low_kind=records[i+1]
        assert low_kind==6 and low in selected
        hiword,=struct.unpack_from('<I',text,high)
        lowword,=struct.unpack_from('<I',text,low)
        assert hiword>>26==15
        lo=lowword&65535
        address=((hiword&65535)<<16)+(lo if lo<32768 else lo-65536)+base
        struct.pack_into('<I',out,high,(hiword&0xffff0000)|(((address+0x8000)>>16)&65535))
        struct.pack_into('<I',out,low,(lowword&0xffff0000)|(address&65535))
        covered.update((high,low))
    assert covered=={off for off,kind in records if off in selected and kind in (5,6)}
    return out

class Machine:
    def __init__(self,text,base,initial,args,results,patches):
        self.text,self.base,self.results=text,base,results
        self.r=[0]*32;self.r[2]=initial;self.r[4:12]=args;self.r[29]=STACK;self.r[31]=STOP
        self.mem=bytearray(0x210000);self.lo=0
        self.trace=[];self.executed=set()
        for a,v in patches.items():self.store(a,4,v)

    def load(self,a,n):
        assert 0<=a<=len(self.mem)-n,(hex(a),n)
        return int.from_bytes(self.mem[a:a+n],'little')

    def store(self,a,n,v):
        assert 0<=a<=len(self.mem)-n,(hex(a),n)
        self.mem[a:a+n]=(v&((1<<(8*n))-1)).to_bytes(n,'little')

    def digest(self):
        return zlib.crc32(self.mem[self.base+0x10c000:self.base+0x112900])

    def leaf(self,fn):
        a0,a1,a2,a3=self.r[4:8]
        h=self.digest()
        if fn==0xefa80:h=zlib.crc32(self.mem[a2:a2+a3],h)
        self.trace.extend((fn,*self.r[4:12],self.r[2],self.r[29],h))
        result=self.results[fn]
        if fn==0xf7644:self.mem[a0:a0+a1]=bytes(a1)
        if fn in (0xd7f84,0xd7fd0):
            address=self.base+(0x110444 if fn==0xd7f84 else 0x10e608+(a0&1)*0xfac)
            mask=1<<((a0 if fn==0xd7f84 else a1)&31)
            value=a1 if fn==0xd7f84 else a2
            old=self.load(address,4)
            self.store(address,4,old|mask if value else old&~mask)
        if fn==0xf7468 and result&1:
            address=self.base+0x10d8c8
            self.store(address,4,self.load(address,4)+1)
        self.r[2]=result

    def step(self,pc,delay=False):
        off=pc-self.base
        assert off in self.allowed,hex(off)
        self.executed.add(off)
        w,=struct.unpack_from('<I',self.text,off)
        op,rs,rt,rd,sa,fn=w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,(w>>6)&31,w&63
        imm=w&65535;si=imm if imm<32768 else imm-65536
        a,b=self.r[rs],self.r[rt]
        if op in (3,4,5,20,21) or (op==0 and fn==8):
            assert not delay
            if op==3:
                self.r[31]=pc+8
                target=self.base+((w&0x3ffffff)<<2)
                self.step(pc+4,True);return target
            if op==0:
                target=a;self.step(pc+4,True);return target
            taken=(a==b) if op in (4,20) else (a!=b)
            if taken or op in (4,5):self.step(pc+4,True)
            return pc+4+4*si if taken else pc+8
        dest=rt;value=None
        if op==0:
            dest=rd
            if fn==0:value=b<<sa
            elif fn==2:value=b>>sa
            elif fn==6:value=b>>(a&31)
            elif fn==0x21:value=a+b
            elif fn==0x23:value=a-b
            elif fn==0x18:self.lo=(signed(a)*signed(b))&MASK
            elif fn==0x12:value=self.lo
            else:raise AssertionError((hex(off),hex(w)))
        elif op==9:value=a+si
        elif op==10:value=int(signed(a)<si)
        elif op==11:value=int(a<(si&MASK))
        elif op==12:value=a&imm
        elif op==13:value=a|imm
        elif op==15:value=imm<<16
        elif op==35:value=self.load((a+si)&MASK,4)
        elif op in (40,41,43):self.store((a+si)&MASK,{40:1,41:2,43:4}[op],b)
        else:raise AssertionError((hex(off),hex(w)))
        if value is not None and dest:self.r[dest]=value&MASK
        return pc+4

    def run(self,entry,size):
        self.allowed=set(range(entry,entry+size,4))
        pc=self.base+entry
        for _ in range(5000):
            if pc==STOP:
                assert self.r[29]==STACK
                return [self.r[2],self.digest(),len(self.trace)//12,*self.trace]
            off=pc-self.base
            if off in self.results and off not in self.allowed:
                self.leaf(off);pc=self.r[31]
            else:pc=self.step(pc)
        raise AssertionError('instruction limit')

def fixtures(entry,base,rng):
    for i in range(192):
        initial=rng.getrandbits(32);args=[rng.getrandbits(32) for _ in range(8)]
        results={f:rng.getrandbits(32) for f in LEAVES}
        patches={base+a:rng.getrandbits(32) for a in range(0x10cf80,0x10e200,4)}
        patches.update({base+0x10cfb4:i%3==0,base+0x111c7c:(i//3)%2,
                        base+0x111c60:(i//6)%2,base+0x10c088:(i//12)%4,base+0x10c08c:(i//12+1)%4,
                        base+0x10cfa8:[0,1,2,MASK][(i//2)%4],base+0x10cfb0:[0,1,30,31,32,33,MASK][i%7],
                        base+0x10cfac:[0,MASK,17][i%3],base+0x110444:rng.getrandbits(32),
                        base+0x10e608:rng.getrandbits(32),base+0x10e608+0xfac:rng.getrandbits(32),
                        base+0x10d8c8:[0,1,254,255,256,MASK][i%6]})
        if entry==0xc0a94:args[:2]=[i%64,[0,1,2,MASK][(i//4)%4]]
        if entry==0xc0af4:args[:3]=[[0,1,2,MASK][i%4],i%64,[0,1,2,MASK][(i//4)%4]]
        if entry==0x470f0:
            args[:2]=[i%2,[0,MASK,5,6,7,38,39,40,72,73,74,75,0x7fffffff][(i//2)%13]]
            patches[base+0x10c088+4*args[0]]=(i//26)%3
        if entry==0xa9e94:args[0]=[0,3,4,23,0x10003,0xffff,0x10004,5][i%8]
        yield initial,args,results,patches

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('prx',type=pathlib.Path)
    p.add_argument('--group',choices=[*GROUPS,'all','auto'],default='auto')
    p.add_argument('--local',action='store_true',help='sources and mock header are in the harness directory')
    a=p.parse_args()
    if not __debug__:p.error('assertion-based harness must not use Python -O')
    here=pathlib.Path(__file__).resolve().parent
    src=here if a.local else here.parents[3]/'decomp/libduel_eng'
    groups=[g for g in GROUPS if (src/FILES[g]).is_file()] if a.group=='auto' else list(GROUPS) if a.group=='all' else [a.group]
    if not groups:p.error('no source groups found')
    text,rel=load_prx(a.prx);relocated={base:relocate(text,rel,base) for base in BASES}
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)
        for file in [*(FILES[g] for g in groups),'effect_context.h']:shutil.copyfile(src/file,path/file)
        for file in ['driver.cpp','duel_data.h']:shutil.copyfile(here/file,path/file)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),*[str(path/FILES[g]) for g in groups],'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=0
            for group in groups:
                for entry,size in GROUPS[group].items():
                    count=0;executed=set()
                    for base in BASES:
                        rng=random.Random(82+entry)
                        for i,(initial,args,results,patches) in enumerate(fixtures(entry,base,rng)):
                            case=[entry,base,initial,*args,len(results)]
                            for k,v in results.items():case.extend((k,v))
                            case.append(len(patches))
                            for k,v in patches.items():case.extend((k,int(v)))
                            m=Machine(relocated[base],base,initial,args,results,patches)
                            expected=m.run(entry,size);executed.update(m.executed)
                            proc.stdin.write(' '.join(map(str,case))+'\n');proc.stdin.flush()
                            actual=list(map(int,proc.stdout.readline().split()))
                            assert actual==expected,(hex(entry),hex(base),i,expected,actual)
                            count+=1;total+=1
                    missing=set(range(entry,entry+size,4))-executed
                    # +471C0 executes only if kind<7 after kinds<6 and ==6 have already exited.
                    assert missing==({0x471c0} if entry==0x470f0 else set()),(hex(entry),sorted(missing))
                    print(f'PASS {entry:05x}: {count} comparisons; {len(executed)}/{size//4} instructions reached',flush=True)
            proc.stdin.close();assert proc.wait()==0
    print(f'PASS {total} comparisons across three modeled bases')

if __name__=='__main__':main()
