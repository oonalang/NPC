package com.android.support;

import android.app.Activity;
import android.app.Application;
import android.app.Dialog;
import android.content.ActivityNotFoundException;
import android.content.DialogInterface;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.net.Uri;
import android.net.http.SslError;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.webkit.CookieManager;
import android.webkit.GeolocationPermissions;
import android.webkit.PermissionRequest;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.SslErrorHandler;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.lang.ref.WeakReference;
import java.util.ArrayList;

/** Official Spotify pages in an Activity-owned window. Credentials stay inside WebView. */
public final class SpotifyWindow {
    private static final Handler UI = new Handler(Looper.getMainLooper());
    private static WeakReference<Activity> foreground = new WeakReference<Activity>(null);
    private static Panel panel;
    private static boolean installed;
    private static volatile String message = "Open the window to sign in to Spotify.";

    static synchronized void install(Application application) {
        if (installed) return;
        installed = true;
        application.registerActivityLifecycleCallbacks(new Application.ActivityLifecycleCallbacks() {
            @Override public void onActivityResumed(Activity activity) {
                foreground = new WeakReference<Activity>(activity);
                if (panel != null && panel.owner != activity) dismiss();
            }
            @Override public void onActivityPaused(Activity activity) {
                if (foreground.get() == activity) foreground.clear();
                if (panel != null && panel.owner == activity) dismiss();
            }
            @Override public void onActivityDestroyed(Activity activity) {
                if (foreground.get() == activity) foreground.clear();
                if (panel != null && panel.owner == activity) dismiss();
            }
            @Override public void onActivityCreated(Activity activity, Bundle state) {}
            @Override public void onActivityStarted(Activity activity) {}
            @Override public void onActivityStopped(Activity activity) {}
            @Override public void onActivitySaveInstanceState(Activity activity, Bundle state) {}
        });
    }

    /** JNI entry points; all Activity and WebView work is posted to the UI thread. */
    public static void show() {
        UI.post(new Runnable() {
            @Override public void run() {
                showOnUiThread();
            }
        });
    }

    private static void showOnUiThread() {
        Activity owner = foreground.get();
        if (!valid(owner)) {
            message = "No foreground Activity. Rebuild the APK with the music provider entry.";
            return;
        }
        if (Build.VERSION.SDK_INT < 23) {
            message = "Use Open Spotify on this Android version.";
            return;
        }
        if (panel != null) {
            if (panel.owner == owner) return;
            dismiss();
        }
        try {
            panel = new Panel(owner);
            panel.open();
        } catch (RuntimeException unavailable) {
            dismiss();
            message = "Web player unavailable. Update Android System WebView or use Open Spotify.";
        }
    }

    public static void close() {
        UI.post(new Runnable() {
            @Override public void run() {
                dismiss();
            }
        });
    }

    public static void openExternal() {
        UI.post(new Runnable() {
            @Override public void run() {
                openLink(foreground.get(), SpotifyNavigation.HOME);
            }
        });
    }

    public static String status() { return message; }

    private static boolean valid(Activity activity) {
        return activity != null && !activity.isFinishing() && !activity.isDestroyed();
    }

