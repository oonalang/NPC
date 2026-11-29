package com.android.support;

import android.app.Activity;
import android.app.Dialog;
import android.content.DialogInterface;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.util.List;
import java.util.Locale;

final class ReleaseUi {
    private static final int BG = 0xff090909;
    private static final int SURFACE = 0xff111111;
    private static final int BORDER = 0xff303030;
    private static final int WHITE = 0xffffffff;
    private static final int MUTED = 0xffa0a0a0;
    private static final int DIM = 0xff777777;

    interface Selection {
        void choose(OnlineRelease release);
    }

    private final Activity activity;
    private Dialog dialog;
    private TextView progressTitle, progressValue, progressDetail;
    private Track progressTrack;

    ReleaseUi(Activity activity) {
        this.activity = activity;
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
        panel.setPadding(dp(22), dp(20), dp(22), dp(18));
        LinearLayout header = row();
        TextView brand = text("SHAI.", 25, WHITE, true);
        brand.setLetterSpacing(0.22f);
        header.addView(brand, new LinearLayout.LayoutParams(0, -2, 1));
        TextView system = label("RELEASE SYSTEM", DIM);
        system.setGravity(Gravity.END);
        header.addView(system, new LinearLayout.LayoutParams(-2, -2));
        add(panel, header, 0);
        line(panel, 15);
        return panel;
    }

    private void heading(LinearLayout panel, String title, String subtitle) {
        add(panel, text(title, 25, WHITE, true), 18);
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
        view.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        view.setLetterSpacing(0.04f);
        view.setMinWidth(0);
        view.setMinimumWidth(0);
        view.setMinHeight(0);
        view.setMinimumHeight(dp(48));
        view.setPadding(dp(12), dp(10), dp(12), dp(10));
        view.setStateListAnimator(null);
        view.setBackground(clickableSurface(primary ? WHITE : BG,
            primary ? WHITE : BORDER, primary ? 0xffd5d5d5 : 0xff242424));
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

    private String editionDescription(OnlineRelease release) {
        if ("noir".equals(release.edition)) return "Full edition";
        if ("lite".equals(release.edition)) return "Lightweight edition";
        return "Comic edition";
    }

    private View edition(final OnlineRelease release, final Selection selection) {
        boolean active = release.active();
        LinearLayout item = row();
        item.setMinimumHeight(dp(76));
        item.setPadding(dp(12), dp(12), dp(12), dp(12));
        item.setBackground(active ? clickableSurface(SURFACE, 0xff454545, 0xff272727)
            : surface(BG, BORDER));

        TextView number = label(editionNumber(release), DIM);
        item.addView(number, new LinearLayout.LayoutParams(dp(30), -2));

        LinearLayout details = column();
        TextView name = text(release.label, 14, active ? WHITE : MUTED, true);
        add(details, name, 0);
        TextView description = text(editionDescription(release) + "  /  " + release.version, 11, MUTED, false);
        description.setMaxLines(2);
        description.setEllipsize(TextUtils.TruncateAt.END);
        add(details, description, 6);
        LinearLayout.LayoutParams descriptionParams = new LinearLayout.LayoutParams(0, -2, 1);
        descriptionParams.rightMargin = dp(8);
        item.addView(details, descriptionParams);

        LinearLayout indicator = column();
        indicator.setGravity(Gravity.END);
        TextView status = label((active ? "● " : "○ ") + release.statusLabel().toUpperCase(Locale.US),
            active ? WHITE : MUTED);
        status.setLetterSpacing(0.025f);
        status.setGravity(Gravity.END);
        add(indicator, status, 0);
        TextView arrow = text(active ? "↗" : "—", 16, active ? WHITE : DIM, false);
        arrow.setGravity(Gravity.END);
        add(indicator, arrow, 5);
        item.addView(indicator, new LinearLayout.LayoutParams(-2, -2));

        item.setContentDescription(release.label + ", " + release.version + ", " + release.statusLabel());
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
        String count = String.format(Locale.US, "%02d", releases.size());
        add(panel, label(count + (releases.size() == 1 ? " RELEASE" : " RELEASES"), DIM), 12);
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
        if (!alive() || dialog == null || !dialog.isShowing() || progressTrack == null) return;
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

    private void present(LinearLayout panel, final Runnable cancel) {
        dismissDialog();
        if (!alive()) return;
        ScrollView scroll = new ScrollView(activity);
        scroll.setFillViewport(false);
        scroll.setBackground(surface(BG, BORDER));
        scroll.addView(panel, new ScrollView.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT));
        Dialog next = new Dialog(activity);
        next.requestWindowFeature(Window.FEATURE_NO_TITLE);
        next.setContentView(scroll);
        next.setCancelable(cancel != null);
        next.setCanceledOnTouchOutside(false);
        if (cancel != null) {
            next.setOnCancelListener(new DialogInterface.OnCancelListener() {
                @Override public void onCancel(DialogInterface ignored) { cancel.run(); }
            });
        }
        Window window = next.getWindow();
        if (window != null) {
            window.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
            window.addFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
            window.setDimAmount(0.72f);
        }
        dialog = next;
        next.show();
        if (window != null) {
            int width = activity.getResources().getDisplayMetrics().widthPixels;
            window.setLayout(Math.max(dp(1), Math.min(dp(520), width - dp(32))),
                WindowManager.LayoutParams.WRAP_CONTENT);
            window.setGravity(Gravity.CENTER);
        }
    }

    private void dismissDialog() {
        if (dialog != null) {
            dialog.dismiss();
            dialog = null;
        }
    }

    void dismiss() {
        dismissDialog();
        progressTitle = null;
        progressValue = null;
        progressDetail = null;
        progressTrack = null;
    }
}
