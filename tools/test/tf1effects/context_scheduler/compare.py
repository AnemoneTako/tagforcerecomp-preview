#!/usr/bin/env python3
"""Bounded EU original-instruction / host C++ comparison. Native leaves controlled.
No original game bytes distributed. Requires Python 3, g++, zlib development headers.
"""
import argparse
import hashlib
import itertools
import pathlib
import random
import shutil
import struct
import subprocess
import tempfile
import zlib

MASK = 0xffffffff
HASH = '6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
STACK, STOP, CTX, PREV, DESCRIPTOR = 0x208000, 0x203000, 0x200100, 0x200200, 0x200300
QUEUE, INSERT, PROMOTE, ADMIT = 0x49e40, 0x49bb0, 0x4de54, 0x654b0
LEAVES = [0xdeda4, 0x65ae0, INSERT, 0xefa80, 0xf7644, 0xc0b88, 0xf7650,
          0x64c28, 0xfc1e8, 0xfc150, 0xfc108, 0x5b564, 0xe0f04, 0xe381c, 0xdf158, 0x49520]

def signed(v): return v - (1 << 32) if v & 0x80000000 else v

def text_section(prx):
    data = prx.read_bytes()
    if hashlib.sha256(data).hexdigest() != HASH:
        raise ValueError('wrong EU PRX SHA-256')
    shoff = struct.unpack_from('<I', data, 32)[0]
    entsize, count = struct.unpack_from('<HH', data, 46)
    sections = [struct.unpack_from('<10I', data, shoff + i*entsize) for i in range(count)]
    section = next(s for s in sections if s[1] == 1 and s[2] & 4 and s[3] == 0)
    return data[section[4]:section[4]+section[5]]

def digest(memory, base):
    return zlib.crc32(memory[0x200000:0x201000], zlib.crc32(memory[base+0x10c000:base+0x111d00]))

