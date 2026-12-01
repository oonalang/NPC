package com.android.support;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

final class NativeLibrary {
    private static boolean loadAttempted;
    private static String loadedRelease;

    static synchronized void loadOnce(File library, String releaseIdentity) {
        if (releaseIdentity.equals(loadedRelease)) return;
        if (loadAttempted) {
            throw new IllegalStateException(loadedRelease == null
                ? "Restart the app after the previous native load failed."
                : "Restart the app before switching editions or loading a new release.");
        }
        loadAttempted = true;
        System.load(library.getAbsolutePath());
        loadedRelease = releaseIdentity;
    }

    static void requireCompatible(File library, long pageSize, boolean process64, String[] abis) throws IOException {
        boolean arm64 = false;
        if (abis != null) for (String abi : abis) if ("arm64-v8a".equals(abi)) arm64 = true;
        if (!process64 || !arm64)
            throw new IOException("This edition requires a 64-bit ARM Android process. A 32-bit or incompatible virtual container cannot load it.");
        if (pageSize < 4096 || pageSize > 65536 || (pageSize & (pageSize - 1)) != 0)
            throw new IOException("Cannot determine this Android environment's native page size.");
        try (RandomAccessFile input = new RandomAccessFile(library, "r")) {
            long length = input.length();
            if (length < 64) throw malformed();
            byte[] bytes = new byte[64];
            input.readFully(bytes);
            ByteBuffer header = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);
            if (header.getInt(0) != 0x464c457f || bytes[4] != 2 || bytes[5] != 1 || bytes[6] != 1 ||
                header.getShort(16) != 3 || header.getShort(18) != 183 || header.getInt(20) != 1 ||
                (header.getShort(52) & 0xffff) != 64) throw malformed();
            long table = header.getLong(32);
            int stride = header.getShort(54) & 0xffff;
            int count = header.getShort(56) & 0xffff;
            if (table < 64 || stride != 56 || count == 0 || count > 1024 ||
                table > length - (long)stride * count) throw malformed();
            byte[] entry = new byte[56];
            ByteBuffer segment = ByteBuffer.wrap(entry).order(ByteOrder.LITTLE_ENDIAN);
            int loads = 0;
            boolean executable = false;
            for (int index = 0; index < count; ++index) {
                input.seek(table + (long)index * stride);
                input.readFully(entry);
                if (segment.getInt(0) != 1) continue;
                ++loads;
                long offset = segment.getLong(8), address = segment.getLong(16);
                long fileSize = segment.getLong(32), memorySize = segment.getLong(40), alignment = segment.getLong(48);
                if (offset < 0 || address < 0 || fileSize < 0 || memorySize < fileSize || memorySize > Long.MAX_VALUE - address ||
                    offset > length - fileSize || alignment < 1 || (alignment & (alignment - 1)) != 0)
                    throw malformed();
                if (alignment < pageSize || offset % pageSize != address % pageSize)
                    throw new IOException("This native library is incompatible with " + (pageSize / 1024)
                        + " KB memory pages. Publish a rebuilt edition compatible with this page size, then refresh the launcher.");
                executable |= (segment.getInt(4) & 1) != 0;
            }
            if (loads == 0 || !executable) throw malformed();
        }
    }

    private static IOException malformed() {
        return new IOException("The verified download is not a valid ARM64 shared library. Publish a rebuilt edition.");
    }
}
