#!/usr/bin/env python3
"""pack.py nuttx.bin outdir: write image.h and the two data parts (dressed as .f3a so the phone app can send them)."""
import struct, sys, zlib
data = open(sys.argv[1], "rb").read(); out = sys.argv[2]
part = (len(data) + 1) // 2 & ~3
assert max(part, len(data) - part) + 64 <= 60000, "image too big for two parts"
open(out + "/image.h", "w").write("#define IMG_SIZE %du\n#define IMG_CRC 0x%08xu\n#define PART %du\n" % (len(data), zlib.crc32(data), part))
for i, chunk in enumerate((data[:part], data[part:]), 1):
    head = struct.pack("<4sHHIIIIII", b"F3A1", 1, 0, 0, 0, 0, zlib.crc32(chunk), 0, 0) + ((b"NX dados %d" % i).ljust(16, b"\0")) * 2   # image size 0: the host refuses to run it
    open(out + "/nxdata%d.f3a" % i, "wb").write(head + chunk)
