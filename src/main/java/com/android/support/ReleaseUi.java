package com.android.support;

import android.app.Activity;
import android.app.ActionBar;
import android.animation.ValueAnimator;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.media.MediaPlayer;
import android.os.Build;
import android.view.Surface;
import android.view.TextureView;
import android.util.Log;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.util.List;
import java.util.Locale;

final class ReleaseUi {
    private static final int BG = 0xff000000;
    private static final int SURFACE = 0x73080808;
    private static final String VIDEO_URL = "https://i.imgur.com/bmOzoOQ.mp4";
    private static final int BORDER = 0xff656565;
    private static final int WHITE = 0xffffffff;
    private static final int MUTED = 0xffa0a0a0;
    private static final int DIM = 0xff777777;

    interface Selection {
        void choose(OnlineRelease release);
    }

    private final Activity activity;
    private Stage stage;
    private boolean resumed;
    private Runnable backAction;
    private TextView progressTitle, progressValue, progressDetail;
    private Track progressTrack;

    ReleaseUi(Activity activity) {
        this.activity = activity;
        Window window = activity.getWindow();
        window.setBackgroundDrawable(new ColorDrawable(BG));
        window.clearFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
        window.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
        window.setStatusBarColor(BG);
        window.setNavigationBarColor(BG);
        window.getDecorView().setSystemUiVisibility(0);
        if (Build.VERSION.SDK_INT >= 29) window.setNavigationBarContrastEnforced(false);
        ActionBar bar = activity.getActionBar();
        if (bar != null) bar.hide();
    }

    private int dp(float value) {
        return Math.round(value * activity.getResources().getDisplayMetrics().density);
    }

    private boolean alive() {
        return !activity.isFinishing() && !activity.isDestroyed();
    }

    private GradientDrawable surface(int fill, int stroke) {
        GradientDrawable shape = new GradientDrawable();
        shape.setColor(fill);
        shape.setCornerRadius(dp(14));
        if (stroke != 0) shape.setStroke(dp(1), stroke);
        return shape;
    }

    private StateListDrawable clickableSurface(int fill, int stroke, int pressed) {
        StateListDrawable state = new StateListDrawable();
        state.addState(new int[] {android.R.attr.state_pressed}, surface(pressed, WHITE));
        state.addState(new int[] {android.R.attr.state_focused}, surface(fill, WHITE));
        state.addState(new int[] {}, surface(fill, stroke));
        return state;
    }

    private LinearLayout column() {
        LinearLayout layout = new LinearLayout(activity);
        layout.setOrientation(LinearLayout.VERTICAL);
        return layout;
    }

    private LinearLayout row() {
        LinearLayout layout = new LinearLayout(activity);
        layout.setOrientation(LinearLayout.HORIZONTAL);
        layout.setGravity(Gravity.CENTER_VERTICAL);
        return layout;
    }

    private TextView text(String value, float size, int color, boolean medium) {
        TextView view = new TextView(activity);
        view.setText(value);
        view.setTextSize(size);
        view.setTextColor(color);
        view.setTypeface(Typeface.create(medium ? "sans-serif-condensed" : "sans-serif",
            medium ? Typeface.BOLD : Typeface.NORMAL));
        view.setIncludeFontPadding(false);
        return view;
    }

    private TextView label(String value, int color) {
        TextView view = text(value, 10, color, true);
        view.setLetterSpacing(0.10f);
        return view;
    }

