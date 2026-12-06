#!/usr/bin/env python3
"""Static PS1 ELF heap/stack budget guard, not a runtime stack watermark."""
import argparse
from pathlib import Path

# CdSearchFile retains a 2 KiB path table and 4 KiB root directory in the
# SDK heap above _end. The title renderer's recursive near clipping reached
# over 5 KiB below the stack top and corrupted that directory in an ELF with
# 8,836 bytes free. Reserve both budgets, with additional stack margin.
MIN_RESIDENT_FREE = 16 * 1024

def main():
    p=argparse.ArgumentParser()
    p.add_argument("symbols",type=Path)
    p.add_argument("--minimum",type=int,default=MIN_RESIDENT_FREE)
    args=p.parse_args()
    values=[]
    for line in args.symbols.read_text().splitlines():
        fields=line.split()
        if len(fields)>=3 and fields[-1]=="_end":
            values.append(int(fields[0],16)&0x1fffffff)
    if len(values)!=1:
        raise SystemExit("Expected exactly one ELF _end symbol")
    end=values[0]
    free=0x200000-end
    print(f"PS1 resident end: 0x{end:06x}; free for SDK heap and CPU stack: {free} bytes")
    if end<0x10000 or free<args.minimum:
        raise SystemExit(f"Insufficient SDK heap/stack headroom: {free} bytes < {args.minimum}")

if __name__=="__main__": main()
