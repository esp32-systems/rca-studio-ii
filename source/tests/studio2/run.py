#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Tests the consoles, with ROMs of its own.
#       Date :      31st December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py
#
#       It needs none of RCA's code. It makes ROMs that are 1802 programs, runs build/studio2 with each, and looks at the memory, the
#       picture and the sound that it leaves. Exits 1 if anything is wrong.
#
import os,shutil,struct,subprocess,sys,tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
PROGRAM = os.path.join(ROOT,"build/studio2")
FILES = { "ii":("studio2.rom",0x800),"iii":("studio3_ntsc.bin",0x1000),"pal":("studio3_pal.bin",0x1000),"visicom":("visicom.rom",0x800) }
CLOCKS = { "ii":1760000,"iii":1760000,"pal":1750000,"visicom":1789772 }
LINES = { "ii":262,"iii":262,"pal":312,"visicom":262 }
COLOURS = [ 0x141414,0xFF0000,0x0000FF,0xFF00FF,0x00FF00,0xFFFF00,0x00FFFF,0xFFFFFF ]
BACKGROUNDS = [ 0x000080,0x000000,0x008000,0x800000 ]
VISICOM = [ 0x004000,0xAFDFE4,0xB9C42F,0xEF454A ]
ON = { c:[ 0xE2,0x61,0x22 ] if c == "visicom" else [ 0xE2,0x69 ] for c in FILES }                # OUT 1 or INP 1 : the display on
RESULTS = { "ii":0x0900,"iii":0x0900,"pal":0x0900,"visicom":0x1000 }
wrong = checks = 0

def Check(what,ok,seen = ""):
    global wrong,checks
    checks += 1
    if not ok: wrong += 1;print("Wrong : {0} {1}".format(what,seen))

def Assemble(origin,*parts):                                                    # Bytes ; "name:" ; ("name",) is its low byte
    at,names = origin,{}
    for p in parts:
        if isinstance(p,str): names[p[:-1]] = at
        else: at += len(p) if isinstance(p,list) else 1
    out = bytearray()
    for p in parts:
        if isinstance(p,list): out += bytes(p)
        elif isinstance(p,tuple): out.append(names[p[0]] & 0xFF)
    return bytes(out)

def SET(r,a):   return [ 0xF8,a >> 8,0xB0 + r,0xF8,a & 0xFF,0xA0 + r ]          # LDI, PHI, LDI, PLO
def STORE(a,d): return SET(15,a) + [ 0xF8,d,0x5F ]
STOP = [ "stop:",[ 0x30 ],("stop",) ]

def Cartridge(name,pages,title = "TEST",count = None):                          # pages : (page, bytes)
    header = bytearray(256)
    header[0:4] = b"RCA2";header[4] = len(pages) + 1 if count is None else count
    header[32:32 + len(title)] = title.encode()
    for i,(page,_) in enumerate(pages): header[64 + i] = page
    open(name,"wb").write(bytes(header) + b"".join(d.ljust(256,b"\xEE") for _,d in pages))

class Result: pass

