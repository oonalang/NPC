package com.android.support;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.res.Resources;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.security.GeneralSecurityException;
import java.util.List;
import javax.net.ssl.HttpsURLConnection;

public class MainActivity extends Activity {

    private void verifyNativeRuntime(File library) throws Exception {
        final long pageSize = android.system.Os.sysconf(android.system.OsConstants._SC_PAGESIZE);
        final boolean process64 = Build.VERSION.SDK_INT >= 23 ? android.os.Process.is64Bit()
            : System.getProperty("os.arch", "").contains("64");
        android.util.Log.i(TAG, "Native preflight: SDK=" + Build.VERSION.SDK_INT
            + " page_size=" + pageSize + " process64=" + process64
            + " ABIs=" + java.util.Arrays.toString(Build.SUPPORTED_ABIS));
        NativeLibrary.requireCompatible(library, pageSize, process64, Build.SUPPORTED_ABIS);
    }

    private static final String TAG = "EthnirLauncher";
    public static String libname = "libZANEV1.so";
    public String GameActivity = "com.tencent.tmgp.cod.CODMainActivity";
    public boolean hasLaunched = false;
    private AlertDialog picker;
    private ProgressDialog progressDialog;
    private boolean loading = false;

    @Override
    protected void onCreate(Bundle state) {
        android.util.Log.i("EthnirLauncher", "Launcher entry. SDK=" + Build.VERSION.SDK_INT);
        // A merged APK can supply an incompatible theme. Replace its attributes before creating the window.
        Resources.Theme launcherTheme = getResources().newTheme();
        launcherTheme.applyStyle(android.R.style.Theme_Material_NoActionBar, true);
        getTheme().setTo(launcherTheme);
        super.onCreate(state);
        if (hasLaunched) return;
        hasLaunched = true;
        picker = new AlertDialog.Builder(this)
            .setTitle("ETHNIR LITE")
            .setMessage("Select Lite to check and launch the published edition.")
            .setPositiveButton("Launch Lite", new DialogInterface.OnClickListener() {
                @Override public void onClick(DialogInterface dialog, int which) { startLite(); }
            })
            .setNegativeButton("Close", new DialogInterface.OnClickListener() {
                @Override public void onClick(DialogInterface dialog, int which) { finish(); }
            })
            .setOnCancelListener(new DialogInterface.OnCancelListener() {
                @Override public void onCancel(DialogInterface dialog) { finish(); }
            })
            .show();
    }

    private void startLite() {
        if (loading || isFinishing() || isDestroyed()) return;
        progressDialog = new ProgressDialog(this);
        progressDialog.setProgressStyle(ProgressDialog.STYLE_HORIZONTAL);
        progressDialog.setMessage("Checking published Lite release…");
        progressDialog.setCancelable(false);
        loading = true;
        new FileDownloadTask().execute();
    }

    @Override protected void onDestroy() {
        if (picker != null) picker.dismiss();
        if (progressDialog != null) progressDialog.dismiss();
        super.onDestroy();
    }

    private final class FileDownloadTask extends AsyncTask<Void,Integer,Boolean> {
        private OnlineRelease release;
        private String error = "Unable to retrieve the selected edition";
        private final File library = new File(getFilesDir(), libname);

        @Override protected void onPreExecute() { progressDialog.show(); }

        @Override protected Boolean doInBackground(Void... unused) {
            File pending = new File(getFilesDir(), libname + ".new");
            try {
                List<OnlineRelease> available = OnlineRelease.catalog();
                for (OnlineRelease item : available) {
                    if ("lite".equals(item.edition)) {
                        release = item;
                        break;
                    }
                }
                if (release == null) {
                    throw new IOException("The Lite edition is not published on ethnir.x10.mx");
                }
                if (!release.active()) throw new IOException("The Lite edition is " + release.statusLabel().toLowerCase(java.util.Locale.US) + ". Refresh when it is active.");
                release.requireCurrentActive();
                if (release.matches(library)) return true;
                if (pending.exists() && !pending.delete()) throw new IOException("Cannot prepare download");

                HttpsURLConnection binary = OnlineRelease.open(release.downloadUrl);
                try {
                    try (InputStream input = binary.getInputStream();
                         FileOutputStream output = new FileOutputStream(pending)) {
                        if (!pending.setReadOnly()) throw new IOException("Cannot protect download");
                        byte[] buffer = new byte[16384];
                        long count = 0;
                        int read;
                        while ((read = input.read(buffer)) != -1) {
                            count += read;
                            if (count > release.length)
                                throw new IOException("Library larger than allowed");
                            output.write(buffer, 0, read);
                            publishProgress((int) (count * 100L / release.length));
                        }
                        output.getFD().sync();
                    }
                } finally {
                    binary.disconnect();
                }
                if (!release.matches(pending))
                    throw new GeneralSecurityException("Library integrity or ABI mismatch");
                release.requireCurrentActive();
                if (!pending.renameTo(library))
                    throw new IOException("Cannot install verified library");
                return true;
            } catch (Exception failure) {
                error = OnlineRelease.describe(failure);
            } finally {
                if (pending.exists()) pending.delete();
            }
            return false;
        }

        @Override protected void onProgressUpdate(Integer... values) {
            if (progressDialog == null || isFinishing() || isDestroyed()) return;
            progressDialog.setMax(100);
            progressDialog.setProgress(values[0]);
            progressDialog.setMessage("Downloading verified Lite release…");
        }

        @Override protected void onPostExecute(Boolean result) {
            loading = false;
            if (progressDialog != null && progressDialog.isShowing()) progressDialog.dismiss();
            if (isFinishing() || isDestroyed()) return;
            try {
                if (!result || release == null || !release.matches(library))
                    throw new GeneralSecurityException(error);
                String game=GameActivityResolver.resolve(MainActivity.this, GameActivity);
                verifyNativeRuntime(library);
                android.util.Log.i(TAG, "Loading verified edition " + release.edition);
                NativeLibrary.loadOnce(library, release.downloadUrl);
                android.util.Log.i(TAG, "Native load returned. Starting game activity.");
                startActivity(new Intent().setClassName(MainActivity.this, game));
                return;
            } catch (Exception | LinkageError failure) {
                String detail = failure.getMessage();
                final String message = detail == null || detail.isEmpty() ? error : detail;
                new AlertDialog.Builder(MainActivity.this)
                    .setTitle("Unable to launch")
                    .setMessage(message)
                    .setPositiveButton("Close", new DialogInterface.OnClickListener() {
                        @Override public void onClick(DialogInterface dialog, int which) { finish(); }
                    }).show();
            }
        }
    }
}
