#!/usr/bin/env python3
"""Independent EU adapter checks with controlled native calls and selected relocations."""
import argparse, hashlib, pathlib, random, struct, subprocess, tempfile, shutil, zlib
HERE=pathlib.Path(__file__).resolve().parent
GROUPS={
 'packets':('packet_encoding.cpp',{0xc0504:36,0xc05f8:48,0xc0628:48,0xc0658:20,0xc08b0:20,0xc14b4:48,0xc1580:68,0xc1848:52,0xc4638:36,0xc4e64:40}),
 'callbacks':('selection_callbacks.cpp',{0xa8974:40,0xa8c30:40,0xa9214:52,0xa92b8:60,0xa98b4:44,0xa9b98:48,0xa9e68:44,0xa7f7c:52,0xa7fb0:52,0xa8448:52}),
 'utilities':('packet_utilities.cpp',{0xbd28c:36,0xbd2b0:56,0xc40f4:76,0xc3b18:76,0xce2d4:80,0xcec70:44,0xced80:72,0xcee44:56,0xc187c:8,0xc4248:8}),
 'forwarding':('coordinate_forwarding.cpp',{0xa847c:48,0xa56d8:56,0xa6978:64,0xb632c:8,0xbebfc:8,0xbefec:8,0xbeff4:8,0xc2038:40})}
MASK=0xffffffff; STACK=0x208000; STOP=0x20f000; SOURCE=0x200100; OTHER=0x200200
BASES=(0,0x10000,0x1b800)
def signed(a): return a if a<0x80000000 else a-0x100000000

def load_prx(path):
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()=='6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
    shoff=struct.unpack_from('<I',data,32)[0]; es,n=struct.unpack_from('<HH',data,46)
    sections=[struct.unpack_from('<10I',data,shoff+i*es) for i in range(n)]
    t=sections[2];r=sections[3];assert t[4]==96 and r[1]==0x700000a0
    return data[t[4]:t[4]+t[5]],list(struct.iter_unpack('<II',data[r[4]:r[4]+r[5]]))
def relocate(text,records,base):
    selected={i for _,g in GROUPS.values() for start,size in g.items() for i in range(start,start+size,4)}
    out=bytearray(text);covered=set()
    for i,(high,kind) in enumerate(records):
        if high not in selected or kind!=5:continue
        low,k=records[i+1];assert k==6 and low in selected
        hi,=struct.unpack_from('<I',text,high);lo,=struct.unpack_from('<I',text,low);assert hi>>26==15
        address=((hi&65535)<<16)+signed((lo&65535)| (0xffff0000 if lo&0x8000 else 0))+base
        struct.pack_into('<I',out,high,(hi&0xffff0000)|(((address+0x8000)>>16)&65535));struct.pack_into('<I',out,low,(lo&0xffff0000)|(address&65535));covered.update((high,low))
    assert covered=={o for o,k in records if o in selected and k in (5,6)}
    return out
