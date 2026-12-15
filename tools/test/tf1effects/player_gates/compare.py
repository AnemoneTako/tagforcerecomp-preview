#!/usr/bin/env python3
"""Bounded EU original-instruction vs C++ comparison; native callees are test doubles."""
import argparse, hashlib, pathlib, random, shutil, struct, subprocess, tempfile
MASK=0xffffffff
GROUPS=[[(392344, 92), (439316, 92), (444008, 92), (444748, 88), (446012, 84), (449732, 88), (449820, 96), (449916, 88), (457176, 84), (457520, 92)], [(459856, 84), (461668, 84), (462396, 92), (464360, 84), (464840, 88), (467020, 88), (469732, 92), (478408, 88), (479132, 84), (479788, 96)], [(481256, 96), (487904, 92), (488720, 92), (490416, 88), (490696, 76), (490772, 92), (490864, 88), (490952, 88), (572576, 80), (635672, 68)]]
SIZES=dict(item for group in GROUPS for item in group)
SHA='6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
def signed(x):return x if x<0x80000000 else x-0x100000000
def sign16(x):return x if x<32768 else x-65536
def reference(binary,rel,case,covered):
    off,base,src,card,serial,payload,phase,turn,battle,state,record0,record1,gate0,gate1,deck0,deck1,grave0,grave1,other0,other1,slotId,slotWord,ret0,ret1,clobber,v0,*args=case
    r=[0]*32;r[2]=v0;r[4:12]=args;r[29]=0x1a0000;r[31]=0xabcdef00
    memory={};trace=[];returns=[ret0,ret1]
    def write(a,n,v):
        for i in range(n):memory[a+i]=(v>>(8*i))&255
    def read(a,n):return sum(memory.get(a+i,0)<<(8*i) for i in range(n))
    write(args[0],2,card);write(args[0]+2,2,src);write(args[0]+4,2,serial);write(args[0]+20,4,payload)
    for a,v in [(0x111c6c,phase),(0x111c60,turn),(0x10c5a0,battle),(0x10cf94,state),(0x10e4ec,record0),(0x10f498,record1),(0x10e4f8,gate0),(0x10f4a4,gate1)]:write(base+a,4,v)
    for field,v0_,v1_ in ((0x10e4fc,deck0,deck1),(0x10e500,grave0,grave1),(0x10e508,other0,other1)):
        write(base+field,4,v0_);write(base+field+0xfac,4,v1_)
    index=(src&1)*0xfac+((src>>1)&31)*20
    write(base+0x10e522+index,2,slotId);write(base+0x10e528+index,4,slotWord)
    def fetch(p):
        covered.add(p);w=struct.unpack_from('<I',binary,0x60+p)[0]
        if rel.get(p)==5:w=(w&0xffff0000)|((w+(base>>16))&0xffff)
        return w
    def decode(w):return w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,(w>>6)&31,w&63,w&65535
    lo=0
    def step(p,w):
        nonlocal lo
        op,rs,rt,rd,sh,fn,imm=decode(w);a=r[rs];b=r[rt];s=sign16(imm)
        if op==0:
            if fn==0:r[rd]=b<<sh
            elif fn==2:r[rd]=b>>sh
            elif fn==3:r[rd]=signed(b)>>sh
            elif fn==0x21:r[rd]=a+b
            elif fn==0x23:r[rd]=a-b
            elif fn==0x24:r[rd]=a&b
            elif fn==0x25:r[rd]=a|b
            elif fn==0x26:r[rd]=a^b
            elif fn==0x2a:r[rd]=int(signed(a)<signed(b))
            elif fn==0x2b:r[rd]=int(a<b)
            elif fn==0x18:lo=(signed(a)*signed(b))&MASK
            elif fn==0x12:r[rd]=lo
            else:raise ValueError((hex(p),hex(w)))
        elif op==9:r[rt]=a+s
        elif op==10:r[rt]=int(signed(a)<s)
        elif op==11:r[rt]=int(a<(s&MASK))
        elif op==12:r[rt]=a&imm
        elif op==13:r[rt]=a|imm
        elif op==14:r[rt]=a^imm
        elif op==15:r[rt]=imm<<16
        elif op in (35,36,37):r[rt]=read((a+s)&MASK,{35:4,36:1,37:2}[op])
        elif op==43:write((a+s)&MASK,4,b)
        else:raise ValueError((hex(p),hex(w)))
        r[:]=[v&MASK for v in r];r[0]=0
    def native(target):
        trace.extend([target,r[2],r[29],*r[4:12]])
        call_index=len(trace)//11-1
        if clobber:
            for i in range(8):r[4+i]^=(clobber+0x1010101*i+call_index)&MASK
        r[2]=returns[call_index]
    p=off
    for _ in range(100):
        w=fetch(p);op,rs,rt,rd,sh,fn,imm=decode(w)
        if op in (2,3):
            target=(w&0x3ffffff)*4
            if op==3:r[31]=base+p+8
            step(p+4,fetch(p+4));native(target)
            if op==2:break
            p+=8;continue
        if op==0 and fn==8:
            target=r[rs];step(p+4,fetch(p+4));assert target==0xabcdef00;break
        if op==1:
            assert rt in (0,1,2,3)
            cond=(signed(r[rs])>=0) if rt&1 else (signed(r[rs])<0)
            if cond or rt<2:step(p+4,fetch(p+4))
            p=p+4+sign16(imm)*4 if cond else p+8;continue
        if op in (4,5,6,7,20,21,22,23):
            cond={4:r[rs]==r[rt],5:r[rs]!=r[rt],6:signed(r[rs])<=0,7:signed(r[rs])>0}[op%16]
            if cond or op<20:step(p+4,fetch(p+4))
            p=p+4+sign16(imm)*4 if cond else p+8;continue
        step(p,w);p+=4
    else:raise ValueError('runaway')
    return [r[2],r[29],len(trace)//11,*trace]
def main():
    ap=argparse.ArgumentParser();ap.add_argument('prx',type=pathlib.Path);ap.add_argument('--group',choices=['1','2','3','all'],default='all');a=ap.parse_args();binary=a.prx.read_bytes();assert hashlib.sha256(binary).hexdigest()==SHA,'wrong EU PRX'
    groups=list(range(1,4)) if a.group=='all' else [int(a.group)]
    offsets=[o for g in groups for o,_ in GROUPS[g-1]]
    rel=dict(struct.iter_unpack('<II',binary[0x10c618:0x10c618+0x4d040]));rng=random.Random(115);cases=[];expected=[];coverage={o:set() for o in offsets}
    values=[0,1,2,3,4,5,6,7,14,15,29,30,999,1000,1001,1999,2000,3000,3001,7000,0xffffffff,0x80000000,0x7fffffff,0x12345678]
    for off in offsets:
        for base in (0,0x10000,0x30000):
            for i in range(1024):
                event=i%64;owner=(i//64)%2;zone=rng.randrange(32);src=owner|(zone<<1)|(event<<6)|(rng.randrange(16)<<12)
                args=[0x160000,0 if i%3==0 else rng.getrandbits(32),*[rng.getrandbits(32) for _ in range(6)]]
                val=lambda: rng.choice(values)
                case=[off,base,src,([6346,5792,5350,5852,5360,5346][(i//64)%6] if i%2 else rng.randrange(65536)),rng.randrange(65536),val() if (i//64)%2 else rng.getrandbits(32),rng.randrange(8),rng.randrange(2),rng.randrange(2),val(),val(),val(),val(),val(),*[val() for _ in range(6)],val()&65535,val(),val(),val(),0 if i%2==0 else rng.getrandbits(32),rng.getrandbits(32),*args]
                cases.append(case);expected.append(reference(binary,rel,case,coverage[off]))
    here=pathlib.Path(__file__).resolve().parent;root=here.parents[3];sources=[root/f'decomp/libduel_eng/player_gates_{g}.cpp' for g in groups]
    with tempfile.TemporaryDirectory() as d:
        scratch=pathlib.Path(d);exe=scratch/'compare'
        for source in [*sources,root/'decomp/libduel_eng/player_gates.h']:
            shutil.copyfile(source,scratch/source.name)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2','-I',str(here),*[str(scratch/s.name) for s in sources],str(here/'driver.cpp'),'-o',str(exe)],check=True)
        p=subprocess.run([str(exe)],input=''.join(' '.join(map(str,c))+'\n' for c in cases),text=True,capture_output=True,check=True)
    actual=[list(map(int,l.split())) for l in p.stdout.splitlines()];assert len(actual)==len(expected)
    failures=[]
    for c,e,g in zip(cases,expected,actual):
        if e!=g:failures.append((c,e,g))
    for off in offsets:
        f=[x for x in failures if x[0][0]==off];missing=set(range(off,off+SIZES[off],4))-coverage[off];print(f'{off:05X}: {len(coverage[off])}/{SIZES[off]//4} instructions reached, {len(f)} differences')
        if f:print('FIRST',f[0])
        if missing:print('MISSING',','.join(hex(x) for x in sorted(missing)))
    print(f'{len(cases)} cases, {sum(map(len,coverage.values()))}/{sum(SIZES[o]//4 for o in offsets)} distinct instructions, {len(failures)} differences')
    if failures or any(coverage[o] != set(range(o,o+SIZES[o],4)) for o in offsets):raise SystemExit(1)
if __name__=='__main__':main()
