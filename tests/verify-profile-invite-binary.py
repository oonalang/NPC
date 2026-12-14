#!/usr/bin/env python3
"""Verify the invite UI ABI and read-only native config anchors in the matching ELF."""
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
        raise ValueError(f"Unmapped invite anchor {address:#x}")

    anchors = {
        0x6119ADC: "ff 83 05 d1 eb 2b 0e 6d e9 23 0f 6d fd 7b 10 a9",
        0x6127094: "ff 83 01 d1 ea 0b 00 fd e9 a3 01 6d fe 17 00 f9",
        0x61387A0: "fe 5f bd a9 f6 57 01 a9 f4 4f 02 a9 f6 03 00 aa",
        0x613A370: "fe 5f bd a9 f6 57 01 a9 f4 4f 02 a9 37 9b 04 d0",
        # Filter.Configure retains scroll, broadcast, panel and message arguments.
        0x61387B4: "f3 03 04 aa 40 00 a0 72 f7 03 03 2a f4 03 02 aa f5 03 01 aa",
        # Private UI limit setter receives config in x3, sprite x2 and label x1.
        0x613A380: "f4 03 03 aa f3 03 02 aa e8 ee 67 39 f5 03 01 aa",
        # Native invitation presentation uses SafeSetLabel/SafeSetSpriteNameAuto
        # with a retained static first argument and the two icon fields.
        0x612ADD8: "61 8e 40 f9 e0 03 1f aa e2 03 15 aa e3 03 1f aa 5f e5 fe 97",
        0x612ADEC: "61 92 40 f9 e0 03 1f aa e2 03 14 aa e3 03 1f aa 01 54 fe 97",
        # Read-only type reference and static Instance location, followed by
        # the two standard-range config reads. No predicate is patched.
        0xB6FC45C: "17 97 01 90 f7 86 40 f9 e0 02 40 f9",
        0xB6FC480: "08 3c 40 f9 a0 d6 40 f9 15 01 40 f9",
        0xB6FC4AC: "e0 03 15 aa e1 03 16 2a e2 03 1f aa 2b ef 16 97",
        0xB6FC4C0: "08 4c 40 b9 88 02 00 b9 08 50 40 b9 68 02 00 b9",
        # Sprite getter is called, not hooked. Native full rank name combines
        # the localized name with the subdivision at +0x70.
        0xCF27E80: "00 d8 40 f9 c0 03 5f d6",
        0x81491AC: "61 2e 40 f9",
        0x81491C8: "73 3a 40 f9",
        # Lookup by level retains level in w1 and season in w2.
        0x8149348: "f3 03 02 2a f4 03 01 2a",
    }
    for address, hex_bytes in anchors.items():
        expected = bytes.fromhex(hex_bytes)
        if read(address, len(expected)) != expected:
            raise ValueError(f"Invite UI instruction differs at {address:#x}")
    assert (0xB6FC000 + 53346304 + 264) == 0xE9DC108
    read(0xE9DC108, 8)
print("Verified invite callback ABIs, native text/sprite setters, localized subdivisions and standard-range/singleton read anchors.")
print("Real season-table values and phone rendering still require device verification.")
