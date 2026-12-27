# patch.py IN OUT FINE: Mesa 25.0.7-2+deb13u1 armhf libgallium: a Mali with two tiler levels gets the whole picture's level and FINE (1=16, 2=32, 4=64, 8=128 pixels), not the two coarsest
import sys
b=bytearray(open(sys.argv[1],'rb').read()); fine=int(sys.argv[3])
old=bytes.fromhex('08fa00f8'+'9142'+'08f1ff38')   # lsl r8,r8,r0; cmp r1,r2; add r8,#-1
new=bytes.fromhex('013a'+'08fa02f8'+'48f0%02x08'%fine+'00bf'*5)  # subs r2,#1; lsl r8,r8,r2; orr r8,#fine; nops
for at in (0xd87f76,0xd8fbf6):
    assert b[at:at+10]==old and b[at+14:at+20]==bytes.fromhex('521a08fa02f8'),(hex(at),b[at:at+20].hex())
    assert len(new)==20; b[at:at+20]=new
open(sys.argv[2],'wb').write(b)
