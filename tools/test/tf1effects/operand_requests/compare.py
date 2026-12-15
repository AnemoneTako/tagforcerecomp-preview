#!/usr/bin/env python3
"""Independent EU operand/request comparisons with controlled helper boundaries."""
import argparse, importlib.util, pathlib, random, shutil, struct, subprocess, tempfile, zlib
HERE=pathlib.Path(__file__).resolve().parent
SPEC=importlib.util.spec_from_file_location('native_adapters_compare',HERE.parent/'native_adapters'/'compare.py')
native=importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(native)
core=native.core
MASK, BASES, SOURCE, OUTPUT=native.MASK,native.BASES,native.SOURCE,native.OUTPUT
GROUPS={
 'operands':{0x21be4:12,0xa2d00:28,0xa4934:36,0xa4958:48,0xa4988:44,0xa49b4:96,0xa300c:160,0xa4330:100,0xa30ac:108,0xa3458:120},
 'movement':{0xca0c0:12,0xca12c:68,0xca378:64,0xca534:68,0xca608:68,0xca64c:68,0xca854:68,0xca898:48,0xca94c:68,0xca1ac:108},
 'utilities':{0xcd500:8,0xcd508:8,0xdfad0:64,0xdf2c8:48,0xe0620:48,0xe1f58:8,0xe366c:16}}
FILES=dict(zip(GROUPS,['operand_adapters.cpp','masked_movement_adapters.cpp','field_utility_adapters.cpp']))
native.GROUPS=GROUPS
relocate_data_operands=native.relocate_data_operands
LEAVES=[0x219d8,0xa2d00,0xa2e18,0xa2eac,0xc45c8,0x48f1c,0xa3458,0xa30ac,0x13188,0xa4240,0xc9d80,0xca0cc,0xca0c0,0xe8290,0xccef4,0xdf934,0xe9e0c,0xdb2d4,0xd8e90,0xf7644,0xe1e80,0xe367c]
class Machine(native.Machine):
    def leaf(self,fn):
        a0,a1,a2,a3=self.r[4:8]
        h=native.digest(self.mem,self.base)
        if fn==0xe9e0c:h=zlib.crc32(self.mem[a1:a1+4],h)
        if fn==0xdb2d4:h=zlib.crc32(self.mem[a3:a3+4],h)
        self.trace.extend((fn,*self.r[4:12],self.r[2],self.r[29],h))
        v=self.results[fn]
        if fn==0xa2d00:
            index=self.load(a0+7,1);self.store(a0+7,1,index+1);self.store(a0+8+2*index,2,a1);self.r[6]=index;v=self.r[2]
        if fn==0xa2e18:
            index=self.load(a0+7,1);self.store(a0+7,1,index+1);self.store(a0+8+2*index,2,(a1&1)|((a2&15)<<1)|((a3&511)<<5))
        if fn==0xa30ac:
            index=core.signed(a1)
            if index<5: address=(a0+8+2*a1)&MASK
            else:
                delta=core.signed((self.load(a0+18,2)+a1-5)&MASK)
                residue=abs(delta)%128*(-1 if delta<0 else 1)
                address=self.base+0x10ce78+2*residue
            packed=self.load(address,1);v=(packed&1)|(((packed>>1)&15)<<8)
        if fn==0xdf934:self.store(a2,4,0x1234abcd)
        if fn==0xdb2d4:self.store(a3,4,v)
        if fn==0xf7644:self.mem[a0:a0+a1]=bytes(a1)
        self.r[2]=v

def fixtures(entry,base,rng):
    values=[0,1,2,7,0xffff,0x80000000,MASK]
    for i in range(96):
        initial=rng.getrandbits(32);args=[rng.getrandbits(32) for _ in range(8)]
        results={f:values[(i+j)%len(values)] for j,f in enumerate(LEAVES)}
        patches={SOURCE+j:rng.getrandbits(32) for j in range(0,540,4)}
        patches.update({base+0x10ce74:rng.getrandbits(32),base+0x10c5a0:i%2,base+0x10c5bc:i%11,base+0x10c088:i%3,base+0x10c08c:(i//3)%3})
        for j in range(-256,256,4):patches[base+0x10ce78+j]=rng.getrandbits(32)
        if entry in GROUPS['operands'] and entry!=0x21be4:
            args[0]=SOURCE
            count=[0,1,4,5,6,9,255][i%7];scalar=[0,1,4,5,255][i%5]
            patches[SOURCE+4]=(patches[SOURCE+4]&0xffff)|(count<<16)|(scalar<<24)
        if entry==0xa30ac:
            args[1]=[0,1,4,5,6,127,128,255,0x7ffffff0,0x7fffffff,0xffffffff,0xfffffffe][i%12]
            # force signed-wrap, including negative residue and zero residue
            token=[0,6,125,128,65535][(i//12)%5]
            patches[SOURCE+16]=(patches[SOURCE+16]&0xffff)|(token<<16)
        if entry==0xa3458:
            args[1]=i%2;args[2]=i%11
            if i%3==0: # force exact low-byte coordinate at first inline slot
                packed=(args[1]&1)|((args[2]&15)<<1)
                patches[SOURCE+8]=(patches[SOURCE+8]&~255)|packed
        if entry in GROUPS['movement']:
            args[0]=[0,1,2,MASK][i%4];args[1]=[0,1,5,15,16,31,32,MASK][i%8];args[2]=[0,1,4,15,16,31,32,MASK][(i//8)%8]
            results[0xc9d80]=[0,MASK,1,0x80000000][i%4];results[0xca0c0]=results[0xc9d80];results[0xca0cc]=results[0xc9d80]
        if entry==0xe0620:args[0]=SOURCE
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
        shutil.copyfile(root/'decomp/libduel_eng/effect_context.h',path/'effect_context.h')
        shutil.copyfile(HERE/'driver.cpp',path/'driver.cpp');shutil.copyfile(HERE.parent/'zone_storage'/'duel_data.h',path/'duel_data.h')
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),*[str(path/f) for f in sources],'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=0
            for group in groups:
                for entry,size in GROUPS[group].items():
                    count=0;executed=set()
                    for base in BASES:
                        rng=random.Random(79+entry)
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
