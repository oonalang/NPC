package com.android.support;

import android.app.Activity;
import android.content.Intent;
import android.content.res.Resources;
import android.util.Log;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.IOException;
import java.security.GeneralSecurityException;
import javax.net.ssl.HttpsURLConnection;

public class MainActivity extends Activity {

    private void verifyNativeRuntime(File library) throws Exception {
        final long pageSize = android.system.Os.sysconf(android.system.OsConstants._SC_PAGESIZE);
        final boolean process64 = Build.VERSION.SDK_INT >= 23 ? android.os.Process.is64Bit()
            : System.getProperty("os.arch", "").contains("64");
        android.util.Log.i("EthnirLauncher", "Native preflight: SDK=" + Build.VERSION.SDK_INT
            + " page_size=" + pageSize + " process64=" + process64
            + " ABIs=" + java.util.Arrays.toString(Build.SUPPORTED_ABIS));
        NativeLibrary.requireCompatible(library, pageSize, process64, Build.SUPPORTED_ABIS);
    }

    private static final String TAG = "EthnirLauncher";
    public boolean hasLaunched = false;
    private boolean loading;
    private ReleaseUi ui;

    @Override protected void onCreate(Bundle state) {
        Log.i(TAG, "Launcher entry. SDK=" + Build.VERSION.SDK_INT);
        // A merged APK can supply an incompatible theme. Replace its attributes before creating the window.
        Resources.Theme launcherTheme = getResources().newTheme();
        launcherTheme.applyStyle(android.R.style.Theme_Material_NoActionBar, true);
        getTheme().setTo(launcherTheme);
        super.onCreate(state);
        ui = new ReleaseUi(this);
        if (hasLaunched) return;
        hasLaunched = true;
        Log.i(TAG, "Catalog launcher started; SDK=" + Build.VERSION.SDK_INT);
        showCatalog();
    }

    private void showCatalog() {
        if (loading || isFinishing() || isDestroyed()) return;
        loading = true;
        new CatalogTask().execute();
    }

    private Runnable closeAction() {
        return new Runnable() {
            @Override public void run() { finish(); }
        };
    }

    private Runnable refreshAction() {
        return new Runnable() {
            @Override public void run() { showCatalog(); }
        };
    }

    private void showFailure(String title, String message) {
        if (isFinishing() || isDestroyed()) return;
        ui.showError(title, message, refreshAction(), closeAction());
    }

    @Override public void onBackPressed() {
        if (ui == null || !ui.handleBack()) super.onBackPressed();
    }

    @Override protected void onResume() {
        super.onResume();
        if (ui != null) ui.setResumed(true);
    }

    @Override protected void onPause() {
        if (ui != null) ui.setResumed(false);
        super.onPause();
    }

    @Override protected void onDestroy() {
        if (ui != null) ui.dispose();
        super.onDestroy();
    }

    private final class CatalogTask extends AsyncTask<Void,Void,OnlineRelease.Catalog> {
        private String error;
        @Override protected void onPreExecute() { ui.showProgress("Checking published editions…", null, 0); }
        @Override protected OnlineRelease.Catalog doInBackground(Void... unused) {
            try { return OnlineRelease.fetchCatalog(); }
            catch (Exception failure) { error = OnlineRelease.describe(failure); return null; }
        }
        @Override protected void onPostExecute(OnlineRelease.Catalog catalog) {
            ui.dismiss();
            loading = false;
            if (isFinishing() || isDestroyed()) return;
            if (catalog == null) { showFailure("Release catalog unavailable", error); return; }
            if (catalog.releases.isEmpty()) { showFailure("No editions published", "Upload a library in the ETHNIR panel and retry."); return; }
            ui.setVideoUrl(catalog.videoUrl);
            ui.showCatalog(catalog.releases, new ReleaseUi.Selection() {
                @Override public void choose(OnlineRelease selected) {
                    if (loading || isFinishing() || isDestroyed()) return;
                    if (!selected.active()) { showCatalog(); return; }
                    loading=true;
                    new FileDownloadTask(selected).execute();
                }
            }, refreshAction(), closeAction());
        }
    }

    private final class FileDownloadTask extends AsyncTask<Void,Integer,Boolean> {
        private final OnlineRelease release;
        private File library;
        private String error = "Official build verification failed.";
        FileDownloadTask(OnlineRelease release) { this.release=release; }

        @Override protected void onPreExecute() { ui.showProgress("Verifying release…", release.label, release.length); }
        @Override protected Boolean doInBackground(Void... unused) {
            File pending=null;
            try {
                release.requireCurrentActive();
                library=new File(getFilesDir(),release.name);
                if (release.matches(library)) return true;
                pending=new File(getFilesDir(),release.name+".new");
                if (pending.exists() && !pending.delete()) throw new IOException("Cannot prepare download");
                HttpsURLConnection binary=OnlineRelease.open(release.downloadUrl);
                try {
                    try (InputStream input=binary.getInputStream(); FileOutputStream output=new FileOutputStream(pending)) {
                        if (!pending.setReadOnly()) throw new IOException("Cannot protect download");
                        byte[] buffer=new byte[16384];
                        long count=0;
                        int read;
                        int lastPercent=-1;
                        while ((read=input.read(buffer))!=-1) {
                            count+=read;
                            if (count>release.length) throw new IOException("Library too large");
                            output.write(buffer,0,read);
                            int percent=(int)(count*100/release.length);
                            if (percent!=lastPercent) {
                                lastPercent=percent;
                                publishProgress(percent, (int)count);
                            }
                        }
                        output.getFD().sync();
                    }
                } finally { binary.disconnect(); }
                if (!release.matches(pending)) throw new GeneralSecurityException("Library digest rejected");
                release.requireCurrentActive();
                if (!pending.renameTo(library)) throw new IOException("Cannot install verified library");
                return true;
            } catch (Exception failure) { error=OnlineRelease.describe(failure); }
            finally { if (pending!=null && pending.exists()) pending.delete(); }
            return false;
        }
        @Override protected void onProgressUpdate(Integer... values) {
            ui.updateProgress(values[0] == 100 ? "Verifying download…" : "Downloading release…",
                values[0], values[1], release.length);
        }
        @Override protected void onPostExecute(Boolean result) {
            ui.dismiss();
            if (isFinishing() || isDestroyed()) { loading=false; return; }
            if (!result) { loading=false; showFailure("Download failed",error); return; }
            try {
                if (library==null || !release.matches(library)) throw new GeneralSecurityException("Unverified library");
                String game=GameActivityResolver.resolve(MainActivity.this, null);
                Log.i(TAG, "Loading verified edition " + release.edition);
                verifyNativeRuntime(library);
                NativeLibrary.loadOnce(library, release.downloadUrl);
                Log.i(TAG, "Native load returned; starting activity");
                startActivity(new Intent().setClassName(MainActivity.this, game));
            } catch (Exception failure) {
                launchFailure(failure);
            } catch (LinkageError failure) {
                launchFailure(failure);
            }
        }
        private void launchFailure(Throwable failure) {
            Log.e(TAG, "Launch failed", failure);
            String detail = failure.getMessage();
            ui.showError("Unable to launch",
                failure.getClass().getSimpleName() + (detail == null ? "" : ": " + detail)
                + "\nClose and restart before choosing another edition.", null, closeAction());
        }
    }
}
