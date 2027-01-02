#!/usr/bin/env python3
"""Unpacks the select screen's texture file from your own ROM: faces as raw images.
usage: faces.py <mvsc2.bin> <out folder>"""
import sys,struct
def melt(adrs,size):
    rom.seek(adrs); s=memoryview(rom.read(size)).cast('H'); d=[];i=0;fb=0
    while True:
        if not fb: flag=s[i]; i+=1; fb=0x8000
        if flag&fb:
            a=s[i]; i+=1
            if a>>11: n=a>>11; a&=0x7ff
            else: n=s[i]; i+=1
            if not a:
                if not n: return d
                d+=[0]*n
            else:
                p=len(d)-a
                for k in range(n): d.append(d[p+k])
        else: d.append(s[i]); i+=1
        fb>>=1
def part(v):
    r=0
    for b in range(8): r|=((v>>b)&1)<<(2*b)
    return r
P=[part(i) for i in range(256)]
if __name__=='__main__':
    rom=open(sys.argv[1],'rb'); out=sys.argv[2]
    d=melt(0x21e7c60,1592000)
    print('unpacked',hex(len(d)*2))
    import array; array.array('H',d).tofile(open(out+'/sel.bin','wb'))
