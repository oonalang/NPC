package com.android.support;

import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.Files;

public final class NativeLibraryTest {
    private static final String[] ARM64 = {"arm64-v8a", "armeabi-v7a"};
    private static byte[] elf(int alignment) {
        byte[] bytes = new byte[0x9000];
        ByteBuffer b = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);
        b.putInt(0, 0x464c457f); b.put(4, (byte)2); b.put(5, (byte)1); b.put(6, (byte)1);
        b.putShort(16, (short)3); b.putShort(18, (short)183); b.putInt(20, 1);
        b.putLong(32, 64); b.putShort(52, (short)64); b.putShort(54, (short)56); b.putShort(56, (short)2);
        for (int i = 0; i < 2; ++i) {
            int at = 64 + i * 56;
            b.putInt(at, 1); b.putInt(at + 4, i == 0 ? 5 : 6);
            b.putLong(at + 8, (long)i * alignment); b.putLong(at + 16, (long)i * alignment * 2);
            b.putLong(at + 32, 4096); b.putLong(at + 40, 4096); b.putLong(at + 48, alignment);
        }
        return bytes;
    }
    private static void rejected(File file, long page, boolean process64, String[] abis) throws Exception {
        try {
            NativeLibrary.requireCompatible(file, page, process64, abis);
            throw new AssertionError("Incompatible library accepted");
        } catch (IOException expected) {
            if (expected.getMessage() == null || expected.getMessage().isEmpty()) throw new AssertionError("Missing explanation");
        }
    }
    public static void main(String[] args) throws Exception {
        File file = File.createTempFile("npc-native-", ".so");
        try {
            Files.write(file.toPath(), elf(16384));
            NativeLibrary.requireCompatible(file, 4096, true, ARM64);
            NativeLibrary.requireCompatible(file, 16384, true, ARM64);
            rejected(file, 16384, false, ARM64);
            rejected(file, 16384, true, new String[]{"armeabi-v7a"});
            rejected(file, 16384, true, new String[]{"x86_64"});
            rejected(file, -1, true, ARM64);
            rejected(file, 12288, true, ARM64);
            Files.write(file.toPath(), elf(4096));
            NativeLibrary.requireCompatible(file, 4096, true, ARM64);
            rejected(file, 16384, true, ARM64);
            for (int field : new int[]{0, 4, 5, 6, 16, 18, 20, 32, 52, 54, 56}) {
                byte[] changed = elf(16384);
                changed[field] ^= 0x40;
                if (field == 56) changed[field] = 0;
                Files.write(file.toPath(), changed);
                rejected(file, 16384, true, ARM64);
            }
            for (int field : new int[]{8, 16, 32, 40, 48}) {
                byte[] changed = elf(16384);
                ByteBuffer b = ByteBuffer.wrap(changed).order(ByteOrder.LITTLE_ENDIAN);
                b.putLong(120 + field, field == 16 ? 0x9000 : Long.MAX_VALUE);
                Files.write(file.toPath(), changed);
                rejected(file, 16384, true, ARM64);
            }
            Files.write(file.toPath(), new byte[20]);
            rejected(file, 16384, true, ARM64);
            for (String actual : args) NativeLibrary.requireCompatible(new File(actual), 16384, true, ARM64);
            System.out.println("Native preflight: valid 4/16 KB ELF files, 16 KB alignment, process ABI, corrupt headers, bounds and truncation passed");
        } finally { file.delete(); }
    }
}
