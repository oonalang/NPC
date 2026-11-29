package com.android.support;

import android.app.Activity;
import android.app.ActionBar;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.media.MediaPlayer;
import android.view.Surface;
import android.view.TextureView;
import android.os.Build;
import android.util.Log;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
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
    private static final String BACKGROUND_VIDEO = "https://i.imgur.com/bmOzoOQ.mp4";
    private static final int BG = 0xff000000;
    private static final int VIDEO_SCRIM = 0x59000000;
    private static final int SURFACE = 0x66121212;
    private static final int BORDER = 0x607f7f7f;
    private static final int PRIMARY = 0xe8ffffff;
    private static final Typeface DISPLAY = Typeface.create("sans-serif-condensed-medium", Typeface.NORMAL);
    private static final Typeface WORDMARK = Typeface.create("sans-serif-black", Typeface.NORMAL);
    private static final Typeface BODY = Typeface.create("sans-serif", Typeface.NORMAL);
    private static final Typeface DIGITS = Typeface.create("monospace", Typeface.NORMAL);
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
        window.addFlags(WindowManager.LayoutParams.FLAG_HARDWARE_ACCELERATED);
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
        shape.setCornerRadius(dp(12));
        if (stroke != 0) shape.setStroke(Math.max(1, dp(1)), stroke);
        return shape;
    }

    private StateListDrawable clickableSurface(int fill, int stroke, int pressed) {
        StateListDrawable state = new StateListDrawable();
        state.addState(new int[] {android.R.attr.state_pressed}, surface(pressed, 0xc0ffffff));
        state.addState(new int[] {android.R.attr.state_focused}, surface(fill, 0xc0ffffff));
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
        view.setTypeface(medium ? DISPLAY : BODY);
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
        panel.setPadding(0, dp(20), 0, dp(20));
        LinearLayout header = row();
        TextView brand = text("SHAI.", 27, WHITE, true);
        brand.setTypeface(WORDMARK);
        brand.setLetterSpacing(0.18f);
        header.addView(brand, new LinearLayout.LayoutParams(0, -2, 1));
        add(panel, header, 0);
        line(panel, 15);
        return panel;
    }

    private void heading(LinearLayout panel, String title, String subtitle) {
        TextView headline = text(title, 28, WHITE, true);
        headline.setLetterSpacing(0.015f);
        add(panel, headline, 18);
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
        view.setTypeface(DISPLAY);
        view.setLetterSpacing(0.04f);
        view.setMinWidth(0);
        view.setMinimumWidth(0);
        view.setMinHeight(0);
        view.setMinimumHeight(dp(48));
        view.setPadding(dp(12), dp(10), dp(12), dp(10));
        view.setStateListAnimator(null);
        view.setBackgroundTintList(null);
        view.setBackground(clickableSurface(primary ? PRIMARY : 0x55121212,
            primary ? 0x80ffffff : BORDER, primary ? 0xf5ffffff : 0x99242424));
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
        item.setBackground(active ? clickableSurface(SURFACE, 0x907f7f7f, 0x99202020)
            : surface(0x44121212, BORDER));

        TextView number = label(editionNumber(release), DIM);
        number.setTypeface(DIGITS);
        item.addView(number, new LinearLayout.LayoutParams(dp(30), -2));

        TextView name = text(release.label, 16, active ? WHITE : MUTED, true);
        name.setLetterSpacing(0.035f);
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
        progressValue.setTypeface(DIGITS);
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
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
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
            float radius = getHeight() * 0.5f;
            canvas.drawRoundRect(0, 0, getWidth(), getHeight(), radius, radius, paint);
            paint.setColor(PRIMARY);
            if (value > 0) canvas.drawRoundRect(0, 0, getWidth() * value / 100f, getHeight(), radius, radius, paint);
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
            View shade = new View(activity);
            shade.setBackgroundColor(BG);
            shade.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            shade.setClickable(false);
            video = new VideoBackground(shade);
            video.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            addView(video, new FrameLayout.LayoutParams(-1, -1));
            addView(shade, new FrameLayout.LayoutParams(-1, -1));
            content = new ScrollView(activity);
            content.setFillViewport(false);
            content.setVerticalScrollBarEnabled(false);
            content.setOverScrollMode(View.OVER_SCROLL_NEVER);
            setPanel(panel);
            addView(content, new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER));
        }

        void setPanel(LinearLayout panel) {
            content.removeAllViews();
            content.addView(panel, new ScrollView.LayoutParams(-1, -2));
            content.scrollTo(0, 0);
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
        private Surface surface;
        private boolean prepared;
        private boolean failed;
        private int videoWidth, videoHeight;
        private final View shade;
        private final Runnable prepareTimeout = new Runnable() {
            @Override public void run() {
                if (player != null && shade.getTag() == null) {
                    Log.w("SHAI.Video", "Timed out waiting for the first video frame");
                    fail();
                }
            }
        };

        VideoBackground(View shade) {
            super(activity);
            this.shade = shade;
            setOpaque(true);
            setFocusable(false);
            setClickable(false);
            setSurfaceTextureListener(this);
        }

        void activate() {
            if (!resumed || failed || player != null || !isAvailable()) return;
            try {
                surface = new Surface(getSurfaceTexture());
                final MediaPlayer next = new MediaPlayer();
                player = next;
                next.setSurface(surface);
                next.setDataSource(BACKGROUND_VIDEO);
                next.setLooping(true);
                next.setVolume(0f, 0f);
                next.setOnPreparedListener(new MediaPlayer.OnPreparedListener() {
                    @Override public void onPrepared(MediaPlayer current) {
                        if (player != current) return;
                        prepared = true;
                        videoWidth = current.getVideoWidth();
                        videoHeight = current.getVideoHeight();
                        fitVideo();
                        try {
                            current.setVolume(0f, 0f);
                            if (resumed) current.start();
                        } catch (RuntimeException error) { fail(); }
                    }
                });
                next.setOnVideoSizeChangedListener(new MediaPlayer.OnVideoSizeChangedListener() {
                    @Override public void onVideoSizeChanged(MediaPlayer current, int width, int height) {
                        if (player != current) return;
                        videoWidth = width;
                        videoHeight = height;
                        fitVideo();
                    }
                });
                next.setOnInfoListener(new MediaPlayer.OnInfoListener() {
                    @Override public boolean onInfo(MediaPlayer current, int what, int extra) {
                        if (player == current && what == MediaPlayer.MEDIA_INFO_VIDEO_RENDERING_START) {
                            reveal();
                        }
                        return false;
                    }
                });
                next.setOnErrorListener(new MediaPlayer.OnErrorListener() {
                    @Override public boolean onError(MediaPlayer current, int what, int extra) {
                        if (player == current) {
                            Log.w("SHAI.Video", "Playback error: " + what + "/" + extra);
                            fail();
                        }
                        return true;
                    }
                });
                next.prepareAsync();
                postDelayed(prepareTimeout, 15000L);
            } catch (Exception error) {
                Log.w("SHAI.Video", "Unable to prepare background video", error);
                fail();
            }
        }

        private void reveal() {
            if (!prepared || player == null || shade.getTag() != null) return;
            shade.setTag(Boolean.TRUE);
            shade.setBackgroundColor(VIDEO_SCRIM);
            removeCallbacks(prepareTimeout);
        }

        private void fitVideo() {
            if (videoWidth <= 0 || videoHeight <= 0 || getWidth() <= 0 || getHeight() <= 0) return;
            float scale = Math.max(getWidth() / (float) videoWidth, getHeight() / (float) videoHeight);
            Matrix transform = new Matrix();
            transform.setScale(videoWidth * scale / getWidth(), videoHeight * scale / getHeight(),
                getWidth() * 0.5f, getHeight() * 0.5f);
            setTransform(transform);
        }

        private void fail() {
            failed = true;
            stopVideo();
        }

        void stopVideo() {
            removeCallbacks(prepareTimeout);
            shade.setTag(null);
            shade.setBackgroundColor(BG);
            prepared = false;
            MediaPlayer previous = player;
            player = null;
            if (previous != null) {
                previous.setOnPreparedListener(null);
                previous.setOnVideoSizeChangedListener(null);
                previous.setOnErrorListener(null);
                previous.setOnInfoListener(null);
                previous.release();
            }
            if (surface != null) {
                surface.release();
                surface = null;
            }
        }

        @Override public void onSurfaceTextureAvailable(SurfaceTexture texture, int width, int height) {
            activate();
        }

        @Override public void onSurfaceTextureSizeChanged(SurfaceTexture texture, int width, int height) {
            fitVideo();
        }

        @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture texture) {
            stopVideo();
            return true;
        }

        @Override public void onSurfaceTextureUpdated(SurfaceTexture texture) {
            if (prepared) reveal();
        }

        @Override protected void onDetachedFromWindow() {
            stopVideo();
            super.onDetachedFromWindow();
        }
    }

    private void present(LinearLayout panel, Runnable cancel) {
        if (!alive()) return;
        backAction = cancel;
        if (stage == null) {
            stage = new Stage(panel);
            activity.setContentView(stage);
        } else {
            stage.setPanel(panel);
        }
        stage.video.activate();
    }

    void resume() {
        resumed = true;
        if (stage != null) stage.video.activate();
    }

    void pause() {
        resumed = false;
        if (stage != null) stage.video.stopVideo();
    }

    boolean handleBack() {
        if (stage == null) return false;
        if (backAction != null) backAction.run();
        return true;
    }

    void dispose() {
        pause();
        if (stage != null) {
            stage.removeAllViews();
            stage = null;
        }
        dismiss();
    }

    void dismiss() {
        backAction = null;
        if (stage != null) stage.content.removeAllViews();
        progressTitle = null;
        progressValue = null;
        progressDetail = null;
        progressTrack = null;
    }
}
