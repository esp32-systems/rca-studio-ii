#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      compare.py
#       Purpose :   Runs cartridges here and in MAME, and compares the pictures' memory.
#       Date :      31st December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 compare.py <console> <cartridge, directory or none> ... [--keys L1@1500-1800,...] [--fields <n>] [--out <directory>]
#
#       The console is ii, pal or visicom : MAME hasn't got the American Studio III. "none" is the games that are built in. The same keys are
#       held in both. It is the 256 bytes that are shown (512 on the Visicom) which are compared, and not what is on the display, as
#       MAME 0.289 doesn't keep the CPU in step with the video chip, and shows most of it wrongly. It says how many pixels are the
#       same, and draws both, ours on the left : <name>.png in the directory given. What is random, or moves, can differ.
#
#       It needs MAME, PIL and numpy, and the ROMs in build/roms/rca-studio-ii.
#
import argparse,os,re,subprocess,sys,tempfile
import numpy
from concurrent.futures import ThreadPoolExecutor
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
EMULATOR = os.path.join(ROOT,"build/studio2")
ROMS = os.path.join(ROOT,"build/roms/rca-studio-ii")
QUIET = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
SYSTEMS = {                                                                     # MAME's name, its ROMs, and the picture's lines
    "ii":("studio2","studio2.rom",[ ("84932.ic11",0,512),("84933.ic12",512,512),("85456.ic13",1024,512),("85457.ic14",1536,512) ],128),
    "pal":("mpt02","studio3_pal.bin",[ ("86676.ic13",0,1024),("86677b.ic14",1024,1024),("87201.ic12",3072,1024) ],192),
    "visicom":("visicom","visicom.rom",[ ("visicom.q003",0,2048) ],128) }
LUA = """local held = {{ {0} }}
emu.register_periodic(function()
    local now = manager.machine.time:as_double() * 1000
    for _,h in ipairs(held) do manager.machine.ioport.ports[":" .. h[1]].fields[h[1] .. " " .. h[2]]:set_value((now >= h[3] and now < h[4]) and 1 or 0) end
end)
local done = false
emu.register_frame_done(function()
    if done or manager.machine.time:as_double() * 1000 < {1} then return end
    done = true
    local f,m = io.open("theirs.bin","wb"),manager.machine.devices[":ic1"] or manager.machine.devices[":cdp1802"] or manager.machine.devices[":maincpu"]
    for a = {2},{2} + 0x3FF do f:write(string.char(m.spaces["program"]:read_u8(a))) end
    f:close();manager.machine:exit()
end)
"""

def Plain(st2):                                                                 # What MAME wants for a Visicom : from 0800
    out = bytearray(b"\xFF" * 2048)
    for i in range(st2[4] - 1): out[(st2[64 + i] - 8) * 256:(st2[64 + i] - 7) * 256] = st2[256 + i * 256:512 + i * 256]
    return bytes(out)

def Picture(memory,console):                                                    # Of 0800, or the Visicom's 1000
    p = Image.new("RGB",(64,32));colours = [ (0,64,0),(175,223,228),(185,196,47),(239,69,74) ] if console == "visicom" else [ (0,0,0),(255,255,255) ]
    for y in range(32):
        for x in range(64):
            bit = lambda at: (memory[at + y * 8 + x // 8] >> (7 - x % 8)) & 1
            p.putpixel((x,y),colours[bit(0x100) + 2 * bit(0x300) if console == "visicom" else bit(0x100)])
    return p

def Compare(console,cartridge,keys,fields,out):
    machine,rom,parts,_ = SYSTEMS[console]
    name = os.path.basename(cartridge)
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(d + "/roms/" + machine);data = open(os.path.join(ROMS,rom),"rb").read()
        for f,at,size in parts: open("{0}/roms/{1}/{2}".format(d,machine,f),"wb").write(data[at:at + size])
        cart = []
        if name != "none":
            c = open(cartridge,"rb").read()
            theirName = d + ("/cart.bin" if console == "visicom" else "/cart.st2")
            open(theirName,"wb").write(Plain(c) if console == "visicom" and c[:4] == b"RCA2" else c)
            cart = [ "-cart",theirName ]
        rate,start = 50 if console == "pal" else 60,0x1000 if console == "visicom" else 0x0800
        held = [ re.fullmatch(r"([LR])(\d)@(\d+)-(\d+)",k).groups() for k in keys ]
        open(d + "/keys.lua","w").write(LUA.format(",".join('{{ "{0}",{1},{2},{3} }}'.format("AB"["LR".index(k[0])],*k[1:]) for k in held),fields * 1000 // rate,start))
        m = subprocess.run([ "mame",machine ] + cart + [ "-rompath",d + "/roms","-video","none","-sound","none","-nothrottle","-autoboot_script",d + "/keys.lua",
                         "-autoboot_delay","0","-seconds_to_run",str(fields // rate + 3),"-cfg_directory",d,"-nvram_directory",d,"-skip_gameinfo" ],env = QUIET,cwd = d,stdin = subprocess.DEVNULL,capture_output = True,text = True,timeout = 120)
        o = subprocess.run([ EMULATOR,"-storage",d,"-headless","-console",console,"-speed","0","-frames",str(fields),"-dump",d + "/ours.bin" ] +
                       ([ "-cart",cartridge ] if cart else []) + [ w for k in keys for w in ("-hold",k) ],env = dict(QUIET),cwd = ROOT,
                       stdin = subprocess.DEVNULL,capture_output = True,text = True,timeout = 120)
        if not os.path.exists(d + "/theirs.bin"): return name,None,"MAME : " + (m.stderr + m.stdout).strip()[-200:]
        if not os.path.exists(d + "/ours.bin"): return name,None,"ours : " + (o.stdout + o.stderr).strip()[-200:]
        theirs = Picture(open(d + "/theirs.bin","rb").read(),console)
        ours = Picture(open(d + "/ours.bin","rb").read()[start:start + 0x400],console)
    both = Image.new("RGB",(132,32),(255,128,0));both.paste(ours,(0,0));both.paste(theirs,(68,0))
    both.resize((528,128),Image.NEAREST).save(os.path.join(out,name + ".png"))
    return name,numpy.count_nonzero((numpy.asarray(ours) == numpy.asarray(theirs)).all(axis = 2)) * 100 / 2048,""

def Main():
    p = argparse.ArgumentParser()
    p.add_argument("console",choices = list(SYSTEMS));p.add_argument("cartridges",nargs = "+");p.add_argument("--fields",type = int,default = 360)
    p.add_argument("--keys",default = "L1@1500-1800");p.add_argument("--jobs",type = int,default = 8);p.add_argument("--out",default = "compared")
    args = p.parse_args()
    all = []
    for c in args.cartridges: all += [ os.path.join(c,n) for n in sorted(os.listdir(c)) if n.lower().endswith(".st2") ] if os.path.isdir(c) else [ c ]
    os.makedirs(args.out,exist_ok = True)
    same = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        work = lambda c: Compare(args.console,c if c == "none" else os.path.abspath(c),[ k for k in args.keys.split(",") if k ],args.fields,args.out)
        for name,percent,note in pool.map(work,all):
            same += percent == 100
            print("{0:<52} {1}{2}".format(name,"FAILED " if percent is None else "{0:5.1f}%".format(percent),note))
    print("{0} of {1} are the same".format(same,len(all)))

if __name__ == "__main__": Main()
