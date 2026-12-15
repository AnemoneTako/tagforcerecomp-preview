#!/usr/bin/env python3
"""Bounded EU original-instruction versus C++ checks with controlled native leaves.
Requires Python 3, g++, zlib development headers and the original EU PRX.
"""
import argparse
import importlib.util
import pathlib
import random
import shutil
import struct
import subprocess
import tempfile
import zlib

HERE = pathlib.Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location('query_counts_compare', HERE.parent/'query_counts'/'compare.py')
query = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(query)
core = query.core
MASK, STACK, STOP = core.MASK, core.STACK, core.STOP
SOURCE, OUTPUT = 0x200100, 0x200300
BASES = (0, 0x10000, 0x1B800)  # includes the EU base low halfword
GROUPS = {
    'request': {0xd5aec:8,0xd5af4:8,0xd5afc:8,0xd5b04:8,0xd5b0c:8,0xd5b14:8,0xd5b1c:56,0xd5c98:52,0xd6580:52,0xd65b4:12},
    'lists': {0xd9c20:64,0xd9cb8:64,0xdad10:56,0xdad48:60,0xdad84:60,0xdb1a8:40,0xdb1d0:48,0xdb200:56,0xdb238:24,0xd8ab0:48},
    'predicates': {0xd82b4:40,0xd8574:68,0xde374:60,0xdf294:52,0xdf5f4:48,0xe2ccc:52,0xe411c:64,0xe7e74:48,0xe7fa8:48,0xe9fcc:76},
    'stats': {0xeea24:32,0xeea64:32,0xeee90:8,0xef7ac:8,0xef8a8:52,0xef8dc:52,0xf0468:12,0xf05e4:48,0xf0af8:32,0xe6ce0:68},
    'mode_log': {0xd7f84:76,0xd6658:60,0xf73a4:44,0xf7444:36,0xf74f4:24,0xf750c:12,0xf7538:28,0xf7554:52,0xf6afc:36,0xf6bb4:52},
}
FILES = dict(zip(GROUPS, ['request_adapters.cpp','effect_list_adapters.cpp','field_predicate_adapters.cpp','stat_message_adapters.cpp','mode_log_adapters.cpp']))
LEAVES = [0xd5a50,0xf75d0,0x48574,0xf7588,0xd9a5c,0xdac0c,0xdac5c,0xdacb4,0xdaac8,0xdadc0,0xe0c90,0xd84a0,0xa30ac,0xdf3f0,0xfc148,0xe2bb0,0xe2d00,0xe7c30,0xe7ea4,0xeaf98,0xeee98,0xef344,0xef7b4,0xefa80,0x2dc78,0xe68e4,0xe6bf4,0xd65c0,0xf7650,0x45ed8,0x45cf4,0x100,0x104]

def relocate_data_operands(text, prx, base):
    """Apply PSP HI16/LO16 pairs within selected functions.

    J/JAL remain module-relative in the decoder. No full PRX loader is implied.
    """
    data = prx.read_bytes()
    shoff = struct.unpack_from('<I', data, 32)[0]
    entsize, count = struct.unpack_from('<HH', data, 46)
    sections = [struct.unpack_from('<10I', data, shoff+i*entsize) for i in range(count)]
    rel = next(s for s in sections if s[1] == 0x700000a0 and s[5])
    records = list(struct.iter_unpack('<II', data[rel[4]:rel[4]+rel[5]]))
    selected = {i for group in GROUPS.values() for start,size in group.items() for i in range(start,start+size,4)}
    patched = bytearray(text)
    covered = set()
    for i,(high,kind) in enumerate(records):
        if high not in selected or kind != 5:
            continue
        low, low_kind = records[i+1]
        assert low_kind == 6 and low in selected, (hex(high),hex(low))
        hiword, = struct.unpack_from('<I', text, high)
        lowword, = struct.unpack_from('<I', text, low)
        assert hiword>>26 == 15
        lo = lowword & 65535
        address = ((hiword & 65535)<<16) + (lo if lo<32768 else lo-65536) + base
        struct.pack_into('<I', patched, high, (hiword&0xffff0000) | (((address+0x8000)>>16)&65535))
        struct.pack_into('<I', patched, low, (lowword&0xffff0000) | (address&65535))
        covered.update((high,low))
    assert covered == {off for off,kind in records if off in selected and kind in (5,6)}
    return bytes(patched)