def Run(work,console,code,ms = 200,*options):                                   # code : (address, bytes) ...
    for name,size in FILES.values():
        rom = bytearray((i >> 8) ^ 0x5A for i in range(size))                   # Each page has its number, exclusive or'ed with 5A.
        for at,data in code: rom[at:at + len(data)] = data
        os.makedirs(os.path.join(work,"systems/roms/rca-studio-ii"),exist_ok = True)
        open(os.path.join(work,"systems/roms/rca-studio-ii",name),"wb").write(rom)
    dump,shot,sound = [ os.path.join(work,n) for n in ("dump","shot","sound") ]
    for f in (dump,shot,sound):
        if os.path.exists(f): os.remove(f)
    frames = ms * CLOCKS[console] / 8000 / 14 / LINES[console]
    p = subprocess.run([ PROGRAM,"-storage",work,"-headless","-console",console,"-speed","0","-frames",str(int(frames)),"-dump",dump,"-screenshot",shot,
                         "-samples",sound,*options ],stdin = subprocess.DEVNULL,stdout = subprocess.PIPE,stderr = subprocess.STDOUT,
                       env = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy"))
    r = Result()
    r.log,r.code,r.console = p.stdout.decode(),p.returncode,console
    if p.returncode != 0: print(r.log);return r
    data = open(shot,"rb").read()
    r.memory,r.picture = open(dump,"rb").read(),data[data.index(b"255\n") + 4:]
    r.sound = struct.unpack("<{0}h".format(os.path.getsize(sound) // 2),open(sound,"rb").read())[::2]
    return r

def At(r,x,y):                                                                  # The colour of a pixel, on a line of the picture
    w,h,above = (13,3,24) if r.console == "pal" else (17,5,8)
    p = (((above + y) * h + 1) * 1280 + (1280 - 64 * w) // 2 + x * w + w // 2) * 3
    return int.from_bytes(r.picture[p:p + 3],"big")

def Frequency(sound,start,end):
    s = sound[int(start * 48):int(end * 48)]
    ups = [ i for i in range(1,len(s)) if s[i - 1] <= 0 < s[i] ]
    return 48000 * (len(ups) - 1) / (ups[-1] - ups[0]) if len(ups) > 2 else 0

#
#       A program's start, and an interrupt routine that shows 256 bytes, each 8 of them for four lines, or six on the PAL one. The CDP1861's
#       data sheet has one like it. It is 29 cycles to the first DMA, and then 6 between each and the next.
#
def Display(console,picture,stack,*setup):
    again = [ 0x20,0xA0,0xE2 ]                                                  # DEC 0, PLO 0, SEX 2 : the same 8 bytes
    interrupt = Assemble(0x80,
        "exit:",[ 0x72,0x70 ],                                                  # LDXA, RET
        "interrupt:",[ 0x22,0x78,0x22,0x52,0xC4,0xF8,picture >> 8,0xB0,0xF8,picture & 255,0xA0,0xC4,0xC4 ],
        "row:",[ 0x80,0xE2 ],again * (5 if console == "pal" else 3),            # GLO 0, SEX 2
        [ 0x3C ],("row",),[ 0x30 ],("exit",))                                   # BN1 : EF1 is there in the last four lines
    return [ (0,Assemble(0,SET(2,stack),SET(1,0x82),SET(3,0x100),[ 0xD3 ])),(0x80,interrupt),(0x100,Assemble(0x100,*setup,ON[console],*STOP)) ]

def Fill(address,name,flip = 0):                                                # 256 bytes : their own low addresses, exclusive or'ed
    return [ SET(15,address),name + ":",[ 0x8F,0xFB,flip,0x5F,0x1F,0x8F,0x3A ],(name,) ]

def Memory(work):
    for console in FILES:
        top = 0x10 if console == "visicom" else 0x08
        code = []
        for page in list(range(4,32)) + [ 0x40,0x41,0x42,0x43,0xFC,0xFF ]: code += STORE(page * 256 + 5,page)
        r = Run(work,console,[ (0,Assemble(0,[ 0xC0,1,0 ])),(0x100,bytes(code) + bytes([ 0x30,len(code) & 255 ])) ])
        m = lambda page: r.memory[page * 256 + 5]
        Check(console + " : ROM isn't written",all(m(p) == p ^ 0x5A for p in range(4,8)),[ hex(m(p)) for p in range(4,8) ])
        if console == "visicom":
            Check("visicom : RAM",[ m(p) for p in (0x10,0x11,0x12,0x13) ] == [ 0xFC,0x41,0xFF,0xFF ],[ hex(m(p)) for p in range(16,20) ])
            Check("visicom : a gap for a cartridge",all(m(p) == 0xFF for p in range(8,16)))
        else:
            Check(console + " : RAM, and that again",[ m(8),m(9),m(0x10),m(0x41) ] == [ 0xFC,0x41,0xFC,0x41 ],[ hex(m(p)) for p in (8,9,16,0x41) ])
            Check(console + " : nothing",m(0x0A) == 0xFF and m(0x42) == 0xFF)
            if console == "ii": Check("ii : RAM at 0C00",m(0x0C) == 0xFC and m(0x0F) == 0xFF)
            else: Check(console + " : colours, and the second ROM",m(0x0B) == 0x0B and r.memory[0x0B45] == 0x0B and all(m(p) == p ^ 0x5A for p in range(12,16)))

def Cartridges(work):
    code = [ (0,Assemble(0,[ 0xC0,4,0 ])) ]
    mark = lambda a,d: Assemble(0x400,STORE(a,d),*STOP)
    path = os.path.join(work,"c.st2")
    Cartridge(path,[ (4,mark(0x900,0xA7)),(0x0C,b"\x33") ])
    for console in ("ii","iii"):
        r = Run(work,console,code,200,"-start","/c.st2")
        m = r.memory
        Check(console + " : a cartridge runs",m[0x900] == 0xA7,hex(m[0x900]))
        Check(console + " : it takes the place of the games",(m[0x305],m[0x505],m[0x605],m[0x705],m[0x0C00],m[0x0C01]) == (3 ^ 0x5A,255,255,255,0x33,0xEE))
        if console == "iii": Check("iii : and of the second ROM",m[0x0D05] == 255)
        Check(console + " : its title","Cartridge : TEST" in r.log)
    Cartridge(path,[ (4,mark(0x900,0xA8)) ],"SHORT",5)
    Check("a file that is shorter than it says",Run(work,"ii",code,200,"-start","/c.st2").memory[0x900] == 0xA8)
    plain = mark(0x900,0xA9).ljust(0x400,b"\x11")
    open(os.path.join(work,"c.bin"),"wb").write(plain + b"\x44" * 0x400 + b"\x22" * 256)
    m = Run(work,"ii",code,200,"-start","/c.bin").memory
    Check("a plain file, of more than 2K",(m[0x900],m[0x0A00],m[0x0C00]) == (0xA9,0xFF,0x22),hex(m[0x0C00]))
    Cartridge(path,[ (8,Assemble(0x800,STORE(0x1000,0xAA),*STOP)) ])
    r = Run(work,"ii",[ (0,Assemble(0,[ 0xC0,8,0 ])) ],200,"-start","/c.st2")
    Check("one that starts at 0800 makes it a Visicom",r.memory[0x1000] == 0xAA and r.memory[0x700] == 7 ^ 0x5A)

def Pictures(work):
    for console in FILES:
        rows,repeat = 32,6 if console == "pal" else 4
        if console == "visicom": setup = Fill(0x1100,"a") + Fill(0x1300,"b",0xFF)
        else: setup = Fill(0x0800,"a")
        if console in ("iii","pal"): setup = setup + Fill(0x0B00,"b") + [ [ 0xE2,0x61,0x22 ] ]                        # The next background
        display = Display(console,0x1100 if console == "visicom" else 0x0800,0x10F0 if console == "visicom" else 0x09F0,*setup)
        r = Run(work,console,display,400)
        bad = []
        for y in range(rows * repeat):
            for x in range(64):
                a = (y // repeat) * 8 + x // 8
                bit = (a >> (7 - x % 8)) & 1
                if console == "ii": want = 0xFFFFFF if bit else 0
                elif console == "visicom": want = VISICOM[bit + 2 * (1 - bit)]
                else: want = COLOURS[((a & 0xE0) >> 2 | (a & 7)) & 7] if bit else BACKGROUNDS[1]
                if At(r,x,y) != want: bad.append((x,y,hex(At(r,x,y)),hex(want)))
        Check(console + " : the picture, 256 bytes",not bad,"{0} : {1}".format(len(bad),bad[:4]))
        Check(console + " : the background goes to the edges",r.picture[:3] == r.picture[-3:] == (VISICOM[0] if console == "visicom" else 0).to_bytes(3,"big"))

def Fields(work):                                                               # Interrupts in a time, counted
    for console in FILES:
        count = RESULTS[console]
        code = [ (0,Assemble(0,SET(2,count + 0xF0),SET(1,0x82),SET(13,count),SET(3,0x100),[ 0xD3 ])),
                 (0x80,Assemble(0x80,"exit:",[ 0x72,0x70 ],"interrupt:",[ 0x22,0x78,0x22,0x52,0x0D,0xFC,1,0x5D,0x30 ],("exit",))),
                 (0x100,Assemble(0x100,ON[console],*STOP)) ]
        n = Run(work,console,code,1000).memory[count]
        want = { "ii":59,"iii":59,"pal":50,"visicom":60 }[console]
        Check(console + " : interrupts in a second",abs(n - want) <= 1,n)

def Keys(work):
    copy = Assemble(0x100,SET(14,0x09E0),[ 0xEE ],"again:",SET(15,0x0900),"key:",    # For each key : OUT 2, then EF3 and EF4 are kept
        [ 0x8F,0x5E,0x62,0x2E,0xF8,0,0x3E ],("no3",),[ 0xF9,1 ],"no3:",[ 0x3F ],("no4",),[ 0xF9,2 ],"no4:",
        [ 0x5F,0x1F,0x8F,0xFB,16,0x3A ],("key",),[ 0x30 ],("again",))
    code = [ (0,Assemble(0,SET(3,0x100),[ 0xD3 ])),(0x100,copy) ]
    for pad,bit in (("L",1),("R",2)):
        for key in range(10):
            m = Run(work,"ii",code,200,"-hold","{0}{1}@20-1000".format(pad,key)).memory[0x900:0x910]
            Check("key {0}{1}".format(pad,key),list(m) == [ bit if n == key else 0 for n in range(16) ],list(m))

def Sound(work):
    on = lambda *first: [ (0,Assemble(0,*first,[ 0x7B ],*STOP)) ]
    s = Run(work,"ii",on(),1000).sound
    first = next(i for i,v in enumerate(s) if abs(v) > 200) / 48                # (The sound is a little behind.)
    start,later = Frequency(s,first,first + 14),Frequency(s,500,900)
    Check("ii : it starts higher",515 < start < 610,start);Check("ii : and falls to 490",abs(later - 490) < 8,later)
    pulse = Assemble(0,[ 0x7B ],SET(15,0x0200),"wait:",[ 0x2F,0x9F,0x3A ],("wait",),[ 0x7A ],*STOP)     # Q on for 7ms
    s = Run(work,"ii",[ (0,pulse) ],500).sound
    first = next(i for i,v in enumerate(s) if abs(v) > 200) / 48
    last = max(i for i,v in enumerate(s) if abs(v) > 500) / 48
    Check("ii : it goes on after Q",7 + 5 < last - first < 7 + 30,last - first)
    for console in ("iii","pal"):
        for n in (0x10,0x35,0xFF):
            s = Run(work,console,on([ 0xE0,0x90,0xB2,0xF8,9,0xB2,0xE2,0xF8,n,0x52,0x7B,0x64 ]),1000).sound
            f,want = Frequency(s,200,900),CLOCKS[console] / 64 / (n + 1)
            Check("{0} : tone {1:02X}".format(console,n),abs(f - want) < want * 0.01,(f,want))
        s = Run(work,console,on(),1000).sound
        f,want = Frequency(s,200,900),CLOCKS[console] / 64 / 0x36
        Check(console + " : its usual tone",abs(f - want) < want * 0.01,(f,want))

def Main():
    work = tempfile.mkdtemp()
    try:
        for test in (Memory,Cartridges,Pictures,Fields,Keys,Sound): test(work)
    finally: shutil.rmtree(work)
    print("{0} checks, {1} wrong".format(checks,wrong))
    sys.exit(wrong != 0)

if __name__ == "__main__": Main()
