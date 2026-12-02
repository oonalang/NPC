package com.android.support;

import android.app.Activity;
import android.content.Intent;
import android.util.Log;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.IOException;
import java.security.GeneralSecurityException;
import java.util.List;
import javax.net.ssl.HttpsURLConnection;

public class MainActivity extends Activity {
    private static final String[] GAME_ACTIVITIES = {
        "com.garena.game.codm.MainActivity",
        "com.garena.game.codm.CODMainActivity",
        "com.tencent.tmgp.cod.CODMainActivity",
        "com.activision.callofduty.shooter.MainActivity",
        "com.activision.callofduty.shooter.CODMainActivity"
    };

    private static final String TAG = "EthnirLauncher";
    public boolean hasLaunched = false;
    private boolean loading;
    private ReleaseUi ui;
    private final Handler panelHandler = new Handler(Looper.getMainLooper());
    private boolean resumed, presentationEnabled = true, presentationLoading;
    private List<OnlineRelease> currentReleases;
    private PanelPresentation presentation = PanelPresentation.EMPTY;
    private final Runnable panelTick = new Runnable() {
        @Override public void run() {
            if (!resumed || isFinishing() || isDestroyed()) return;
            refreshPresentation();
            panelHandler.postDelayed(this, 30000L);
        }
    };

    @Override protected void onCreate(Bundle state) {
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
        presentationEnabled = true;
        currentReleases = null;
        refreshPresentation();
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
        resumed = true;
        panelHandler.removeCallbacks(panelTick);
        panelHandler.post(panelTick);
    }

    @Override protected void onPause() {
        resumed = false;
        panelHandler.removeCallbacks(panelTick);
        if (ui != null) ui.setResumed(false);
        super.onPause();
    }

    @Override protected void onDestroy() {
        resumed = false;
        presentationEnabled = false;
        panelHandler.removeCallbacks(panelTick);
        if (ui != null) ui.dispose();
        super.onDestroy();
    }

    private final class CatalogTask extends AsyncTask<Void,Void,List<OnlineRelease>> {
        private String error;
        @Override protected void onPreExecute() { ui.showProgress("Checking published editions…", null, 0); }
        @Override protected List<OnlineRelease> doInBackground(Void... unused) {
            try { return OnlineRelease.catalog(); }
            catch (Exception failure) { error = OnlineRelease.describe(failure); return null; }
        }
        @Override protected void onPostExecute(final List<OnlineRelease> releases) {
            ui.dismiss();
            loading = false;
            if (isFinishing() || isDestroyed()) return;
            if (releases == null) { showFailure("Release catalog unavailable", error); return; }
            currentReleases = releases;
            renderCatalog();

        }
    }

    private void refreshPresentation() {
        if (!presentationEnabled || presentationLoading || isFinishing() || isDestroyed()) return;
        presentationLoading = true;
        new PresentationTask().executeOnExecutor(AsyncTask.THREAD_POOL_EXECUTOR);
    }

    private final class PresentationTask extends AsyncTask<Void,Void,PanelPresentation> {
        @Override protected PanelPresentation doInBackground(Void... unused) {
            try { return PanelPresentation.fetch(); }
            catch (Exception failure) {
                Log.w(TAG, "Panel presentation unavailable", failure);
                return null;
            }
        }

        @Override protected void onPostExecute(PanelPresentation next) {
            presentationLoading = false;
            if (next == null || !presentationEnabled || isFinishing() || isDestroyed()) return;
            if (next.revision.equals(presentation.revision)) return;
            presentation = next;
            ui.setVideoUrl(next.videoUrl);
            if (!loading && currentReleases != null) renderCatalog();
        }
    }

    private void renderCatalog() {
        if (currentReleases == null || !presentationEnabled || loading || isFinishing() || isDestroyed()) return;
        if (currentReleases.isEmpty() && presentation.categories.isEmpty()) {
            showFailure("No editions published", "Upload a library in the ETHNIR panel and retry.");
            return;
        }
        ui.showCatalog(currentReleases, presentation.categories, new ReleaseUi.Selection() {
            @Override public void choose(OnlineRelease selected) {
                if (loading || isFinishing() || isDestroyed()) return;
                if (!selected.active()) { showCatalog(); return; }
                presentationEnabled = false;
                loading = true;
                new FileDownloadTask(selected).execute();
            }
        }, refreshAction(), closeAction());
    }

    private String gameActivity() {
        for (String candidate : GAME_ACTIVITIES) {
            if (resolves(candidate)) return candidate;
        }
        try {
            PackageInfo info = getPackageManager().getPackageInfo(getPackageName(), PackageManager.GET_ACTIVITIES);
            if (info.activities == null) return null;
            for (ActivityInfo activity : info.activities) {
                String name = activity.name;
                if (name == null || name.equals(MainActivity.class.getName()) || !name.endsWith("MainActivity")) continue;
                if (resolves(name)) return name;
            }
        } catch (Exception ignored) {
        }
        return null;
    }

    private static boolean resolves(String className) {
        try {
            Class.forName(className);
            return true;
        } catch (Throwable missing) {
            return false;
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
                if (release.hasVerifiableMetadata() && release.matches(library)) return true;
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
                String game=gameActivity();
                if (game==null) throw new ClassNotFoundException("Game activity");
                if (Build.VERSION.SDK_INT>=23 && !Settings.canDrawOverlays(MainActivity.this)) {
                    startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION, Uri.parse("package:"+getPackageName())));
                }
                Log.i(TAG, "Loading verified edition " + release.edition);
                System.load(library.getAbsolutePath());
                Log.i(TAG, "Native load returned; starting activity");
                startActivity(new Intent(MainActivity.this,Class.forName(game)));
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
