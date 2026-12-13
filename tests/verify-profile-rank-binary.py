#!/usr/bin/env python3
"""Check rank lookup ABI and singleton metadata references in the supplied ELF."""
import argparse
import mmap
import struct

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("library")
args = parser.parse_args()
with open(args.library, "rb") as file, mmap.mmap(file.fileno(), 0, access=mmap.ACCESS_READ) as elf:
    assert elf[:6] == b"\x7fELF\x02\x01"
    offset = struct.unpack_from("<Q", elf, 32)[0]
    size, count = struct.unpack_from("<HH", elf, 54)
    segments = [struct.unpack_from("<IIQQQQQQ", elf, offset + i * size) for i in range(count)]

    def read(address, length):
        for kind, _, start, virtual, _, file_size, _, _ in segments:
            if kind == 1 and virtual <= address and address + length <= virtual + file_size:
                return elf[start + address - virtual:start + address - virtual + length]
        raise ValueError(f"Unmapped address {address:#x}")

    checks = {
        # mov w19,w2; mov w20,w1. Score is w1, season is w2.
        0x8149238: "f3 03 02 2a f4 03 01 2a",
        0xA2FB488: "f3 03 02 2a f4 03 01 2a",
        # Native detail accessor metadata initialization and generic singleton.
        0x62EC7EC: "a8 4f 04 d0 08 ed 41 f9 00 01 40 b9 3e 3e 42 97",
        0x62EC80C: "c8 39 04 d0 08 a1 41 f9 01 01 40 f9 bc a7 cc 95",
        # Singleton uses x1 as MethodInfo.
        0xD616718: "f3 03 01 aa",
    }
    for address, hex_bytes in checks.items():
        expected = bytes.fromhex(hex_bytes)
        if read(address, len(expected)) != expected:
            raise ValueError(f"Rank ABI or singleton reference differs at {address:#x}")
    # ADRP page targets plus scaled LDR offsets used by LiveManager.
    assert (0x62EC000 + 144662528 + 984) == 0xECE23D8
    assert (0x62EC000 + 141795328 + 832) == 0xEA26340
    for address in [0xECE23D8, 0xEA26340]:
        read(address, 8)
print("Verified MP/BR score and season registers, singleton MethodInfo argument, and metadata references.")
print("Phone rendering and runtime asset loading still require device verification.")
