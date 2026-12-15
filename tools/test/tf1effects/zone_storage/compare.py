#!/usr/bin/env python3
"""Differential comparison of EU zone helpers with controlled native call boundaries.
Uses the existing context-scheduler instruction decoder, extending its branch subset.
Requires Python 3, g++, zlib headers and the contributor's original EU PRX.
"""
import argparse
import importlib.util
import pathlib
import random
import shutil
import struct
import subprocess
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location('context_scheduler_compare', HERE.parent/'context_scheduler'/'compare.py')
core = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(core)
MASK, STACK, STOP = core.MASK, core.STACK, core.STOP
SOURCE = 0x200100
OTHER = 0x200200
GROUPS = {
    'deck': {0xde650:20,0xde678:84,0xdf158:60,0xdf194:64,0xdf624:168,
             0xdf6cc:100,0xdf730:100,0xdf794:136,0xdf81c:140,0xdf8a8:140},
    'zones': {0xe0988:176,0xe9078:160,0xe9118:168,0xe91c0:244,0xe92b4:316,
              0xea174:144,0xea204:148,0xea298:152,0xea330:140,0xea3bc:136},
}
FILES = {
    'deck': ['card_descriptor.cpp','deck_storage.cpp','deck_property_queries.cpp'],
    'zones': ['graveyard_storage.cpp','zone_property_queries.cpp'],
}
ZONES = [(0xC,0x120),(0x10,0x3A0),(0x18,0x620),(0x14,0x710),(0x1C,0xA80)]
LEAVES = [0xde644,0xde650,0xde664,0xdea14,0xd761c,0xfc1d8,0x478b8,
          0xfc148,0xfc150,0xfc0f0,0xdf3f0,0xe9078]

