package com.android.support;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.Intent;
import android.content.DialogInterface;
import android.util.Log;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.widget.ArrayAdapter;
import android.widget.TextView;
import android.view.View;
import android.view.ViewGroup;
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
    private ProgressDialog progressDialog;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (hasLaunched) return;
        hasLaunched = true;
        Log.i(TAG, "Catalog launcher started; SDK=" + Build.VERSION.SDK_INT);
        showCatalog();
    }

    private void showCatalog() {
        if (loading || isFinishing()) return;
        loading = true;
        new CatalogTask().execute();
    }

    private void showFailure(String title, String message) {
        if (isFinishing()) return;
        new AlertDialog.Builder(this).setTitle(title).setMessage(message)
            .setPositiveButton("Retry", new DialogInterface.OnClickListener() {
                @Override public void onClick(DialogInterface dialog, int which) { showCatalog(); }
            })
            .setNegativeButton("Close", closeListener())
            .setOnCancelListener(cancelListener()).show();
    }

    private DialogInterface.OnClickListener closeListener() {
        return new DialogInterface.OnClickListener() {
            @Override public void onClick(DialogInterface dialog, int which) { finish(); }
        };
    }
    private DialogInterface.OnCancelListener cancelListener() {
        return new DialogInterface.OnCancelListener() {
            @Override public void onCancel(DialogInterface dialog) { finish(); }
        };
    }

    private ProgressDialog progress(String message, boolean horizontal) {
        ProgressDialog dialog = new ProgressDialog(this);
        dialog.setProgressStyle(horizontal ? ProgressDialog.STYLE_HORIZONTAL : ProgressDialog.STYLE_SPINNER);
        dialog.setMessage(message);
        dialog.setCancelable(false);
        dialog.show();
        return dialog;
    }

    private final class CatalogTask extends AsyncTask<Void,Void,List<OnlineRelease>> {
        private String error;
        @Override protected void onPreExecute() { progressDialog = progress("Checking published editions…", false); }
        @Override protected List<OnlineRelease> doInBackground(Void... unused) {
            try { return OnlineRelease.catalog(); }
            catch (Exception failure) { error = OnlineRelease.describe(failure); return null; }
        }
        @Override protected void onPostExecute(final List<OnlineRelease> releases) {
            progressDialog.dismiss();
            loading = false;
            if (isFinishing()) return;
            if (releases == null) { showFailure("Release catalog unavailable", error); return; }
            if (releases.isEmpty()) { showFailure("No editions published", "Upload a library in the ETHNIR panel and retry."); return; }
            String[] labels = new String[releases.size()];
            for (int i=0;i<labels.length;i++) {
                OnlineRelease release=releases.get(i);
                labels[i]=release.label+"  ·  "+release.version+"\n"+release.statusLabel();
            }
            ArrayAdapter<String> adapter=new ArrayAdapter<String>(MainActivity.this,
                android.R.layout.simple_list_item_1, labels) {
                @Override public boolean areAllItemsEnabled() { return false; }
                @Override public boolean isEnabled(int position) { return releases.get(position).active(); }
                @Override public View getView(int position, View convertView, ViewGroup parent) {
                    View row=super.getView(position,convertView,parent);
                    boolean active=isEnabled(position);
                    row.setEnabled(active);
                    row.setAlpha(active?1f:.48f);
                    if(row instanceof TextView) ((TextView)row).setTextSize(16);
                    return row;
                }
            };
            new AlertDialog.Builder(MainActivity.this).setTitle("Select edition").setAdapter(adapter, new DialogInterface.OnClickListener() {
                @Override public void onClick(DialogInterface dialog, int which) {
                    if (loading) return;
                    OnlineRelease selected=releases.get(which);
                    if (!selected.active()) { showCatalog(); return; }
                    loading=true;
                    new FileDownloadTask(selected).execute();
                }
            }).setNeutralButton("Refresh", new DialogInterface.OnClickListener() {
                @Override public void onClick(DialogInterface dialog, int which) { showCatalog(); }
            }).setNegativeButton("Close", closeListener())
              .setOnCancelListener(cancelListener()).show();
        }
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

        @Override protected void onPreExecute() { progressDialog=progress("Verifying "+release.label+"…", true); }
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
                        while ((read=input.read(buffer))!=-1) {
                            count+=read;
                            if (count>release.length) throw new IOException("Library too large");
                            output.write(buffer,0,read);
                            publishProgress((int)(count*100/release.length));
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
            progressDialog.setMax(100);
            progressDialog.setProgress(values[0]);
            progressDialog.setMessage("Downloading "+release.label+"…");
        }
        @Override protected void onPostExecute(Boolean result) {
            progressDialog.dismiss();
            if (isFinishing()) { loading=false; return; }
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
            new AlertDialog.Builder(MainActivity.this).setTitle("Unable to launch")
                .setMessage(failure.getClass().getSimpleName() + (detail == null ? "" : ": " + detail)
                    + "\nClose and restart before choosing another edition.")
                .setPositiveButton("Close", closeListener())
                .setOnCancelListener(cancelListener()).show();
        }
    }
}
