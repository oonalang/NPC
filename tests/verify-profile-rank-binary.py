#!/usr/bin/env python3
"""Check rank lookup ABI, singleton references and native rank displays in the ELF."""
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
        # Reward display builder, historical-best getters and visual IsGot tests.
        0x62F36C0: "ff 03 02 d1 fd 7b 02 a9 fc 6f 03 a9 fa 67 04 a9",
        0x7CB4FA8: "00 a0 40 b9 c0 03 5f d6 00 a4 40 b9 c0 03 5f d6",
        0x814A018: "18 2b 40 b9 00 03 00 b4 1f 03 14 6b 62 03 40 f9 e1 c7 9f 1a 33 0d 66 95",
        0xA2FC2C4: "18 27 40 b9 00 03 00 b4 1f 03 14 6b 62 03 40 f9 e1 c7 9f 1a 88 44 df 94",
        0x62F42D4: "e0 03 13 aa e1 03 14 aa e2 03 15 2a 23 00 80 52 e4 03 1f aa 27 6a 58 95",
        # MP lobby creation passes native entrance, type and callback.
        0x5FA1FDC: "60 72 41 f9 e0 03 00 b4 e1 03 1f aa ca 70 21 94",
        0x5FA203C: "e0 03 14 aa e2 03 16 aa 21 00 80 52 f4 4f 42 a9 e3 03 1f aa f6 57 41 a9 fe 07 43 f8 36 f8 4a 14",
        # Native model tab getter keeps type in w1 and tab in w2.
        0xABA93D8: "f3 03 02 2a f5 03 01 2a",
        0xABA93E4: "f4 03 00 aa",
        # Initial native list display wraps only the own-row category context.
        0xABD8E44: "ea 0f 1c fc e9 23 01 6d fe 57 02 a9 f4 4f 03 a9",
        # Own-row source chain: protocol/view, then my_rank_info.
        0xABD90C0: "75 52 40 f9 74 4a 40 f9",
        0xABD90D0: "b5 16 40 f9",
        # Own-row setter preserves info and tab in x1/x2, renders isMyRank=true.
        0xB8E36D8: "f3 03 02 aa f4 03 01 aa",
        0xB8E37F4: "e0 03 15 aa e1 03 14 aa e3 03 13 aa 22 00 80 52",
        # Multiplayer also forwards to the alternate room card's refresh.
        0x5FA21BC: "e0 03 14 aa e1 03 16 aa e2 03 1f aa 50 ed 8b 94 e0 03 14 aa f4 4f 42 a9 f6 57 41 a9 e1 03 1f aa fe 07 43 f8 1d ec 8b 14",
        # Room nameplate ABI, cached live owners, local UID, MP/BR rank/score.
        0x5F63AF8: "f5 03 06 2a f8 03 05 2a 48 83 77 39 f7 03 04 2a f9 03 03 aa f6 03 02 2a f4 03 01 aa f3 03 00 aa",
        0x5F63B8C: "77 5a 03 b9 77 42 08 91 e0 03 17 aa 74 0a 01 f9 72 31 52 97 60 62 08 91 79 0e 01 f9 6f 31 52 97 b9 53 04 f0 08 03 00 12 39 e3 47 f9 68 62 0c 39 75 26 02 b9",
        0x5F63CE8: "88 da 40 f9",
        0x5F646B4: "99 9e 40 b9",
        0x5F648B8: "9c 72 40 b9",
        0x5F64140: "99 c2 40 b9",
        0x5F64450: "9c 2a 40 b9",
        # Native name allocator reads length from w1. Encoding.GetBytes keeps
        # the string in x1 and encoding instance in x0.
        0x51B8078: "e0 03 01 2a d1 85 89 17",
        0x5292D10: "f4 03 01 aa f3 03 00 aa",
        # The full nameplate FX helper preserves both timestamp arguments,
        # then compares now < expiry in its non-hotfix path.
        0xAA06B48: "fe 57 be a9 f4 4f 01 a9 f5 03 00 aa 80 09 82 52 f3 03 02 aa f4 03 01 aa",
        0xAA06B94: "9f 02 13 eb f4 4f 41 a9 e0 27 9f 1a fe 57 c2 a8 c0 03 5f d6",
        # A managed reference store passes the field address to the native
        # GC write barrier. MemberwiseClone is called, never hooked.
        0x5F65514: "80 02 00 f9 e0 03 14 aa 12 2b 52 97",
        0x516BC24: "0e 46 8b 17",
        # Native SZArray allocation takes the live array class in x0 and
        # capacity in w1, calculates element bytes and stores length at +0x18.
        0x5292DD4: "e0 03 17 aa e1 03 15 2a f0 1c 86 97",
        0x341A1A8: "f4 03 01 2a f3 03 00 aa 9a f9 fd 97",
        0x341A1C8: "e0 03 13 aa 94 56 fe 97 08 04 80 52 15 20 14 1b",
        0x341A244: "d4 1a 00 b9",
        # Results normally suppress a real streak below 2. SetData preserves
        # count/mode/room/bonus registers and writes separate native fields.
        0xB864828: "c8 7a 44 b9 1f 09 00 71 c3 17 00 54",
        0xB5A5324: "f4 03 04 2a 60 00 a0 72 f6 03 03 2a f3 03 02 2a f7 03 01 2a",
        0xB5A537C: "c8 02 00 12 b7 a2 00 b9 e0 03 15 aa a8 92 02 39 b4 4e 15 29",
        # Icon text reads m_WinningCount +0xA0. The native BR path supplies
        # module 6. SetEasyListData's body remains unreadable.
        0xB5A54E8: "94 7e 40 f9 73 a2 40 b9",
        0xB875E90: "a1 7a 44 b9 e0 03 14 aa c2 00 80 52",
        # Row parameter renderer reads the BR/MP expiry and compares it with
        # the native timestamp before selecting the seasonal icon variant.
        0xABB28D0: "9a 66 40 f9",
        0xABB2A98: "9a 5a 40 f9",
        0xABB2AB0: "1f 03 1a eb c2 01 00 54",
        # MP and BR paths pass the record score to the 10K icon helper.
        0xABB2B68: "e3 23 00 91 e0 03 16 aa e1 03 14 2a 22 00 80 52 45 00 00 14",
        0xABB2C7C: "e3 23 00 91 e0 03 16 aa e1 03 14 2a 42 00 80 52 24 00 80 52 e5 03 1f aa 36 00 80 52 69 df dc 96",
        # Singleton uses x1 as MethodInfo.
        0xD616718: "f3 03 01 aa",
    }
    for address, hex_bytes in checks.items():
        expected = bytes.fromhex(hex_bytes)
        if read(address, len(expected)) != expected:
            raise ValueError(f"Rank display instruction differs at {address:#x}")
    # ADRP page targets plus scaled LDR offsets used by LiveManager.
    assert (0x62EC000 + 144662528 + 984) == 0xECE23D8
    assert (0x62EC000 + 141795328 + 832) == 0xEA26340
    for address in [0xECE23D8, 0xEA26340]:
        read(address, 8)
print("Verified MP/BR score and season registers, singleton MethodInfo argument, metadata references, reward display, lobby call and self-row anchors.")
print("Verified managed-name ABI, nameplate FX eligibility, array allocation/reference barrier, native streak threshold, renderer count field and BR mode.")
print("Phone rendering and runtime asset loading still require device verification.")