class Machine(core.Machine):
    def __init__(self, text, base, initial, args, results, patches, match_id, other_class, effective_index):
        super().__init__(text,base,initial,args,results,patches,0,0)
        self.match_id,self.other_class,self.effective_index=match_id,other_class,effective_index

    def leaf(self, fn):
        a0,a1,a2,a3=self.r[4:8]
        self.trace.extend((fn,a0,a1,a2,a3,core.digest(self.mem,self.base)))
        v=self.r[2]
        if fn==0xde644: self.store(a0,4,self.load(a1,4))
        elif fn==0xde650:
            a,b=self.load(a0,4),self.load(a1,4)
            self.store(a0,4,b);self.store(a1,4,a)
        elif fn==0xde664: v=int(self.load(a0,4)==self.load(a1,4))
        elif fn==0x478b8: v=self.results[fn]%a0
        elif fn in (0xfc148,0xfc150,0xfc0f0): v=self.results[fn] if a0==self.match_id else self.other_class
        elif fn==0xdf3f0: v=self.results[fn] if a1==self.effective_index else self.other_class
        elif fn==0xe9078:
            record=self.base+0x10e4ec+(a0&1)*0xfac
            count=self.load(record+0x14,4)
            v=int(a1<count)
            if v:
                self.store(record+0x14,4,count-1)
                for i in range(a1,count-1): self.store(record+0x710+i*4,4,self.load(record+0x710+(i+1)*4,4))
        else: v=self.results[fn]
        self.r[2]=v

    def step(self, pc, delay=False):
        w,=struct.unpack_from('<I',self.text,pc-self.base)
        op,rs,rt=w>>26,(w>>21)&31,(w>>16)&31
        imm=w&0xffff
        si=imm if imm<32768 else imm-65536
        a=self.r[rs]
        if op==11: # SLTIU sign-extends the immediate, then compares unsigned
            self.executed.add(pc-self.base)
            if rt:self.r[rt]=int(a<(si&MASK))
            return pc+4
        if op in (6,7,0x16,0x17) or (op==1 and rt in (0,1,2,3)):
            self.executed.add(pc-self.base)
            assert not delay
            if op==1:
                taken=core.signed(a)>=0 if rt in (1,3) else core.signed(a)<0
                likely=rt in (2,3)
            else:
                taken=core.signed(a)<=0 if op in (6,0x16) else core.signed(a)>0
                likely=op in (0x16,0x17)
            if taken or not likely:self.step(pc+4,True)
            return pc+4+4*si if taken else pc+8
        return super().step(pc,delay)

    def run(self, entry):
        pc=entry+self.base
        length=next(g[entry] for g in GROUPS.values() if entry in g)
        for _ in range(5000):
            if pc==STOP:
                assert self.r[29]==STACK
                return [self.r[2],core.digest(self.mem,self.base),len(self.trace)//6,*self.trace]
            off=pc-self.base
            if off in self.results and off!=entry:
                self.leaf(off);pc=self.r[31]
            else:
                assert entry<=off<entry+length,hex(off)
                pc=self.step(pc)
        raise AssertionError('instruction limit')

def encode_descriptor(rng, card_id, key):
    return (rng.getrandbits(32)&~(0x1fff|0x2000|0x3fc00000)) | card_id | ((key&1)<<13) | ((key>>1)<<22)

def fixtures(entry,base,rng):
    for i in range(192):
        player=(i&1)|(rng.getrandbits(16)<<1)
        record=base+0x10e4ec+(player&1)*0xfac
        initial=rng.getrandbits(32)
        args=[rng.getrandbits(32) for _ in range(8)]
        args[0]=player
        patches={}
        count=(i//2)%9
        match_id=0 if i%7==0 else 6092
        other_class=MASK if i%11==0 else (22 if i%13==0 else 0)
        effective_index=5+(i//3)%7
        match_index=(i//4)%(count+1)
        key=[0,1,63,64,127,255,256,511][(i//6)%8]
        # Populate both sides and scratch slot=count; nonmatching data has
        # different flags and IDs, including zero and same-ID physical copies.
        for side in range(2):
            r=base+0x10e4ec+side*0xfac
            for count_off,entry_off in ZONES:
                patches[r+count_off]=count if r==record else (count+1)%9
                for j in range(10):
                    cid=match_id if j==match_index else rng.choice([0,5,6093,8191])
                    physical=key if j==match_index or (i%9==0 and j==0) else (key+1+j)%512
                    patches[r+entry_off+j*4]=encode_descriptor(rng,cid,physical)
            for j in range(6):patches[r+0xdf0+j*4]=rng.getrandbits(32)
            for j in range(11):
                slot=r+0x30+j*20
                patches[slot+8]=rng.getrandbits(16) if (j+i)%3 else 0
        patches[SOURCE]=rng.getrandbits(32)
        patches[OTHER]=rng.getrandbits(32)
        results={f:rng.getrandbits(32) for f in LEAVES}
        results.update({0xfc148:rng.choice([1,2,MASK]),0xfc150:rng.choice([1,2,MASK]),
                        0xfc0f0:22 if i%3 else 2,0xdf3f0:6092,
                        0xfc1d8:i%3,0xdea14:0x1000 if i%3==0 else rng.getrandbits(32)})
        if entry==0xde650:
            args[:2]=[SOURCE, SOURCE if i%3==0 else OTHER]
        elif entry==0xde678:
            patches[record+4]=[0,1,254,255,256,MASK,0x80000000][(i//2)%7]
            patches[record+8]=rng.getrandbits(32)
        elif entry==0xdf158:
            args[0]=rng.randrange(512)
        elif entry==0xdf194:
            args[0]=SOURCE
            patches[SOURCE]=(patches[SOURCE]&~0x4000)|(0x4000 if i%2 else 0)
        elif entry in (0xdf624,0xdf6cc,0xdf730):
            storage=0x620 if entry==0xdf730 else 0x3a0
            args[1]=record+storage+(i%(count+1))*4 if i%3==0 else SOURCE
        elif entry==0xe0988:
            args[1]=6092 if i%4 else 6093
            # Force matches at every candidate slot including dedicated field slot.
            if i%3==0 and effective_index<=10:patches[record+0x38+effective_index*20]=1
        elif entry==0xe9078:
            args[1]=MASK if i%5==0 else (i//3)%(count+2)
        elif entry==0xe9118:
            args[1]=SOURCE
            if i%3 and count:
                patches[SOURCE]=patches[record+0x710+match_index%count*4]
                if i%7==0:patches[record+0x710+(count-1)*4]=patches[SOURCE]
        elif entry in (0xe91c0,0xe92b4):
            args[1]=(rng.getrandbits(16)<<16)|(key if i%4 else 0x8000|key)
        elif entry in (0xdf81c,0xdf8a8,0xea298,0xea330,0xea204):
            args[1]=22 if entry==0xea204 and i%3==0 else rng.getrandbits(32)
        yield initial,args,results,patches,match_id,other_class,effective_index

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('prx',type=pathlib.Path);p.add_argument('--group',choices=['deck','zones','all','auto'],default='auto')
    a=p.parse_args()
    if not __debug__:p.error('do not run this assertion-based harness with Python -O')
    text=core.text_section(a.prx)
    root=HERE.parents[3]
    groups=([g for g in GROUPS if all((root/'decomp/libduel_eng'/f).is_file() for f in FILES[g])]
            if a.group=='auto' else list(GROUPS) if a.group=='all' else [a.group])
    if not groups:p.error('no zone-storage source groups found')
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)
        sources=[f for g in groups for f in FILES[g]]
        for file in ['card_descriptor.h',*sources]:shutil.copyfile(root/'decomp/libduel_eng'/file,path/file)
        for file in ('driver.cpp','duel_data.h'):shutil.copyfile(HERE/file,path/file)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),
                        *[str(path/f) for f in sources],'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=0
            for group in groups:
                for entry,size in GROUPS[group].items():
                    count=0;executed=set()
                    for base in (0,0x10000):
                        rng=random.Random(70+entry)
                        for i,(initial,args,results,patches,mid,other,index) in enumerate(fixtures(entry,base,rng)):
                            case=[entry,base,initial,*args,mid,other,index,len(results)]
                            for k,v in results.items():case.extend((k,v))
                            case.append(len(patches))
                            for k,v in patches.items():case.extend((k,v))
                            machine=Machine(text,base,initial,args,results,patches,mid,other,index)
                            native=machine.run(entry);executed.update(machine.executed)
                            proc.stdin.write(' '.join(map(str,case))+'\n');proc.stdin.flush()
                            actual=list(map(int,proc.stdout.readline().split()))
                            assert actual==native,(hex(entry),hex(base),i,native,actual)
                            total+=1;count+=1
                    assert len(executed)==size//4,(hex(entry),len(executed),size//4,sorted(set(range(entry,entry+size,4))-executed))
                    print(f'PASS {entry:05x}: {count} comparisons; {len(executed)}/{size//4} instructions reached',flush=True)
            proc.stdin.close();assert proc.wait()==0
    print(f'PASS {total} comparisons across two modeled bases; r2, stack balance, calls and fixture memory')

if __name__=='__main__':main()