class Machine:
    def __init__(self,text,base,initial,args,result,patches):
        self.text,self.base,self.result=text,base,result; self.r=[0]*32;self.r[2]=initial;self.r[4:12]=args;self.r[29]=STACK;self.r[31]=STOP;self.mem=bytearray(0x210000);self.trace=[];self.executed=set()
        for a,v in patches.items():self.store(a,4,v)
    def load(self,a,n):assert 0<=a<=len(self.mem)-n;return int.from_bytes(self.mem[a:a+n],'little')
    def store(self,a,n,v):assert 0<=a<=len(self.mem)-n;self.mem[a:a+n]=(v&((1<<(8*n))-1)).to_bytes(n,'little')
    def digest(self):return zlib.crc32(self.mem[0x200000:0x201000],zlib.crc32(self.mem[self.base+0x10c000:self.base+0x112900]))
    def step(self,pc,delay=False):
        off=pc-self.base;assert off in self.allowed,hex(off);self.executed.add(off)
        w,=struct.unpack_from('<I',self.text,off);op,rs,rt,rd,sa,fn=w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,(w>>6)&31,w&63
        a,b=self.r[rs],self.r[rt];imm=w&65535;si=imm if imm<32768 else imm-65536
        if op in (1,2,3,4,5,20,21) or (op==0 and fn==8):
            assert not delay
            if op in (2,3):
                if op==3:self.r[31]=pc+8
                target=self.base+((w&0x3ffffff)<<2);self.step(pc+4,True);return target
            if op==0:self.step(pc+4,True);return a
            if op==1:assert rt==0;taken=signed(a)<0
            else:taken=(a==b) if op in (4,20) else (a!=b)
            if taken or op in (1,4,5):self.step(pc+4,True)
            return pc+4+4*si if taken else pc+8
        dest=rt;v=None
        if op==0:
            dest=rd
            if fn==0:v=b<<sa
            elif fn==2:v=b>>sa
            elif fn==0x21:v=a+b
            elif fn==0x25:v=a|b
            elif fn==0x26:v=a^b
            elif fn==0x2a:v=int(signed(a)<signed(b))
            elif fn==0x2b:v=int(a<b)
            else:raise AssertionError((hex(off),hex(w)))
        elif op==31 and fn==0:v=(a>>sa)&((1<<(rd+1))-1)
        elif op==9:v=a+si
        elif op==10:v=int(signed(a)<si)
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
        self.allowed=set(range(entry,entry+size,4));pc=self.base+entry
        for _ in range(500):
            if pc==STOP:assert self.r[29]==STACK;return [self.r[2],self.digest(),len(self.trace)//12,*self.trace]
            off=pc-self.base
            if off not in self.allowed:
                self.trace.extend((off,*self.r[4:12],self.r[2],self.r[29],self.digest()));self.r[2]=self.result;pc=self.r[31]
            else:pc=self.step(pc)
        raise AssertionError('instruction limit')
def fixtures(entry,base,rng):
    values=[0,1,2,5,13,31,255,256,65535,65536,0x7fffffff,0x80000000,MASK]
    for i in range(128):
        initial=rng.getrandbits(32);args=[rng.getrandbits(32) for _ in range(8)];result=rng.getrandbits(32)
        args[0]=values[i%len(values)];args[1]=values[(i//3)%len(values)];args[2]=values[(i//5)%len(values)]
        patches={SOURCE+j:rng.getrandbits(32) for j in range(0,32,4)};patches[OTHER]=rng.getrandbits(32)
        for off in (0x111c58,0x10c5a4,0x10c5c0,0x10d0c0,0x10d8cc,0x110444,0x111c9c,0x111ca0):patches[base+off]=rng.getrandbits(32)
        if entry in GROUPS['callbacks'][1] or entry in (0xa847c,0xa56d8,0xa6978,0xc2038):
            args[0]=SOURCE; patches[SOURCE+12]=(patches[SOURCE+12]&0xffff0000)|(i%4);patches[SOURCE]=(patches[SOURCE]&0xffff)|(((i%16)<<6 | ((i%11)<<1) | (i&1))<<16)
        if entry==0xa9214:args[1]=OTHER
        if entry==0xc40f4:args[1]=SOURCE
        yield initial,args,result,patches

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('prx',type=pathlib.Path);p.add_argument('--group',choices=['all','auto',*GROUPS],default='auto');p.add_argument('--local',action='store_true');a=p.parse_args();assert __debug__
    src=HERE if a.local else HERE.parents[3]/'decomp/libduel_eng';groups=[g for g,(f,_) in GROUPS.items() if (src/f).is_file()] if a.group=='auto' else list(GROUPS) if a.group=='all' else [a.group];assert groups
    text,rel=load_prx(a.prx);relocated={base:relocate(text,rel,base) for base in BASES}
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)
        for f in [*(GROUPS[g][0] for g in groups),'effect_context.h','native_adapter_helpers.h']:shutil.copyfile(src/f,path/f)
        for f in ('driver.cpp','duel_data.h'):shutil.copyfile(HERE/f,path/f)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),*[str(path/GROUPS[g][0]) for g in groups],'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=reach=0
            for g in groups:
                for entry,size in GROUPS[g][1].items():
                    executed=set();count=0
                    for base in BASES:
                        rng=random.Random(85+entry)
                        for i,(initial,args,result,patches) in enumerate(fixtures(entry,base,rng)):
                            case=[entry,base,initial,*args,result,len(patches)];[case.extend((k,v)) for k,v in patches.items()]
                            m=Machine(relocated[base],base,initial,args,result,patches);expected=m.run(entry,size);executed.update(m.executed)
                            proc.stdin.write(' '.join(map(str,case))+'\n');proc.stdin.flush();actual=list(map(int,proc.stdout.readline().split()))
                            assert actual==expected,(hex(entry),hex(base),i,expected,actual)
                            count+=1
                    assert len(executed)==size//4,(hex(entry),sorted(set(range(entry,entry+size,4))-executed))
                    print(f'PASS {entry:05x}: {count} comparisons; {len(executed)}/{size//4} instructions',flush=True);total+=count;reach+=len(executed)
            proc.stdin.close();assert proc.wait()==0
    print(f'PASS {total} comparisons, {reach} native instructions reached')
if __name__=='__main__':main()