    private void add(LinearLayout parent, View child, int top) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-1, -2);
        params.topMargin = dp(top);
        parent.addView(child, params);
    }

    private void line(LinearLayout parent, int top) {
        View view = new View(activity);
        view.setBackgroundColor(BORDER);
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-1, dp(1));
        params.topMargin = dp(top);
        parent.addView(view, params);
    }

    private LinearLayout frame() {
        LinearLayout panel = column();
        panel.setPadding(dp(20), dp(20), dp(20), dp(20));
        panel.setBackground(surface(SURFACE, 0x40ffffff));
        LinearLayout header = row();
        TextView brand = text("SHAI.", 27, WHITE, true);
        brand.setLetterSpacing(0.22f);
        header.addView(brand, new LinearLayout.LayoutParams(0, -2, 1));
        add(panel, header, 0);
        line(panel, 15);
        return panel;
    }

    private void heading(LinearLayout panel, String title, String subtitle) {
        TextView heading = text(title, 28, WHITE, false);
        heading.setTypeface(Typeface.create("sans-serif-light", Typeface.NORMAL));
        add(panel, heading, 18);
        if (subtitle != null && !subtitle.isEmpty()) {
            TextView description = text(subtitle, 13, MUTED, false);
            description.setLineSpacing(dp(3), 1f);
            add(panel, description, 7);
        }
    }

    private Button button(String title, final Runnable action, boolean primary) {
        Button view = new Button(activity);
        view.setAllCaps(false);
        view.setText(title);
        view.setTextSize(13);
        view.setTextColor(primary ? BG : WHITE);
        view.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
        view.setLetterSpacing(0.04f);
        view.setMinWidth(0);
        view.setMinimumWidth(0);
        view.setMinHeight(0);
        view.setMinimumHeight(dp(48));
        view.setPadding(dp(12), dp(10), dp(12), dp(10));
        view.setStateListAnimator(null);
        view.setBackground(clickableSurface(primary ? 0x73ffffff : SURFACE,
            primary ? 0x99ffffff : BORDER, primary ? 0x99ffffff : 0x73242424));
        view.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View ignored) { action.run(); }
        });
        return view;
    }

    private void actions(LinearLayout panel, String primaryTitle, Runnable primary,
                         String secondaryTitle, Runnable secondary) {
        LinearLayout footer = row();
        if (secondary != null) {
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, -2, 1);
            p.rightMargin = dp(10);
            footer.addView(button(secondaryTitle, secondary, false), p);
        }
        footer.addView(button(primaryTitle, primary, true), new LinearLayout.LayoutParams(0, -2, 1));
        add(panel, footer, 14);
    }

    private String editionNumber(OnlineRelease release) {
        if ("noir".equals(release.edition)) return "01";
        if ("lite".equals(release.edition)) return "02";
        return "03";
    }

    private View edition(final OnlineRelease release, final Selection selection) {
        boolean active = release.active();
        LinearLayout item = row();
        item.setMinimumHeight(dp(66));
        item.setPadding(dp(12), dp(12), dp(12), dp(12));
        item.setBackground(active ? clickableSurface(SURFACE, 0xff8a8a8a, 0x73202020)
            : surface(SURFACE, BORDER));

        TextView number = label(editionNumber(release), DIM);
        item.addView(number, new LinearLayout.LayoutParams(dp(30), -2));

        TextView name = text(release.label, 15, active ? WHITE : MUTED, true);
        LinearLayout.LayoutParams nameParams = new LinearLayout.LayoutParams(0, -2, 1);
        nameParams.rightMargin = dp(8);
        item.addView(name, nameParams);

        LinearLayout indicator = row();
        TextView status = label((active ? "● " : "○ ") + release.statusLabel().toUpperCase(Locale.US),
            active ? WHITE : MUTED);
        status.setLetterSpacing(0.025f);
        status.setSingleLine(true);
        indicator.addView(status, new LinearLayout.LayoutParams(-2, -2));
        View separator = new View(activity);
        separator.setBackgroundColor(BORDER);
        LinearLayout.LayoutParams separatorParams = new LinearLayout.LayoutParams(dp(1), dp(17));
        separatorParams.leftMargin = dp(10);
        separatorParams.rightMargin = dp(10);
        indicator.addView(separator, separatorParams);
        TextView arrow = text(active ? "↗" : "—", 18, active ? WHITE : DIM, false);
        arrow.setGravity(Gravity.CENTER);
        indicator.addView(arrow, new LinearLayout.LayoutParams(dp(22), -2));
        item.addView(indicator, new LinearLayout.LayoutParams(-2, -2));

        item.setContentDescription(release.label + ", " + release.statusLabel());
        item.setEnabled(active);
        if (active) {
            item.setFocusable(true);
            item.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View ignored) { selection.choose(release); }
            });
        }
        return item;
    }

    void showCatalog(List<OnlineRelease> releases, Selection selection,
                     Runnable refresh, Runnable close) {
        LinearLayout panel = frame();
        heading(panel, "Select edition.", "Choose your preferred experience.");
        for (OnlineRelease release : releases) add(panel, edition(release, selection), 9);
        line(panel, 16);
        actions(panel, "Refresh", refresh, "Close", close);
        present(panel, close);
    }

    void showError(String title, String message, Runnable retry, Runnable close) {
        LinearLayout panel = frame();
        add(panel, label("RELEASE NOTICE", MUTED), 16);
        heading(panel, title, message);
        line(panel, 18);
        if (retry != null) actions(panel, "Retry", retry, "Close", close);
        else actions(panel, "Close", close, null, null);
        present(panel, close);
    }

    void showProgress(String title, String edition, long total) {
        LinearLayout panel = frame();
        add(panel, label(edition == null ? "RELEASE CATALOG" : edition, MUTED), 16);
        progressTitle = text(title, 18, WHITE, true);
        add(panel, progressTitle, 10);
        progressValue = text("—", 46, WHITE, true);
        add(panel, progressValue, 14);
        progressTrack = new Track();
        LinearLayout.LayoutParams trackParams = new LinearLayout.LayoutParams(-1, dp(3));
        trackParams.topMargin = dp(15);
        panel.addView(progressTrack, trackParams);
        progressDetail = text(total > 0 ? "Build size  " + size(total) : "Retrieving published editions", 12, MUTED, false);
        add(panel, progressDetail, 12);
        present(panel, null);
    }

    void updateProgress(String title, int percent, long received, long total) {
        if (!alive() || stage == null || !stage.isShown() || progressTrack == null) return;
        int value = Math.max(0, Math.min(100, percent));
        progressTitle.setText(title);
        progressValue.setText(value + "%");
        progressTrack.setValue(value);
        progressDetail.setText(size(received) + " / " + size(total));
    }

    private String size(long bytes) {
        return String.format(Locale.US, "%.1f MB", bytes / 1048576.0);
    }

    private final class Track extends View {
        private final Paint paint = new Paint();
        private int value;

        Track() {
            super(activity);
        }

        void setValue(int next) {
            value = next;
            invalidate();
        }

        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            paint.setColor(BORDER);
            canvas.drawRect(0, 0, getWidth(), getHeight(), paint);
            paint.setColor(WHITE);
            canvas.drawRect(0, 0, getWidth() * value / 100f, getHeight(), paint);
        }
    }

    private int contentWidth(int width, int height) {
        int gutter = dp(16);
        if (width > height && width >= dp(520)) {
            return Math.max(dp(1), Math.min(dp(760), Math.round(width * 0.68f)));
        }
        return Math.max(dp(1), Math.min(dp(520), width - gutter * 2));
    }

    private final class Stage extends FrameLayout {
        private final ScrollView content;
        private final VideoBackground video;

        Stage(LinearLayout panel) {
            super(activity);
            setBackgroundColor(BG);
            setFitsSystemWindows(true);
            video = new VideoBackground();
            video.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            addView(video, new FrameLayout.LayoutParams(-1, -1));
            View dimmer = new View(activity);
            dimmer.setBackgroundColor(0x33000000);
            dimmer.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            addView(dimmer, new FrameLayout.LayoutParams(-1, -1));
            content = new ScrollView(activity);
            content.setFillViewport(false);
            content.setVerticalScrollBarEnabled(false);
            content.setOverScrollMode(View.OVER_SCROLL_NEVER);
            content.addView(panel, new ScrollView.LayoutParams(-1, -2));
            addView(content, new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER));
        }

        @Override protected void onMeasure(int widthSpec, int heightSpec) {
            int width = View.MeasureSpec.getSize(widthSpec) - getPaddingLeft() - getPaddingRight();
            int height = View.MeasureSpec.getSize(heightSpec) - getPaddingTop() - getPaddingBottom();
            content.getLayoutParams().width = contentWidth(width, height);
            super.onMeasure(widthSpec, heightSpec);
        }
    }

    private final class VideoBackground extends TextureView implements TextureView.SurfaceTextureListener {
        private MediaPlayer player;
        private Surface output;
        private boolean prepared, failed;
        private int videoWidth, videoHeight;

        VideoBackground() {
            super(activity);
            setOpaque(true);
            setFocusable(false);
            setClickable(false);
            setSurfaceTextureListener(this);
        }

        private void open(SurfaceTexture texture) {
            if (player != null || failed || !alive() || texture == null) return;
            final MediaPlayer media = new MediaPlayer();
            player = media;
            output = new Surface(texture);
            try {
                media.setSurface(output);
                media.setOnPreparedListener(new MediaPlayer.OnPreparedListener() {
                    @Override public void onPrepared(MediaPlayer ready) {
                        if (player != ready) return;
                        prepared = true;
                        ready.setLooping(true);
                        ready.setVolume(0f, 0f);
                        videoWidth = ready.getVideoWidth();
                        videoHeight = ready.getVideoHeight();
                        crop();
                        updatePlayback();
                    }
                });
                media.setOnVideoSizeChangedListener(new MediaPlayer.OnVideoSizeChangedListener() {
                    @Override public void onVideoSizeChanged(MediaPlayer current, int width, int height) {
                        if (player != current) return;
                        videoWidth = width;
                        videoHeight = height;
                        crop();
                    }
                });
                media.setOnErrorListener(new MediaPlayer.OnErrorListener() {
                    @Override public boolean onError(MediaPlayer current, int what, int extra) {
                        if (player == current) {
                            failed = true;
                            Log.w("ReleaseUi", "Video playback failed: " + what + "/" + extra);
                            release();
                        }
                        return true;
                    }
                });
                media.setDataSource(VIDEO_URL);
                media.prepareAsync();
            } catch (Exception failure) {
                failed = true;
                Log.w("ReleaseUi", "Video background unavailable", failure);
                release();
            }
        }

        private void crop() {
            if (videoWidth <= 0 || videoHeight <= 0 || getWidth() <= 0 || getHeight() <= 0) return;
            float scale = Math.max(getWidth() / (float) videoWidth, getHeight() / (float) videoHeight);
            Matrix matrix = new Matrix();
            matrix.setScale(videoWidth * scale / getWidth(), videoHeight * scale / getHeight(),
                getWidth() * .5f, getHeight() * .5f);
            setTransform(matrix);
        }

        void updatePlayback() {
            if (player == null || !prepared) return;
            try {
                if (resumed && isShown() && getWindowVisibility() == View.VISIBLE) player.start();
                else if (player.isPlaying()) player.pause();
            } catch (IllegalStateException failure) {
                failed = true;
                Log.w("ReleaseUi", "Video playback state lost", failure);
                release();
            }
        }

        void release() {
            MediaPlayer current = player;
            player = null;
            prepared = false;
            if (current != null) current.release();
            if (output != null) { output.release(); output = null; }
        }

        @Override public void onSurfaceTextureAvailable(SurfaceTexture texture, int width, int height) {
            open(texture);
        }
        @Override public void onSurfaceTextureSizeChanged(SurfaceTexture texture, int width, int height) {
            crop();
        }
        @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture texture) {
            release();
            return true;
        }
        @Override public void onSurfaceTextureUpdated(SurfaceTexture texture) {}
        @Override protected void onWindowVisibilityChanged(int visibility) {
            super.onWindowVisibilityChanged(visibility);
            if (visibility == View.VISIBLE && isAvailable()) open(getSurfaceTexture());
            updatePlayback();
        }
        @Override protected void onDetachedFromWindow() {
            release();
            super.onDetachedFromWindow();
        }
    }

    void setResumed(boolean value) {
        resumed = value;
        if (stage != null) stage.video.updatePlayback();
    }

    private void present(LinearLayout panel, Runnable cancel) {
        clearStage();
        if (!alive()) return;
        stage = new Stage(panel);
        backAction = cancel;
        activity.setContentView(stage);
        if (Build.VERSION.SDK_INT < 26 || ValueAnimator.areAnimatorsEnabled()) {
            panel.setAlpha(0f);
            panel.animate().alpha(1f).setDuration(160L).start();
        }
    }

    boolean handleBack() {
        if (stage == null) return false;
        if (backAction != null) backAction.run();
        return true;
    }

    private void clearStage() {
        if (stage != null) {
            stage.video.release();
            stage.removeAllViews();
            stage = null;
        }
        backAction = null;
    }

    void dismiss() {
        clearStage();
        progressTitle = null;
        progressValue = null;
        progressDetail = null;
        progressTrack = null;
    }
}