    private static void openLink(Activity owner, String url) {
        if (!valid(owner) || !SpotifyNavigation.mayOpenExternally(url)) {
            message = "Open Spotify while the game is in the foreground.";
            return;
        }
        try {
            owner.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url))
                    .addCategory(Intent.CATEGORY_BROWSABLE));
        } catch (ActivityNotFoundException | SecurityException unavailable) {
            message = "Install Spotify or a browser to open this link.";
        }
    }

    private static void dismiss() {
        Panel old = panel;
        panel = null;
        if (old != null) old.release();
    }

    private static void flushCookies() {
        try { CookieManager.getInstance().flush(); }
        catch (RuntimeException unavailable) { /* WebView may not be installed. */ }
    }

    private static final class Panel {
        final Activity owner;
        final Dialog dialog;
        final WebView web;
        final TextView origin;
        final LinearLayout root;
        boolean released;
        boolean expanded;
        boolean pageError;
        int width, height;

        Panel(Activity activity) {
            owner = activity;
            dialog = new Dialog(owner, android.R.style.Theme_Material_NoActionBar);
            dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
            dialog.setCanceledOnTouchOutside(false);
            web = new WebView(owner);
            root = new LinearLayout(owner);
            root.setOrientation(LinearLayout.VERTICAL);
            root.setBackgroundColor(Color.rgb(18, 18, 18));
            LinearLayout bar = new LinearLayout(owner);
            bar.setGravity(Gravity.CENTER_VERTICAL);
            bar.setPadding(dp(4), 0, dp(4), 0);
            bar.setBackgroundColor(Color.rgb(29, 29, 29));

            origin = new TextView(owner);
            origin.setText("open.spotify.com");
            origin.setTextColor(Color.WHITE);
            origin.setTextSize(12);
            origin.setSingleLine(true);
            origin.setPadding(dp(8), dp(12), dp(4), dp(12));
            origin.setContentDescription("Spotify address. Drag to move the window.");
            origin.setOnTouchListener(new View.OnTouchListener() {
                float startX, startY;
                int windowX, windowY;
                @Override public boolean onTouch(View view, MotionEvent event) {
                    Window window = dialog.getWindow();
                    if (window == null) return false;
                    if (event.getActionMasked() == MotionEvent.ACTION_DOWN) {
                        WindowManager.LayoutParams params = window.getAttributes();
                        windowX = params.x; windowY = params.y;
                        startX = event.getRawX(); startY = event.getRawY();
                        return true;
                    }
                    if (event.getActionMasked() == MotionEvent.ACTION_MOVE) {
                        place(windowX + Math.round(event.getRawX() - startX),
                                windowY + Math.round(event.getRawY() - startY));
                        return true;
                    }
                    if (event.getActionMasked() == MotionEvent.ACTION_UP) {
                        view.performClick();
                        return true;
                    }
                    return event.getActionMasked() == MotionEvent.ACTION_CANCEL;
                }
            });
            bar.addView(origin, new LinearLayout.LayoutParams(0, dp(44), 1));
            bar.addView(button("Close", new View.OnClickListener() {
                @Override public void onClick(View view) {
                    SpotifyWindow.dismiss();
                }
            }));
            root.addView(bar, new LinearLayout.LayoutParams(-1, dp(44)));
            LinearLayout navigation = new LinearLayout(owner);
            navigation.setGravity(Gravity.CENTER_VERTICAL);
            navigation.setPadding(dp(4), 0, dp(4), 0);
            navigation.addView(button("Back", new View.OnClickListener() {
                @Override public void onClick(View view) {
                    if (web.canGoBack()) web.goBack();
                }
            }));
            navigation.addView(button("Size", new View.OnClickListener() {
                @Override public void onClick(View view) {
                    expanded = !expanded;
                    resize();
                }
            }));
            navigation.addView(button("Open Spotify", new View.OnClickListener() {
                @Override public void onClick(View view) {
                    openLink(owner, SpotifyNavigation.HOME);
                }
            }));
            root.addView(navigation, new LinearLayout.LayoutParams(-1, dp(40)));

            WebSettings settings = web.getSettings();
            settings.setJavaScriptEnabled(true);
            settings.setDomStorageEnabled(true);
            settings.setAllowFileAccess(false);
            settings.setAllowContentAccess(false);
            settings.setAllowFileAccessFromFileURLs(false);
            settings.setAllowUniversalAccessFromFileURLs(false);
            settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
            settings.setMediaPlaybackRequiresUserGesture(true);
            settings.setSupportMultipleWindows(true);
            settings.setJavaScriptCanOpenWindowsAutomatically(false);
            if (Build.VERSION.SDK_INT >= 26) settings.setSafeBrowsingEnabled(true);
            CookieManager cookies = CookieManager.getInstance();
            cookies.setAcceptCookie(true);
            cookies.setAcceptThirdPartyCookies(web, false);
            // Keep the platform user agent. No JS bridges, request interception or login storage.
            web.setBackgroundColor(Color.rgb(18, 18, 18));
            web.setWebViewClient(new WebViewClient() {
                private boolean navigate(String url, boolean gesture) {
                    if (released) return true;
                    if (SpotifyNavigation.mayEmbed(url)) return false;
                    if (gesture && SpotifyNavigation.mayOpenExternally(url)) openLink(owner, url);
                    else message = "This sign-in or link needs Open Spotify.";
                    return true;
                }
                @Override public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                    if (!request.isForMainFrame()) return false;
                    return navigate(request.getUrl().toString(), request.hasGesture());
                }
                @Override public boolean shouldOverrideUrlLoading(WebView view, String url) {
                    return navigate(url, false);
                }
                @Override public void onPageStarted(WebView view, String url, android.graphics.Bitmap icon) {
                    if (released) return;
                    pageError = false;
                    origin.setText(SpotifyNavigation.visibleHost(url));
                    if (!SpotifyNavigation.mayEmbed(url)) {
                        view.stopLoading();
                        message = "This page needs Open Spotify.";
                    }
                }
                @Override public void onPageFinished(WebView view, String url) {
                    if (released) return;
                    flushCookies();
                    if (!pageError && SpotifyNavigation.mayEmbed(url))
                        message = "Spotify window open. Drag the address bar to move it.";
                }
                @Override public void onReceivedError(WebView view, WebResourceRequest request, WebResourceError error) {
                    if (!released && request.isForMainFrame()) {
                        pageError = true;
                        message = "Spotify could not load. Check your connection or use Open Spotify.";
                    }
                }
                @Override public void onReceivedSslError(WebView view, SslErrorHandler handler, SslError error) {
                    handler.cancel();
                    if (released) return;
                    pageError = true;
                    message = "Spotify's secure connection failed. Check the phone's time and network.";
                }
                @Override public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
                    if (!released) {
                        dismiss();
                        message = "Spotify's web renderer closed. Reopen the window or use Open Spotify.";
                    }
                    return true;
                }
            });
            web.setWebChromeClient(new WebChromeClient() {
                @Override public boolean onCreateWindow(WebView view, boolean isDialog, boolean isUserGesture,
                                                         android.os.Message result) {
                    if (!released) message = "This sign-in needs Open Spotify.";
                    return false;
                }
                @Override public void onPermissionRequest(PermissionRequest request) {
                    if (released || foreground.get() != owner || !dialog.isShowing()
                            || !SpotifyNavigation.mayEmbed(request.getOrigin().toString())) {
                        request.deny(); return;
                    }
                    ArrayList<String> allowed = new ArrayList<String>();
                    for (String resource : request.getResources())
                        if (PermissionRequest.RESOURCE_PROTECTED_MEDIA_ID.equals(resource)) allowed.add(resource);
                    if (allowed.isEmpty()) request.deny();
                    else request.grant(allowed.toArray(new String[0]));
                }
                @Override public void onGeolocationPermissionsShowPrompt(String url,
                        GeolocationPermissions.Callback callback) { callback.invoke(url, false, false); }
            });
            root.addView(web, new LinearLayout.LayoutParams(-1, 0, 1));
            dialog.setContentView(root);
            dialog.setOnCancelListener(new DialogInterface.OnCancelListener() {
                @Override public void onCancel(DialogInterface ignored) {
                    SpotifyWindow.dismiss();
                }
            });
            dialog.setOnKeyListener(new DialogInterface.OnKeyListener() {
                @Override public boolean onKey(DialogInterface ignored, int key, KeyEvent event) {
                    if (key != KeyEvent.KEYCODE_BACK) return false;
                    if (event.getAction() == KeyEvent.ACTION_UP) {
                        if (web.canGoBack()) web.goBack(); else SpotifyWindow.dismiss();
                    }
                    return true;
                }
            });
        }

        private Button button(String text, View.OnClickListener listener) {
            Button button = new Button(owner);
            button.setText(text);
            button.setAllCaps(false);
            button.setTextSize(11);
            button.setTextColor(Color.WHITE);
            button.setBackgroundColor(Color.rgb(38, 38, 38));
            button.setMinWidth(0);
            button.setMinimumWidth(0);
            button.setPadding(dp(8), 0, dp(8), 0);
            button.setOnClickListener(listener);
            return button;
        }

        private int dp(int value) {
            return Math.round(value * owner.getResources().getDisplayMetrics().density);
        }

        void open() {
            dialog.show();
            Window window = dialog.getWindow();
            if (window != null) {
                window.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
                window.clearFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
                window.addFlags(WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL);
                window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE
                        | WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN);
            }
            resize();
            message = "Loading Spotify...";
            web.loadUrl(SpotifyNavigation.HOME);
        }

        private void resize() {
            DisplayMetrics metrics = owner.getResources().getDisplayMetrics();
            width = expanded ? metrics.widthPixels : Math.min(metrics.widthPixels,
                    Math.max(dp(320), Math.round(metrics.widthPixels * .78f)));
            height = expanded ? metrics.heightPixels : Math.min(metrics.heightPixels,
                    Math.max(dp(240), Math.round(metrics.heightPixels * .88f)));
            place((metrics.widthPixels - width) / 2, (metrics.heightPixels - height) / 2);
        }

        private void place(int x, int y) {
            Window window = dialog.getWindow();
            if (window == null || released) return;
            DisplayMetrics metrics = owner.getResources().getDisplayMetrics();
            WindowManager.LayoutParams params = window.getAttributes();
            params.gravity = Gravity.TOP | Gravity.LEFT;
            params.width = width; params.height = height;
            params.x = Math.max(0, Math.min(x, Math.max(0, metrics.widthPixels - width)));
            params.y = Math.max(0, Math.min(y, Math.max(0, metrics.heightPixels - height)));
            window.setAttributes(params);
        }

        void release() {
            if (released) return;
            released = true;
            web.stopLoading();
            web.onPause();
            flushCookies();
            root.removeView(web);
            web.removeAllViews();
            web.destroy();
            if (dialog.isShowing()) dialog.dismiss();
            message = "Spotify closed. Login cookies kept on this device.";
        }
    }

    private SpotifyWindow() {}
}
