#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent synthetic PCM fixture reference for streaming radio tests.
Optional 48 kHz causal FIR uses direct convolution, not C state/ring code."""
import argparse
import math
from pathlib import Path
import struct

def nearest(n,d):
    return (-1 if n<0 else 1)*((abs(n)+d//2)//d)

def filter48(pcm,channels):
    mid=15;N=31;fc=20500
    coeff=[(2*fc/48000 if k==mid else math.sin(2*math.pi*fc/48000*(k-mid))/(math.pi*(k-mid)))*(.54-.46*math.cos(2*math.pi*k/(N-1))) for k in range(N)]
    total=sum(coeff)
    q=[round(x/total*32768) for x in coeff];q[mid]+=32768-sum(q)
    frames=len(pcm)//channels
    out=[]
    for frame in range(frames):
        for ch in range(channels):
            value=nearest(sum(q[k]*pcm[max(0,frame-k)*channels+ch] for k in range(N)),32768)
            out.append(max(-32768,min(32767,value)))
    return out

def main():
    a=argparse.ArgumentParser()
    a.add_argument("raw",type=Path);a.add_argument("output",type=Path)
    a.add_argument("rate",type=int);a.add_argument("channels",type=int,choices=(1,2))
    a.add_argument("--aa",action="store_true")
    x=a.parse_args()
    data=x.raw.read_bytes();pcm=struct.unpack("<"+"h"*(len(data)//2),data)
    assert len(pcm)%x.channels==0
    if x.aa and x.rate==48000:pcm=filter48(pcm,x.channels)
    frames=len(pcm)//x.channels;out=[]
    for i in range((frames*44100+x.rate-1)//x.rate):
        at,frac=divmod(i*x.rate,44100)
        for ch in range(2):
            c=min(ch,x.channels-1)
            a,b=pcm[at*x.channels+c],pcm[min(at+1,frames-1)*x.channels+c]
            out.append(a+nearest((b-a)*frac,44100))
    x.output.write_bytes(struct.pack("<"+"h"*len(out),*out))
    print(f"Independent reference: {len(out)//2} frames; 48k filter {'on' if x.aa and x.rate==48000 else 'off'}")

if __name__=="__main__":main()
