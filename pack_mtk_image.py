#!/usr/bin/env python3
"""Wrap a zImage with the MTK mkimage 'KERNEL' header, matching the format
used by MT6572 boot.img kernel payloads (magic 0x58881688 + size + name)."""
import struct
import sys

src, dst = sys.argv[1], sys.argv[2]
z = open(src, 'rb').read()
out = b'\x88\x16\x88\x58' + struct.pack('>I', len(z)) + b'KERNEL\x00\x00'
pad = (16 - (len(z) % 16)) % 16
out += z + b'\x00' * pad
open(dst, 'wb').write(out)
print('zImage=%d bytes -> wrapped=%d bytes' % (len(z), len(out)))