class Machine:
    """Only instructions reached by these four functions; fail on unknown opcodes.
    Module high relocations are modeled at 64-KiB-aligned bases. No whole-game emulation.
    """
    def __init__(self, text, base, initial, args, results, patches, previous_card, previous_class):
        self.text, self.base, self.results = text, base, results
        self.previous_card, self.previous_class = previous_card, previous_class
        self.mem = bytearray(0x210000)
        self.r = [0]*32
        self.r[2], self.r[4:12], self.r[29], self.r[31] = initial, args, STACK, STOP
        self.f = [0]*32
        self.lo = self.hi = 0
        self.trace = []
        self.executed = set()
        for a, v in patches.items(): self.store(a, 4, v)

    def load(self, a, n):
        if not 0 <= a <= len(self.mem)-n: raise AssertionError(('read', hex(a)))
        return int.from_bytes(self.mem[a:a+n], 'little')

    def store(self, a, n, v):
        if not 0 <= a <= len(self.mem)-n: raise AssertionError(('write', hex(a)))
        self.mem[a:a+n] = (v & ((1 << (n*8))-1)).to_bytes(n, 'little')

    def leaf(self, fn):
        a0,a1,a2,a3 = self.r[4:8]
        h = digest(self.mem, self.base)
        if fn == 0xefa80: h = zlib.crc32(self.mem[a2:a2+12], h)
        self.trace.extend((fn,a0,a1,a2,a3,h))
        v = self.results[fn]
        if fn == 0xf7644: self.mem[a0:a0+a1] = bytes(a1)
        if fn == 0xf7650: self.mem[a0:a0+a2] = self.mem[a1:a1+a2]
        if fn == 0xfc1e8 and a0 == self.previous_card: v = self.previous_class
        self.r[2] = v

    def step(self, pc, delay=False):
        self.executed.add(pc-self.base)
        w, = struct.unpack_from('<I', self.text, pc-self.base)
        op, rs, rt, rd, sa, fn = w>>26, (w>>21)&31, (w>>16)&31, (w>>11)&31, (w>>6)&31, w&63
        a, b = self.r[rs], self.r[rt]
        imm = w&65535
        si = imm if imm<32768 else imm-65536
        nxt = pc+4
        dest = None
        def put(reg, val):
            if reg: self.r[reg] = val & MASK
        if op == 0:
            if fn == 0: put(rd,b<<sa)
            elif fn == 2: put(rd,b>>sa)
            elif fn == 3: put(rd,signed(b)>>sa)
            elif fn == 8: dest = a
            elif fn == 0x12: put(rd,self.lo)
            elif fn == 0x18:
                product = signed(a)*signed(b); self.lo=product&MASK; self.hi=(product>>32)&MASK
            elif fn == 0x21: put(rd,a+b)
            elif fn == 0x23: put(rd,a-b)
            elif fn == 0x24: put(rd,a&b)
            elif fn == 0x25: put(rd,a|b)
            elif fn == 0x26: put(rd,a^b)
            elif fn == 0x2a: put(rd,signed(a)<signed(b))
            elif fn == 0x2b: put(rd,a<b)
            else: raise AssertionError((hex(pc),hex(w)))
        elif op in (2,3):
            if op==3: put(31,pc+8)
            dest=self.base+((w&0x3ffffff)*4)
        elif op in (4,5,0x14,0x15):
            taken=(a==b) if op in (4,0x14) else (a!=b)
            if taken: dest=pc+4+4*si
            elif op in (0x14,0x15): return pc+8
            else: dest=pc+8
        elif op == 9: put(rt,a+si)
        elif op == 10: put(rt,signed(a)<si)
        elif op == 12: put(rt,a&imm)
        elif op == 13: put(rt,a|imm)
        elif op == 15:
            # In these four ranges, LUI 0x11 is a relocated data high half.
            put(rt,(imm<<16)+(self.base if imm==0x11 else 0))
        elif op in (0x23,0x24,0x25): put(rt,self.load((a+si)&MASK,{0x23:4,0x24:1,0x25:2}[op]))
        elif op in (0x28,0x29,0x2b): self.store((a+si)&MASK,{0x28:1,0x29:2,0x2b:4}[op],b)
        elif op==0x1f and fn==0: put(rt,(a>>sa)&((1<<(rd+1))-1))
        elif op==0x31: self.f[rt]=self.load((a+si)&MASK,4)
        elif op==0x39: self.store((a+si)&MASK,4,self.f[rt])
        else: raise AssertionError((hex(pc),hex(w)))
        if dest is not None:
            assert not delay
            self.step(pc+4,True)
            return dest
        return nxt

    def run(self, entry):
        pc=entry+self.base
        lengths={QUEUE:140,INSERT:656,PROMOTE:292,ADMIT:852}
        for _ in range(5000):
            if pc==STOP:
                assert self.r[29]==STACK
                return [self.r[2],digest(self.mem,self.base),len(self.trace)//6,*self.trace]
            off=pc-self.base
            if off in self.results and off!=entry:
                self.leaf(off);pc=self.r[31]
            else:
                assert entry<=off<entry+lengths[entry],hex(off)
                pc=self.step(pc)
        raise AssertionError('instruction limit')

def fixtures(entry, base, rng):
    for i in range(384):
        initial=rng.getrandbits(32)
        args=[rng.getrandbits(32) for _ in range(8)]
        results={f:rng.getrandbits(32) for f in LEAVES}
        patches={base+a:rng.getrandbits(32) for a in range(0x10c9e0,0x10d000,4)}
        previous_card=6563 if i&1 else 6093
        previous_class=rng.choice([0,1,2,MASK])
        owner=(i>>1)&1
        results.update({0xdeda4:rng.choice([0,1,2,511,0xffff1234]),0x65ae0:i&1,
            0x64c28:int(i%19==0),0xfc1e8:rng.choice([0,1,2,MASK]),0xfc150:(i//8)%2,
            0xfc108:(i//16)%3,0x5b564:rng.choice([0,7500,8000,9000,MASK]),
            0xe0f04:i%3,0xe381c:i%5,0xdf158:DESCRIPTOR,0x49520:rng.choice([0,1,2,MASK])})
        for a,v in [(0x10ce60,i%4),(0x10ce70,i%4),(0x111c7c,(i//2)&1),
                    (0x111c60,owner),(0x10c088+4*owner,2 if i%3==0 else 0),
                    (0x10c084,owner),(0x10e4ec,8000),(0x10e4ec+0xfac,8000),(0x111cec,0xa5a5a5a5)]:
            patches[base+a]=v
        if entry in (QUEUE,INSERT):
            req=rng.getrandbits(32)
            if i%7==0:req&=0xffff0000
            serial=rng.choice([0,1,2,511,0x10000,0x10002,0xffff])
            payload=rng.getrandbits(32)
            if entry==QUEUE:args[:3]=[req,serial,payload]
            else:args[:4]=[rng.choice([0,1,2,MASK]),req,serial,payload]
        elif entry==PROMOTE:
            patches[base+0x10ce70]=i%33
        else:
            zone=[0,1,4,9,10,11,12,31][i%8]
            group=(i//32)%4
            source=owner|(zone<<1)|((i%64)<<6)|(group<<12)|(((i//4)&1)<<14)
            patches[CTX]=6092|(source<<16)
            patches[CTX+4]=(rng.randrange(512)<<6)|rng.randrange(64)
            patches[PREV]=previous_card
            patches[DESCRIPTOR]=rng.getrandbits(32)
            args[:2]=[CTX,PREV if i%3==0 else 0]
        yield initial,args,results,patches,previous_card,previous_class

def admission_stress(base, rng):
    # Deliberately force the two temporary-field paths rather than rely on
    # random predicate combinations. Cross both owners, all selected slots,
    # serial edges, signed return values and an optional previous context.
    for owner, zone, slot, serial, result, has_previous in itertools.product(
            (0,1),(0,9,10,11,12),(0,4,10),(0,1,511),(0,1,MASK),(0,1)):
        initial=rng.getrandbits(32)
        args=[CTX,PREV if has_previous else 0,*[rng.getrandbits(32) for _ in range(6)]]
        results={f:0 for f in LEAVES}
        results.update({0xfc1e8:2,0xfc150:0,0xfc108:1,0x5b564:0,0xe0f04:1,
                        0xe381c:slot,0xdf158:DESCRIPTOR,0x49520:result})
        source=owner|(zone<<1)|(35<<6)
        patches={CTX:6092|(source<<16),CTX+4:(serial<<6)|3,PREV:6093,
                 DESCRIPTOR:rng.getrandbits(32),base+0x10e4ec:8000,
                 base+0x10e4ec+0xfac:8000,base+0x10c084:owner}
        for index in (zone,slot):
            for i in range(0,20,4):patches[base+0x10e51c+owner*0xfac+index*20+i]=rng.getrandbits(32)
        yield initial,args,results,patches,6093,1

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('prx',type=pathlib.Path);a=p.parse_args()
    text=text_section(a.prx)
    here=pathlib.Path(__file__).resolve().parent
    root=here.parents[3]
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)
        for file in ('effect_context.h','effect_context_queue.cpp','effect_admission_policy.cpp'):
            shutil.copyfile(root/'decomp/libduel_eng'/file,path/file)
        for file in ('driver.cpp','duel_data.h'):shutil.copyfile(here/file,path/file)
        subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',str(path/'driver.cpp'),
                        str(path/'effect_context_queue.cpp'),str(path/'effect_admission_policy.cpp'),'-lz','-o',str(path/'runner')],check=True)
        with subprocess.Popen([str(path/'runner')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1) as proc:
            total=0
            for entry in (QUEUE,INSERT,PROMOTE,ADMIT):
                count=0
                executed=set()
                for base in (0,0x10000):
                    rng=random.Random(69+entry)
                    cases=fixtures(entry,base,rng)
                    if entry==ADMIT:cases=itertools.chain(cases,admission_stress(base,rng))
                    for i,(initial,args,results,patches,pc,cl) in enumerate(cases):
                        case=[entry,base,initial,*args,pc,cl,len(results)]
                        for k,v in results.items():case.extend((k,v))
                        case.append(len(patches))
                        for k,v in patches.items():case.extend((k,v))
                        machine=Machine(text,base,initial,args,results,patches,pc,cl)
                        native=machine.run(entry)
                        executed.update(machine.executed)
                        proc.stdin.write(' '.join(map(str,case))+'\n');proc.stdin.flush()
                        actual=list(map(int,proc.stdout.readline().split()))
                        assert actual==native,(hex(entry),hex(base),i,native,actual)
                        total+=1
                        count+=1
                instructions={QUEUE:35,INSERT:164,PROMOTE:73,ADMIT:213}[entry]
                assert len(executed)==instructions,(entry,len(executed),instructions)
                print(f'PASS {entry:05x}: {count} comparisons; {len(executed)}/{instructions} instructions reached',flush=True)
            proc.stdin.close();assert proc.wait()==0
    print(f'PASS {total} comparisons across two modeled bases; r2, stack balance, calls and fixture memory')

if __name__=='__main__':main()
