package com.android.support;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.security.GeneralSecurityException;
import javax.net.ssl.HttpsURLConnection;

/** One verified cache per edition; partial downloads never replace a working library. */
final class LibraryStore {
    interface Progress { void update(int percent); }

    static File library(File files, OnlineRelease release) {
        return new File(new File(new File(files, "libraries"), release.name), release.name);
    }

    static File prepare(File files, OnlineRelease release, Progress progress) throws Exception {
        release.requireCurrentActive();
        File library = library(files, release);
        if (release.matches(library)) return library;
        File directory = library.getParentFile();
        if (!directory.isDirectory() && !directory.mkdirs()) throw new IOException("Cannot create library storage");
        File pending = File.createTempFile("download-", ".new", directory);
        try {
            HttpsURLConnection binary = OnlineRelease.open(release.downloadUrl);
            try {
                try (InputStream input = binary.getInputStream();
                     FileOutputStream output = new FileOutputStream(pending)) {
                    // Android requires downloaded code to be read-only before writing its contents.
                    if (!pending.setReadOnly()) throw new IOException("Cannot protect download");
                    byte[] buffer = new byte[16384];
                    long count = 0;
                    int read;
                    while ((read = input.read(buffer)) != -1) {
                        checkCancelled();
                        count += read;
                        if (count > release.length) throw new IOException("Library larger than allowed");
                        output.write(buffer, 0, read);
                        progress.update((int) (count * 100L / release.length));
                    }
                    output.getFD().sync();
                }
            } finally { binary.disconnect(); }
            checkCancelled();
            if (!release.matches(pending)) throw new GeneralSecurityException("Library integrity mismatch");
            release.requireCurrentActive();
            checkCancelled();
            if (!pending.renameTo(library)) throw new IOException("Cannot install verified library");
            return library;
        } finally {
            if (pending.exists()) pending.delete();
        }
    }

    private static void checkCancelled() throws IOException {
        if (Thread.currentThread().isInterrupted()) throw new IOException("Download cancelled");
    }

    private LibraryStore() {}
}
