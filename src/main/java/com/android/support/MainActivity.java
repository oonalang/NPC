package com.android.support;

import android.app.Activity;
import android.content.Intent;
import android.content.res.Resources;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.File;
import java.util.Locale;

public class MainActivity extends Activity {
    private static final int INK = Color.rgb(24, 30, 39), MUTED = Color.rgb(104, 112, 126);
    private static final int ACCENT = Color.rgb(49, 91, 222), BORDER = Color.rgb(222, 227, 235);
    public String GameActivity = "com.tencent.tmgp.cod.CODMainActivity";
    public boolean hasLaunched = false;
    private LinearLayout libraries;
    private TextView status, detail;
    private ProgressBar progress;
    private Button refresh, launch;
    private OnlineRelease.Catalog catalog;
    private OnlineRelease selected;
    private AsyncTask<?, ?, ?> task;
    private boolean loading;

    @Override protected void onCreate(Bundle state) {
        Resources.Theme theme = getResources().newTheme();
        theme.applyStyle(android.R.style.Theme_Material_Light_NoActionBar, true);
        getTheme().setTo(theme);
        super.onCreate(state);
        hasLaunched = true;
        getWindow().setStatusBarColor(Color.rgb(246, 247, 250));
        getWindow().setNavigationBarColor(Color.rgb(246, 247, 250));
        if (Build.VERSION.SDK_INT >= 23) getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);
        buildScreen();
        refreshCatalog();
    }

    private int dp(float value) { return Math.round(value * getResources().getDisplayMetrics().density); }

    private TextView text(String value, int size, int color) {
        TextView view = new TextView(this);
        view.setText(value); view.setTextSize(size); view.setTextColor(color);
        return view;
    }

    private GradientDrawable surface(int fill, int stroke) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(fill); drawable.setCornerRadius(dp(12)); drawable.setStroke(dp(1), stroke);
        return drawable;
    }

    private LinearLayout.LayoutParams row(int top) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-1, -2);
        params.topMargin = dp(top);
        return params;
    }

    private Button button(String label, String tag) {
        Button button = new Button(this);
        button.setText(label); button.setTag(tag); button.setAllCaps(false);
        button.setTextColor(ACCENT); button.setTextSize(14); button.setMinHeight(dp(48));
        return button;
    }

    private void buildScreen() {
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true); scroll.setBackgroundColor(Color.rgb(246, 247, 250));
        FrameLayout frame = new FrameLayout(this);
        scroll.addView(frame, new ScrollView.LayoutParams(-1, -2));
        LinearLayout body = new LinearLayout(this);
        body.setOrientation(LinearLayout.VERTICAL); body.setPadding(dp(4), dp(28), dp(4), dp(28));
        FrameLayout.LayoutParams bodyParams = new FrameLayout.LayoutParams(-1, -2, Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        bodyParams.leftMargin = bodyParams.rightMargin = dp(20);
        frame.addView(body, bodyParams);
        frame.addOnLayoutChangeListener((v, l, t, r, b, ol, ot, or, ob) -> {
            int width = Math.max(1, Math.min(dp(640), r - l - dp(40)));
            if (body.getLayoutParams().width != width) {
                FrameLayout.LayoutParams params = (FrameLayout.LayoutParams) body.getLayoutParams();
                params.width = width; body.setLayoutParams(params);
            }
        });
        TextView brand = text("SHAII  /  LAUNCHER", 12, MUTED);
        brand.setLetterSpacing(.12f); body.addView(brand);
        TextView title = text("Your libraries", 30, INK);
        title.setTypeface(Typeface.DEFAULT, Typeface.BOLD); body.addView(title, row(16));
        body.addView(text("Choose a library to download and launch.", 15, MUTED), row(8));
        LinearLayout heading = new LinearLayout(this); heading.setGravity(Gravity.CENTER_VERTICAL);
        TextView label = text("LIBRARY CATALOG", 12, MUTED); label.setLetterSpacing(.08f);
        heading.addView(label, new LinearLayout.LayoutParams(0, -2, 1));
        refresh = button("Refresh", "refresh"); refresh.setOnClickListener(v -> refreshCatalog());
        heading.addView(refresh); body.addView(heading, row(24));
        libraries = new LinearLayout(this); libraries.setTag("libraries"); libraries.setOrientation(LinearLayout.VERTICAL);
        body.addView(libraries, row(4));
        detail = text("Select a library to continue.", 14, MUTED); detail.setTag("detail");
        body.addView(detail, row(20));
        launch = button("Download & launch", "launch");
        launch.setTextColor(Color.WHITE); launch.setBackgroundTintList(android.content.res.ColorStateList.valueOf(ACCENT));
        launch.setOnClickListener(v -> startSelected()); launch.setEnabled(false);
        body.addView(launch, row(12));
        progress = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        progress.setTag("progress"); progress.setMax(100); progress.setVisibility(View.GONE);
        body.addView(progress, row(16));
        status = text("", 14, MUTED); status.setTag("status"); status.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        body.addView(status, row(12));
        body.addView(text(PanelConfig.HOST, 12, MUTED), row(28));
        setContentView(scroll);
    }

    protected OnlineRelease.Catalog loadCatalog() throws Exception { return OnlineRelease.fetchCatalog(); }

    private void busy(boolean value) {
        loading = value; refresh.setEnabled(!value);
        launch.setEnabled(!value && selected != null && selected.active());
        progress.setVisibility(value ? View.VISIBLE : View.GONE);
        if (value) progress.setIndeterminate(true);
        renderLibraries();
    }

    private void refreshCatalog() {
        if (loading) return;
        selected = null; catalog = null; busy(true);
        detail.setText("Select a library to continue.");
        status.setTextColor(MUTED); status.setText("Checking published libraries…");
        task = new AsyncTask<Void, Void, OnlineRelease.Catalog>() {
            private String error;
            @Override protected OnlineRelease.Catalog doInBackground(Void... unused) {
                try { return loadCatalog(); }
                catch (Exception failure) { error = OnlineRelease.describe(failure); return null; }
            }
            @Override protected void onPostExecute(OnlineRelease.Catalog result) {
                if (isFinishing() || isDestroyed()) return;
                catalog = result; task = null; busy(false);
                if (result == null) {
                    status.setTextColor(Color.rgb(166, 46, 46)); status.setText(error + " Tap Refresh to retry.");
                } else if (result.releases.isEmpty()) {
                    status.setText(result.unavailable > 0 ? "Libraries are unavailable right now. Refresh or contact support." : "No libraries are published yet. Tap Refresh after a release is available.");
                } else {
                    status.setText(result.releases.size() + (result.releases.size() == 1 ? " library available." : " libraries available.") + (result.unavailable > 0 ? " " + result.unavailable + " unavailable." : ""));
                }
            }
        }.execute();
    }

    private void renderLibraries() {
        libraries.removeAllViews();
        if (catalog == null) return;
        for (OnlineRelease release : catalog.releases) {
            boolean chosen = selected != null && selected.name.equals(release.name);
            LinearLayout card = new LinearLayout(this);
            card.setTag("library:" + release.name); card.setOrientation(LinearLayout.VERTICAL);
            card.setPadding(dp(18), dp(16), dp(18), dp(16)); card.setMinimumHeight(dp(88));
            card.setBackground(surface(chosen ? Color.rgb(239, 243, 255) : Color.WHITE, chosen ? ACCENT : BORDER));
            TextView name = text(catalog.categoryLabel(release), 17, INK);
            name.setTypeface(Typeface.DEFAULT, Typeface.BOLD); card.addView(name);
            TextView meta = text(release.statusLabel() + "  ·  v" + release.version + "  ·  " + size(release.length), 13,
                release.active() ? MUTED : Color.rgb(166, 104, 30));
            card.addView(meta, row(6));
            card.setEnabled(!loading); card.setFocusable(true); card.setSelected(chosen);
            card.setContentDescription(catalog.categoryLabel(release) + ", " + release.statusLabel() + (chosen ? ", selected" : ""));
            card.setOnClickListener(v -> {
                if (loading) return;
                selected = release;
                detail.setText(release.active() ? catalog.categoryLabel(release) + " · " + size(release.length)
                    : "This library is " + release.statusLabel().toLowerCase(Locale.US) + ". Refresh when it is active.");
                launch.setEnabled(release.active()); renderLibraries();
            });
            libraries.addView(card, row(8));
        }
    }

    private static String size(long bytes) { return String.format(Locale.US, "%.1f MB", bytes / (1024.0 * 1024.0)); }

    protected File prepareLibrary(OnlineRelease release, LibraryStore.Progress update) throws Exception {
        return LibraryStore.prepare(getFilesDir(), release, update);
    }

    protected void launchLibrary(File library, OnlineRelease release) throws Exception {
        String game = GameActivityResolver.resolve(this, GameActivity);
        long pageSize = android.system.Os.sysconf(android.system.OsConstants._SC_PAGESIZE);
        boolean process64 = Build.VERSION.SDK_INT >= 23 ? android.os.Process.is64Bit()
            : System.getProperty("os.arch", "").contains("64");
        NativeLibrary.requireCompatible(library, pageSize, process64, Build.SUPPORTED_ABIS);
        NativeLibrary.loadOnce(library, release.downloadUrl);
        startActivity(new Intent().setClassName(this, game));
    }

    private void startSelected() {
        if (loading || selected == null || !selected.active()) return;
        final OnlineRelease release = selected;
        busy(true); status.setTextColor(MUTED); status.setText("Checking " + catalog.categoryLabel(release) + "…");
        task = new AsyncTask<Void, Integer, File>() {
            private String error;
            @Override protected File doInBackground(Void... unused) {
                try { return prepareLibrary(release, value -> publishProgress(value)); }
                catch (Exception failure) { error = OnlineRelease.describe(failure); return null; }
            }
            @Override protected void onProgressUpdate(Integer... values) {
                if (isFinishing() || isDestroyed()) return;
                progress.setIndeterminate(false); progress.setProgress(values[0]);
                status.setText("Downloading " + catalog.categoryLabel(release) + "… " + values[0] + "%");
            }
            @Override protected void onPostExecute(File library) {
                if (isFinishing() || isDestroyed()) return;
                task = null; busy(false);
                try {
                    if (library == null) throw new java.io.IOException(error);
                    if (!release.matches(library)) throw new java.security.GeneralSecurityException("Library changed before launch");
                    launchLibrary(library, release);
                    status.setText("Launched " + catalog.categoryLabel(release) + ".");
                } catch (Exception | LinkageError failure) {
                    status.setTextColor(Color.rgb(166, 46, 46));
                    String message = library == null ? error : failure.getMessage();
                    status.setText(message == null ? "Unable to launch this library. Refresh and try again." : message);
                }
            }
        }.execute();
    }

    @Override protected void onDestroy() {
        if (task != null) task.cancel(true);
        super.onDestroy();
    }
}
