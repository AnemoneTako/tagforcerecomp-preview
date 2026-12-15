#!/usr/bin/env python3
"""EU query differential checks. Original PRX supplied locally; native endpoints controlled."""
import importlib.util
import pathlib
import struct
import random
import argparse
import shutil
import subprocess
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location('zone_storage_compare', HERE.parent/'zone_storage'/'compare.py')
zone = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(zone)
core = zone.core
MASK = core.MASK
GROUPS = {
    'field': {0xe13e4:64,0xe18d4:104,0xe1ab8:72,0xe2040:116,0xe20b4:136,
              0xe226c:36,0xe2628:120,0xe26a0:108,0xe270c:108,0xe3c50:108},
    'offfield': {0xe3cbc:148,0xe3d50:148,0xe3f4c:148,0xe93f0:148,0xe9484:136,
                 0xe950c:92,0xe9568:112,0xe98cc:136,0xe9954:136,0xea444:152},
}
FILES = {'field':['field_count_queries.cpp'],'offfield':['offfield_count_queries.cpp']}
LEAVES = [0xe1220,0xe1718,0xe193c,0xdf5f4,0xe415c,0xe0988,0xfc0f0,0xfc0f8,
          0xfc148,0xde664,0xfc150,0xfc2d0,0xfc100]

class Machine(zone.Machine):
    def leaf(self, fn):
        a0,a1,a2,a3 = self.r[4:8]
        self.trace.extend((fn,a0,a1,a2,a3,core.digest(self.mem,self.base)))
        if fn in (0xe1220,0xe1718,0xe193c): v=self.results[fn] if a0==0 else self.other_class
        elif fn==0xdf5f4: v=self.results[fn] if a1%3==self.effective_index else 0
        elif fn==0xe415c: v=a1%2
        elif fn in (0xfc0f0,0xfc0f8,0xfc148,0xfc150,0xfc2d0,0xfc100):
            v=self.results[fn] if a0==self.match_id else self.other_class
        elif fn==0xde664: v=int(self.load(a0,4)==self.load(a1,4))
        else: v=self.results[fn]
        self.r[2]=v

    def step(self, pc, delay=False):
        w,=struct.unpack_from('<I',self.text,pc-self.base)
        if w>>26==14: # XORI
            self.executed.add(pc-self.base)
            rs,rt=(w>>21)&31,(w>>16)&31
            if rt:self.r[rt]=self.r[rs]^(w&65535)
            return pc+4
        return super().step(pc,delay)


def fixtures(entry,base,rng):
    values=[0,1,2,22,0xffff,0x80000000,MASK]
    for i in range(192):
        initial=rng.getrandbits(32)
        args=[rng.getrandbits(32) for _ in range(8)]
        player=(i&1)|(rng.getrandbits(16)<<1)
        args[0]=player
        args[1]=values[(i//2)%len(values)]
        args[2]=values[(i//7)%len(values)]
        other=values[(i//3)%len(values)]
        match_id=6092 if i%7 else 0
        effective_index=i%3
        results={f:values[(i//5+j)%len(values)] for j,f in enumerate(LEAVES)}
        patches={}
        record=base+0x10e4ec+(player&1)*0xfac
        count=(i//2)%10
        for side in range(2):
            r=base+0x10e4ec+side*0xfac
            for count_off,entry_off in zone.ZONES:
                patches[r+count_off]=count
                for j in range(10):
                    cid=match_id if j%3==i%3 else rng.choice([0,5,6093,8191])
                    patches[r+entry_off+j*4]=zone.encode_descriptor(rng,cid,rng.randrange(512))
            for j in range(11):
                slot=r+0x30+j*20
                patches[slot]=zone.encode_descriptor(rng,0 if j%3==0 else 6092,j)
                patches[slot+4]=rng.getrandbits(16)|(rng.choice([0,1,2,0xffff])<<16)
                patches[slot+8]=rng.choice([0,1,2,0xffff])
        if entry in (0xe950c,0xe9568):args[1]=match_id if i%3 else 0x10000|match_id
        if entry==0xe9484:
            args[1]=zone.SOURCE
            patches[zone.SOURCE]=patches[record+0x710+(i%count)*4] if count and i%3 else rng.getrandbits(32)
        if entry in (0xe2628,0xe26a0,0xe270c) and i%3==0:
            slot=record+0x30+20*(1+i%3)
            args[1]=(patches[slot+4]>>16) if entry==0xe270c else patches[slot+8]
            args[2]=patches[slot+4]>>16
        yield initial,args,results,patches,match_id,other,effective_index

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('prx',type=pathlib.Path);p.add_argument('--group',choices=['field','offfield','all','auto'],default='auto')
    a=p.parse_args()
    if not __debug__:p.error('do not run this assertion-based harness with Python -O')
    text=core.text_section(a.prx)
    zone.GROUPS=GROUPS  # inherited runner uses the function boundaries of this batch
    root=HERE.parents[3]
    groups=([g for g in GROUPS if all((root/'decomp/libduel_eng'/f).is_file() for f in FILES[g])]
            if a.group=='auto' else list(GROUPS) if a.group=='all' else [a.group])
    if not groups:p.error('no query-count source groups found')
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)
        sources=[f for g in groups for f in FILES[g]]
        for file in ['card_descriptor.h',*sources]:shutil.copyfile(root/'decomp/libduel_eng'/file,path/file)
        shutil.copyfile(HERE/'driver.cpp',path/'driver.cpp')
        shutil.copyfile(HERE.parent/'zone_storage'/'duel_data.h',path/'duel_data.h')
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),
                        *[str(path/f) for f in sources],'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=0
            for group in groups:
                for entry,size in GROUPS[group].items():
                    count=0;executed=set()
                    for base in (0,0x10000):
                        rng=random.Random(72+entry)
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
