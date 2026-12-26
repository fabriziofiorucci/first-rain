#!/usr/bin/env python3
"""Refuse a build that reads or writes a word at an odd absolute address.

GCC for the 68000 sometimes narrows a 32-bit load to a misaligned 16-bit one.
Reads the output of objdump -d on standard input.
"""
import re
import sys

bad = [line.rstrip() for line in sys.stdin
       if re.search(r"\t(move|movea|movem|add|sub|cmp|tst|and|or|clr|neg|adda|suba)[aiq]?[wl] ", line)
       and re.search(r"(?<![#0-9a-f])[0-9a-f]*[13579bdf] <", line.split("%pc")[0])]
if bad:
    print("misaligned accesses:", *bad, sep="\n")
    sys.exit(1)
