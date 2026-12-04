package com.android.support;

import android.app.Activity;
import android.app.ActionBar;
import android.animation.ValueAnimator;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.media.MediaPlayer;
import android.os.Build;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.animation.OvershootInterpolator;
import android.view.animation.DecelerateInterpolator;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.URL;
import javax.net.ssl.HttpsURLConnection;
import android.view.Surface;
import android.view.TextureView;
import android.util.Log;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.PixelFormat;
import android.graphics.ColorFilter;
import android.graphics.drawable.Drawable;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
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
    private static final int BORDER = 0xff8a8a8a;
    private static final int WHITE = 0xffffffff;
    private static final int MUTED = 0xffa0a0a0;
    private static final int DIM = 0xff777777;
    private static final int MAX_VIDEO_BYTES = 32 * 1024 * 1024;
    private static boolean cacheRunning;
    private static final String CACHE_NAME = "shai-bmOzoOQ-v1.mp4";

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

    private boolean motionEnabled() {
        return Build.VERSION.SDK_INT < 26 || ValueAnimator.areAnimatorsEnabled();
    }

    private boolean alive() {
        return !activity.isFinishing() && !activity.isDestroyed();
    }

    private StateListDrawable clickableSurface(int fill, int stroke, int pressed, boolean edition) {
        StateListDrawable state = new StateListDrawable();
        state.addState(new int[] {android.R.attr.state_pressed}, new FrameDrawable(pressed, WHITE, edition ? FrameDrawable.EDITION : FrameDrawable.PLAIN));
        state.addState(new int[] {android.R.attr.state_focused}, new FrameDrawable(fill, WHITE, edition ? FrameDrawable.EDITION : FrameDrawable.PLAIN));
        state.addState(new int[] {}, new FrameDrawable(fill, stroke, edition ? FrameDrawable.EDITION : FrameDrawable.PLAIN));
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
        view.setTypeface(Typeface.create(medium ? "sans-serif-medium" : "sans-serif", Typeface.NORMAL));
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
        int padding = dp(compact() ? 14 : 23);
        panel.setPadding(padding, dp(14), padding, dp(18));
        panel.setBackground(new FrameDrawable(SURFACE, 0xffa0a0a0, FrameDrawable.PANEL));
        LinearLayout header = row();
        TextView brand = text("SHAI.", compact() ? 19 : 24, WHITE, false);
        brand.setTypeface(LauncherFonts.display(activity));
        brand.setLetterSpacing(0.27f);
        header.addView(brand, new LinearLayout.LayoutParams(0, -2, 1));
        add(panel, header, 0);
        line(panel, 10);
        return panel;
    }

    private void heading(LinearLayout panel, String title, String subtitle) {
        TextView heading = text(title, compact() ? 19 : 25, WHITE, false);
        heading.setTypeface(LauncherFonts.display(activity));
        heading.setLetterSpacing(0.01f);
        add(panel, heading, 10);
        if (subtitle != null && !subtitle.isEmpty()) {
            TextView description = text(subtitle, 11, MUTED, false);
            description.setLetterSpacing(0.10f);
            description.setLineSpacing(dp(3), 1f);
            add(panel, description, 5);
        }
    }

    private Button button(String title, final Runnable action, final boolean primary) {
        Button view = new Button(activity);
        view.setAllCaps(false);
        view.setText(title.toUpperCase(Locale.US));
        view.setTextSize(11);
        view.setTextColor(primary ? BG : WHITE);
        view.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        view.setLetterSpacing(0.22f);
        view.setMinWidth(0);
        view.setMinimumWidth(0);
        view.setMinHeight(0);
        view.setMinimumHeight(dp(44));
        view.setPadding(dp(8), dp(6), dp(8), dp(6));
        view.setStateListAnimator(null);
        view.setBackground(clickableSurface(primary ? 0xb3ffffff : SURFACE,
            primary ? 0xffd5d5d5 : BORDER, primary ? 0xccffffff : 0x73333333, false));
        bindMotion(view);
        view.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View tapped) {
                strike(tapped, primary);
                action.run();
            }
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
        add(panel, footer, 12);
    }

    private boolean shortCatalog() {
        return activity.getResources().getConfiguration().screenHeightDp < 420;
    }

    private String categoryKey(String value) {
        return value.toLowerCase(Locale.US).replaceAll("[^a-z0-9]", "");
    }

    private View edition(int index, String title, String state, final OnlineRelease release,
                         final Selection selection) {
        boolean active = release != null && release.active() && "Active".equals(state);
        LinearLayout item = row();
        item.setMinimumHeight(dp(shortCatalog() ? 40 : 48));
        item.setPadding(0, dp(shortCatalog() ? 5 : 8), dp(compact() ? 8 : 12), dp(shortCatalog() ? 5 : 8));
        item.setBackground(active ? clickableSurface(SURFACE, 0xffa0a0a0, 0x73333333, true)
            : new FrameDrawable(SURFACE, BORDER, FrameDrawable.EDITION));

        TextView number = text(String.format(Locale.US, "%02d", index), 13, MUTED, true);
        number.setGravity(Gravity.CENTER);
        number.setPadding(0, 0, dp(compact() ? 9 : 13), 0);
        item.addView(number, new LinearLayout.LayoutParams(dp(compact() ? 34 : 48), -2));

        TextView name = text(title.toUpperCase(Locale.US), compact() || shortCatalog() ? 12 : 15, active ? WHITE : MUTED, true);
        name.setLetterSpacing(0.06f);
        LinearLayout.LayoutParams nameParams = new LinearLayout.LayoutParams(0, -2, 1);
        nameParams.rightMargin = dp(8);
        item.addView(name, nameParams);

        LinearLayout indicator = row();
        TextView status = label((active ? "● " : "○ ") + state.toUpperCase(Locale.US),
            active ? WHITE : MUTED);
        status.setTextSize(10);
        status.setLetterSpacing(0.09f);
        status.setSingleLine(true);
        indicator.addView(status, new LinearLayout.LayoutParams(-2, -2));
        View separator = new View(activity);
        separator.setBackgroundColor(BORDER);
        LinearLayout.LayoutParams separatorParams = new LinearLayout.LayoutParams(dp(1), dp(26));
        separatorParams.leftMargin = dp(compact() ? 6 : 16);
        separatorParams.rightMargin = dp(compact() ? 6 : 16);
        indicator.addView(separator, separatorParams);
        View arrow = new Arrow(active);
        arrow.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        indicator.addView(arrow, new LinearLayout.LayoutParams(dp(compact() ? 20 : 28), dp(28)));
        item.addView(indicator, new LinearLayout.LayoutParams(-2, -2));

        item.setContentDescription(title + ", " + state);
        item.setEnabled(active);
        if (active) {
            item.setFocusable(true);
            bindMotion(item);
            item.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View tapped) {
                    strike(tapped, true);
                    selection.choose(release);
                }
            });
        }
        return item;
    }

    void showCatalog(List<OnlineRelease> releases, List<PanelPresentation.Category> categories,
                     Selection selection, Runnable refresh, Runnable close) {
        LinearLayout panel = frame();
        boolean shortScreen = shortCatalog();
        if (shortScreen) {
            int padding = dp(compact() ? 14 : 23);
            panel.setPadding(padding, dp(9), padding, dp(10));
        }
        heading(panel, "Select edition.", shortScreen ? null : "Choose your preferred experience.");
        int index = 1;
        int gap = shortScreen ? 5 : 10;
        if (categories.isEmpty()) {
            for (OnlineRelease release : releases) {
                add(panel, edition(index++, release.label, release.statusLabel(), release, selection), gap);
            }
        } else {
            java.util.HashSet<String> matched = new java.util.HashSet<>();
            for (PanelPresentation.Category category : categories) {
                OnlineRelease selected = null;
                for (OnlineRelease release : releases) {
                    if (matched.contains(release.edition)) continue;
                    if (categoryKey(category.id).equals(categoryKey(release.edition))
                        || categoryKey(category.label).equals(categoryKey(release.label))) {
                        selected = release;
                        matched.add(release.edition);
                        break;
                    }
                }
                String state = category.status;
                if ("Active".equals(state)) {
                    if (selected == null) state = "No release";
                    else if (!selected.active()) state = selected.statusLabel();
                }
                add(panel, edition(index++, category.label, state, selected, selection), gap);
            }
        }
        line(panel, shortScreen ? 8 : 14);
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
        progressValue = text("—", 35, WHITE, true);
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

    private boolean compact() {
        int width = activity.getResources().getDisplayMetrics().widthPixels;
        int height = activity.getResources().getDisplayMetrics().heightPixels;
        return contentWidth(width, height) / activity.getResources().getDisplayMetrics().density < 400;
    }

    private final class FrameDrawable extends Drawable {
        private static final int PLAIN = 0, PANEL = 1, EDITION = 2;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path path = new Path();
        private final int fill, border, kind;
        private int opacity = 255;

        FrameDrawable(int fill, int border, int kind) {
            this.fill = fill;
            this.border = border;
            this.kind = kind;
        }

        private void color(int value) {
            paint.setColor(value);
            paint.setAlpha((value >>> 24) * opacity / 255);
        }

        @Override public void draw(Canvas canvas) {
            Rect bounds = getBounds();
            float stroke = Math.max(1f, dp(1) * .65f);
            float left = bounds.left + stroke * .5f, top = bounds.top + stroke * .5f;
            float right = bounds.right - stroke * .5f, bottom = bounds.bottom - stroke * .5f;
            canvas.save();
            canvas.clipRect(bounds);
            paint.setStyle(Paint.Style.FILL);
            color(fill);
            canvas.drawRect(bounds, paint);
            if (kind == EDITION) {
                float segment = dp(compact() ? 28 : 39);
                color(0x16ffffff);
                path.reset();
                path.moveTo(left, top);path.lineTo(left + segment + dp(12), top);
                path.lineTo(left + segment - dp(18), bottom);path.lineTo(left, bottom);path.close();
                canvas.drawPath(path, paint);
                paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(stroke);
                color(0xff777777);
                canvas.drawLine(left + segment + dp(12), top, left + segment - dp(18), bottom, paint);
                paint.setStyle(Paint.Style.FILL);
                color(0x06ffffff);
                path.reset();
                float x = bounds.left + bounds.width() * .64f;
                path.moveTo(x, top);path.lineTo(x + dp(18), top);
                path.lineTo(x - dp(14), bottom);path.lineTo(x - dp(48), bottom);path.close();
                canvas.drawPath(path, paint);
            }
            if (kind == PANEL) {
                color(0xffeeeeee);
                for (int i = 0; i < 2; ++i) {
                    float offset = dp(5 + i * 7);
                    path.reset();path.moveTo(left + offset, top);path.lineTo(left + offset + dp(4), top);
                    path.lineTo(left, top + offset + dp(4));path.lineTo(left, top + offset);path.close();
                    canvas.drawPath(path, paint);
                }
                for (int i = 0; i < 3; ++i) {
                    float x = right - dp(15 + i * 8);
                    path.reset();path.moveTo(x, bottom);path.lineTo(x + dp(5), bottom);
                    path.lineTo(x + dp(17), bottom - dp(12));path.lineTo(x + dp(12), bottom - dp(12));path.close();
                    canvas.drawPath(path, paint);
                }
            }
            paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(stroke);
            color(border);
            canvas.drawRect(left, top, right, bottom, paint);
            paint.setStyle(Paint.Style.FILL);
            canvas.restore();
        }

        @Override public void setAlpha(int alpha) { opacity = alpha; invalidateSelf(); }
        @Override public void setColorFilter(ColorFilter filter) { paint.setColorFilter(filter); invalidateSelf(); }
        @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
    }

    private final class Arrow extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final boolean active;

        Arrow(boolean active) { super(activity); this.active = active; }

        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            paint.setColor(active ? WHITE : DIM);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(Math.max(1f, dp(1) * .85f));
            float y = getHeight() * .5f, end = getWidth() - dp(2);
            canvas.drawLine(dp(2), y, end, y, paint);
            if (active) {
                canvas.drawLine(end - dp(7), y - dp(6), end, y, paint);
                canvas.drawLine(end - dp(7), y + dp(6), end, y, paint);
            }
        }
    }

    private final class StageMarks extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);

        StageMarks() { super(activity); setFocusable(false); setClickable(false); }

        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            int width = getWidth(), height = getHeight();
            float inset = dp(18), arm = dp(8), center = width * .5f;
            paint.setStrokeWidth(Math.max(.7f, dp(1) * .45f));
            paint.setStyle(Paint.Style.STROKE);
            paint.setColor(0x28777777);
            canvas.drawCircle(center, height * .5f, height * .46f, paint);
            canvas.drawLine(center, 0, center, height * .12f, paint);
            canvas.drawLine(center, height * .88f, center, height, paint);
            paint.setColor(0x88777777);
            for (int corner = 0; corner < 4; ++corner) {
                float x = (corner & 1) == 0 ? inset : width - inset;
                float y = corner < 2 ? inset : height - inset;
                canvas.drawLine(x - arm, y, x + arm, y, paint);
                canvas.drawLine(x, y - arm, x, y + arm, paint);
            }
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(0xffcccccc);
            canvas.drawCircle(center, height * .08f, Math.max(1f, dp(1)), paint);
            canvas.drawCircle(center, height * .92f, Math.max(1f, dp(1)), paint);
        }
    }

    private int contentWidth(int width, int height) {
        int gutter = dp(16);
        if (width > height && width >= dp(520)) {
            return Math.max(dp(1), Math.min(dp(620), Math.round(width * 0.64f)));
        }
        return Math.max(dp(1), Math.min(dp(520), width - gutter * 2));
    }

    private final class Stage extends FrameLayout {
        private final ScrollView content;
        private final VideoBackground video;
        private final ImpactLayer impacts;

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
            View marks = new StageMarks();
            marks.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            addView(marks, new FrameLayout.LayoutParams(-1, -1));
            content = new ScrollView(activity);
            content.setFillViewport(false);
            content.setVerticalScrollBarEnabled(false);
            content.setOverScrollMode(View.OVER_SCROLL_NEVER);
            content.addView(panel, new ScrollView.LayoutParams(-1, -2));
            addView(content, new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER));
            impacts = new ImpactLayer();
            impacts.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            addView(impacts, new FrameLayout.LayoutParams(-1, -1));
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
            content.getLayoutParams().height = -2;
            super.onMeasure(widthSpec, heightSpec);
            int limit = Math.max(dp(1), Math.round(height * .84f));
            if (content.getMeasuredHeight() > limit) {
                content.getLayoutParams().height = limit;
                super.onMeasure(widthSpec, heightSpec);
            }
        }
    }

    private final class VideoBackground extends TextureView implements TextureView.SurfaceTextureListener {
        private MediaPlayer player;
        private Surface output;
        private boolean prepared, failed, usingCache, cacheChecked, skipCache;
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
            try {
                final MediaPlayer media = new MediaPlayer();
                player = media;
                output = new Surface(texture);
                File cached = new File(activity.getCacheDir(), CACHE_NAME);
                usingCache = !skipCache && cached.isFile() && cached.length() > 16 && cached.length() <= MAX_VIDEO_BYTES;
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
                            Log.w("ReleaseUi", "Video playback failed: " + what + "/" + extra);
                            recoverVideo();
                        }
                        return true;
                    }
                });
                if (usingCache) media.setDataSource(cached.getAbsolutePath());
                else media.setDataSource(VIDEO_URL);
                media.prepareAsync();
            } catch (Exception failure) {
                Log.w("ReleaseUi", "Video background unavailable", failure);
                recoverVideo();
            }
        }

        private void recoverVideo() {
            boolean retry = usingCache;
            release();
            usingCache = false;
            if (retry) {
                skipCache = true;
                new File(activity.getCacheDir(), CACHE_NAME).delete();
                failed = false;
                if (isAvailable()) open(getSurfaceTexture());
            } else failed = true;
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
        @Override public void onSurfaceTextureUpdated(SurfaceTexture texture) {
            if (prepared && !usingCache && !cacheChecked) {
                cacheChecked = true;
                cacheVideo(activity.getCacheDir());
            }
        }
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

    private void bindMotion(final View view) {
        view.setOnTouchListener(new View.OnTouchListener() {
            @Override public boolean onTouch(View target, MotionEvent event) {
                if (!motionEnabled()) return false;
                int action = event.getActionMasked();
                if (action == MotionEvent.ACTION_DOWN) {
                    target.animate().cancel();
                    target.animate().scaleX(.975f).scaleY(.89f).setDuration(75L)
                        .setInterpolator(new DecelerateInterpolator()).start();
                } else if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL) {
                    target.animate().cancel();
                    target.animate().scaleX(1f).scaleY(1f).setDuration(280L)
                        .setInterpolator(new OvershootInterpolator(2.2f)).start();
                }
                return false;
            }
        });
    }

    private void strike(View target, boolean strong) {
        if (stage != null && motionEnabled()) stage.impacts.fire(target, strong);
    }

    private final class ImpactLayer extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path shape = new Path();
        private final int[] targetPosition = new int[2];
        private final int[] layerPosition = new int[2];
        private long started = -1L;
        private float cx, cy, rx, ry;
        private boolean strong;

        ImpactLayer() {
            super(activity);
            setClickable(false);
            setFocusable(false);
        }

        void fire(View target, boolean heavy) {
            target.getLocationOnScreen(targetPosition);
            getLocationOnScreen(layerPosition);
            cx = targetPosition[0] - layerPosition[0] + target.getWidth() * .5f;
            cy = targetPosition[1] - layerPosition[1] + target.getHeight() * .5f;
            rx = Math.max(dp(18), target.getWidth() * .5f);
            ry = Math.max(dp(12), target.getHeight() * .5f);
            strong = heavy;
            started = SystemClock.uptimeMillis();
            invalidate();
        }

        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            if (started < 0L || !motionEnabled()) return;
            float t = (SystemClock.uptimeMillis() - started) / 520f;
            if (t >= 1f) { started = -1L; return; }
            float ease = 1f - (1f - t) * (1f - t) * (1f - t);
            float opacity = (1f - t) * (1f - t);
            int rays = strong ? 18 : 9;
            paint.setStyle(Paint.Style.FILL);
            for (int i = 0; i < rays; ++i) {
                double angle = (i + .21 * Math.sin(i * 11.7)) * Math.PI * 2 / rays;
                float dx = (float)Math.cos(angle), dy = (float)Math.sin(angle);
                float distance = 1f / (float)Math.max(Math.abs(dx) / rx, Math.abs(dy) / ry);
                float x = cx + dx * (distance + dp(5) + ease * dp(25));
                float y = cy + dy * (distance + dp(5) + ease * dp(25));
                float length = dp(10 + (i % 4) * 5) * (1f + ease);
                float half = dp(2 + i % 3) * (1f - t * .7f);
                shape.reset();
                shape.moveTo(x - dy * half, y + dx * half);
                shape.lineTo(x + dx * length, y + dy * length);
                shape.lineTo(x + dy * half, y - dx * half);
                shape.close();
                paint.setColor(0xffffffff);
                paint.setAlpha((int)(opacity * (i % 3 == 0 ? 255 : 150)));
                canvas.drawPath(shape, paint);
            }
            if (strong && t < .38f) {
                float f = 1f - t / .38f;
                paint.setColor(0xffffffff);
                paint.setAlpha((int)(f * 95));
                shape.reset();
                shape.moveTo(cx - rx - dp(12), cy + ry);
                shape.lineTo(cx - rx + dp(20), cy - ry);
                shape.lineTo(cx + rx * .32f, cy - ry);
                shape.lineTo(cx + rx * .13f, cy + ry);
                shape.close();
                canvas.drawPath(shape, paint);
            }
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(Math.max(1f, dp(1)));
            paint.setColor(0xffffffff);
            paint.setAlpha((int)(opacity * 125));
            float expand = dp(5) + dp(15) * ease;
            canvas.drawRect(cx - rx - expand, cy - ry - expand,
                cx + rx + expand, cy + ry + expand, paint);
            if (isShown()) postInvalidateOnAnimation();
        }
    }

    private static synchronized void cacheVideo(final File directory) {
        final File destination = new File(directory, CACHE_NAME);
        if (cacheRunning || (destination.isFile() && destination.length() > 16)) return;
        cacheRunning = true;
        new Thread(new Runnable() {
            @Override public void run() {
                HttpsURLConnection connection = null;
                File pending = null;
                try {
                    pending = File.createTempFile("shai-video-", ".part", directory);
                    connection = (HttpsURLConnection)new URL(VIDEO_URL).openConnection();
                    connection.setInstanceFollowRedirects(false);
                    connection.setConnectTimeout(8000);
                    connection.setReadTimeout(10000);
                    connection.setRequestProperty("Accept", "video/mp4");
                    if (connection.getResponseCode() != 200) return;
                    long length = connection.getContentLength();
                    if (length > MAX_VIDEO_BYTES) return;
                    int count = 0;
                    byte[] prefix = new byte[12];
                    byte[] buffer = new byte[16384];
                    try (InputStream input = connection.getInputStream();
                         FileOutputStream output = new FileOutputStream(pending)) {
                        int read;
                        while ((read = input.read(buffer)) != -1) {
                            if (read > MAX_VIDEO_BYTES - count) return;
                            if (count < prefix.length) System.arraycopy(buffer, 0, prefix, count,
                                Math.min(read, prefix.length - count));
                            count += read;
                            output.write(buffer, 0, read);
                        }
                    }
                    if (count < prefix.length || (length >= 0 && length != count)
                        || prefix[4] != 'f' || prefix[5] != 't' || prefix[6] != 'y' || prefix[7] != 'p') return;
                    if (!pending.renameTo(destination)) Log.w("ReleaseUi", "Video cache rename failed");
                } catch (Exception failure) {
                    Log.w("ReleaseUi", "Video cache unavailable", failure);
                } finally {
                    if (connection != null) connection.disconnect();
                    if (pending != null && pending.exists()) pending.delete();
                    synchronized (ReleaseUi.class) { cacheRunning = false; }
                }
            }
        }, "SHAI-video-cache").start();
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
        if (motionEnabled()) {
            panel.setAlpha(.25f);
            panel.setScaleX(.96f);
            panel.setScaleY(.91f);
            panel.setTranslationY(dp(10));
            panel.animate().alpha(1f).scaleX(1f).scaleY(1f).translationY(0f)
                .setDuration(330L).setInterpolator(new OvershootInterpolator(1.15f)).start();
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

    void dispose() {
        clearStage();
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