def digest(memory, base):
    return zlib.crc32(memory[0x200000:0x201000],zlib.crc32(memory[base+0x10c000:base+0x112900]))

class Machine(query.Machine):
    def leaf(self, fn):
        a0,a1,a2,a3 = self.r[4:8]
        h = digest(self.mem,self.base)
        if fn==0xefa80: h=zlib.crc32(self.mem[a2-2:a2+6],h)
        self.trace.extend((fn,*self.r[4:12],self.r[2],self.r[29],h))
        if fn==0xeaf98:
            self.store(a2+28,4,self.results[0x100]); self.store(a2+32,4,self.results[0x104])
        if fn==0xf7650: self.mem[a0:a0+a2]=self.mem[a1:a1+a2]
        self.r[2]=self.results[fn]

    def step(self, pc, delay=False):
        w,=struct.unpack_from('<I',self.text,pc-self.base)
        op,rs,rt,rd,fn=w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,w&63
        if op==15: # relocated LUI: no second base addition
            self.executed.add(pc-self.base)
            if rt:self.r[rt]=(w&65535)<<16
            return pc+4
        if op==0 and fn in (4,0x27): # SLLV / NOR
            self.executed.add(pc-self.base)
            if rd:self.r[rd]=((self.r[rt]<<(self.r[rs]&31)) if fn==4 else ~(self.r[rs]|self.r[rt]))&MASK
            return pc+4
        return super().step(pc,delay)

    def run(self, entry):
        pc=entry+self.base
        length=next(g[entry] for g in GROUPS.values() if entry in g)
        for _ in range(5000):
            if pc==STOP:
                assert self.r[29]==STACK
                return [self.r[2],digest(self.mem,self.base),len(self.trace)//12,*self.trace]
            off=pc-self.base
            if off in self.results and off!=entry:
                self.leaf(off);pc=self.r[31]
            else:
                assert entry<=off<entry+length,hex(off)
                pc=self.step(pc)
        raise AssertionError('instruction limit')

def fixtures(entry,base,rng):
    values=[0,1,2,7,72,73,0x7fffffff,0x80000000,MASK]
    for i in range(96):
        initial=rng.getrandbits(32)
        args=[rng.getrandbits(32) for _ in range(8)]
        results={f:values[(i+j)%len(values)] for j,f in enumerate(LEAVES)}
        results.update({0x100:rng.getrandbits(32),0x104:rng.getrandbits(32),0xdaac8:0 if i%2 else SOURCE})
        patches={SOURCE:rng.getrandbits(32),SOURCE+4:rng.getrandbits(32),SOURCE+8:rng.getrandbits(32),OUTPUT:rng.getrandbits(32),OUTPUT+4:rng.getrandbits(32)}
        param=[0,1,7,65535][i%4]
        patches.update({base+0x10d0c0:(param<<16)|rng.randrange(65536),base+0x10d0c4:param,
                        base+0x10d8d0:values[i%len(values)],base+0x10d8cc:rng.getrandbits(32),
                        base+0x111cb4:param if i%2 else param+1,base+0x10d8e0:values[i%len(values)],
                        base+0x110444:rng.getrandbits(32),base+0x111c80:rng.getrandbits(32),
                        base+0x112804:1 if i%2 else 2,base+0x112808:values[i%len(values)],
                        base+0x11280c:base+0x11280c if i%7==0 else OUTPUT,
                        base+0x110450:[0x10f4,0x150b,6092][i%3]})
        if entry in (0xd9c20,0xd9cb8,0xdad10,0xdad48,0xdad84):
            args[1]=i%11
            slot=base+0x10e51c+(args[0]&1)*0xfac+args[1]*20
            patches[slot+8]=rng.getrandbits(32)
        if entry in (0xdb1d0,0xdb200,0xdb238):
            args[0]=i%10; patches[base+0x110458+args[0]*4]=rng.getrandbits(32)
        if entry==0xdb1a8:args[0]=SOURCE
        if entry==0xd8ab0:
            for k in range(1,1+i%12):patches[base+0x110c58+k*8]=0x10000
            patches[base+0x110c58+(1+i%12)*8]=0
        if entry==0xde374:
            args[0]=SOURCE; patches[SOURCE+4]=(i%3)<<16
            results[0xa30ac]=((i%8)<<8)|rng.randrange(256)
        if entry==0xdf294:
            args[:2]=[SOURCE,OUTPUT]; patches[SOURCE]=0x1130 if i%3 else 0x1131
            patches[SOURCE+4]=i%8; patches[OUTPUT]=values[i%len(values)]
        if entry==0xe411c:args[0]=[0x10f4,0x150b,6092,6093][i%4]
        if entry in (0xe7e74,0xe7fa8,0xef8a8):args[2]=[0,1,30,31,32,MASK,0x7fffffff][i%7]
        if entry==0xe9fcc:
            args[:2]=[SOURCE,OUTPUT]
            patches[SOURCE]=(0x18d9 if i%3 else 0x18d8)|((i%9)<<16)
            patches[SOURCE+4]=(i%16)<<12 | (i%10)
            patches[OUTPUT]=i%10 if i%2 else 0x10000|(i%10)
        if entry==0xf05e4:args[0]=SOURCE
        if entry==0xf0af8:args[1]=SOURCE
        if entry==0xe6ce0:args[0]=[0,1,2,MASK][i%4]
        if entry==0xd7f84:args[:2]=[i%64,values[i%len(values)]]
        if entry==0xf7444:patches[base+0x10e518+(args[0]&1)*0xfac]=rng.getrandbits(32)
        if entry==0xf7538:args[1]=OUTPUT
        if entry==0xf6afc:
            args[:2]=[i%3,SOURCE]
            for k in range(0,264,4):patches[SOURCE+k]=rng.getrandbits(32)
        if entry==0xf6bb4:args[0]=values[i%len(values)]
        yield initial,args,results,patches

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('prx',type=pathlib.Path);p.add_argument('--group',choices=[*GROUPS,'all','auto'],default='auto');a=p.parse_args()
    if not __debug__:p.error('do not run with Python -O')
    text=core.text_section(a.prx);root=HERE.parents[3]
    relocated={base:relocate_data_operands(text,a.prx,base) for base in BASES}
    groups=[g for g in GROUPS if (root/'decomp/libduel_eng'/FILES[g]).is_file()] if a.group=='auto' else list(GROUPS) if a.group=='all' else [a.group]
    if not groups:p.error('no source groups found')
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)
        sources=[FILES[g] for g in groups]
        for file in sources:shutil.copyfile(root/'decomp/libduel_eng'/file,path/file)
        shutil.copyfile(HERE/'driver.cpp',path/'driver.cpp');shutil.copyfile(HERE.parent/'zone_storage'/'duel_data.h',path/'duel_data.h')
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),*[str(path/f) for f in sources],'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=0
            for group in groups:
                for entry,size in GROUPS[group].items():
                    count=0;executed=set()
                    for base in BASES:
                        rng=random.Random(74+entry)
                        for i,(initial,args,results,patches) in enumerate(fixtures(entry,base,rng)):
                            case=[entry,base,initial,*args,len(results)]
                            for k,v in results.items():case.extend((k,v))
                            case.append(len(patches))
                            for k,v in patches.items():case.extend((k,v))
                            machine=Machine(relocated[base],base,initial,args,results,patches,0,0,0)
                            native=machine.run(entry);executed.update(machine.executed)
                            proc.stdin.write(' '.join(map(str,case))+'\n');proc.stdin.flush()
                            actual=list(map(int,proc.stdout.readline().split()))
                            assert actual==native,(hex(entry),hex(base),i,native,actual)
                            count+=1;total+=1
                    assert len(executed)==size//4,(hex(entry),len(executed),size//4,sorted(set(range(entry,entry+size,4))-executed))
                    print(f'PASS {entry:05x}: {count} comparisons; {len(executed)}/{size//4} instructions reached',flush=True)
            proc.stdin.close();assert proc.wait()==0
    print(f'PASS {total} comparisons across three modeled bases; r2, stack balance, calls and fixture memory')

if __name__=='__main__':main()
