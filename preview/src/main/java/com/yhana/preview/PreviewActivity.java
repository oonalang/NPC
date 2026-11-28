package com.yhana.preview;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Bundle;
import android.text.Editable;
import android.text.SpannableStringBuilder;
import android.view.Choreographer;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.WindowInsets;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;
import android.widget.FrameLayout;
import android.widget.Toast;

import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class PreviewActivity extends Activity {
    private PreviewView preview;
    private boolean imeVisible;

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xff101015);
        root.setOnApplyWindowInsetsListener((view, insets) -> {
            if (Build.VERSION.SDK_INT >= 30) {
                boolean visible = insets.isVisible(WindowInsets.Type.ime());
                if (imeVisible && !visible && preview != null) preview.keyboardHidden();
                imeVisible = visible;
                android.graphics.Insets edges = insets.getInsets(
                        WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout() | WindowInsets.Type.ime());
                view.setPadding(edges.left, edges.top, edges.right, edges.bottom);
            } else {
                view.setPadding(insets.getSystemWindowInsetLeft(), insets.getSystemWindowInsetTop(),
                        insets.getSystemWindowInsetRight(), insets.getSystemWindowInsetBottom());
            }
            return insets;
        });
        preview = new PreviewView(this);
        root.addView(preview);
        setContentView(root);
        if (Build.VERSION.SDK_INT < 30) {
            android.graphics.Rect visible = new android.graphics.Rect();
            root.getViewTreeObserver().addOnGlobalLayoutListener(() -> {
                root.getWindowVisibleDisplayFrame(visible);
                int total = root.getRootView().getHeight();
                boolean showing = total - visible.height() > total / 4;
                if (imeVisible && !showing) preview.keyboardHidden();
                imeVisible = showing;
            });
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        preview.resumePreview();
    }

    @Override
    protected void onPause() {
        preview.pausePreview();
        super.onPause();
    }

    @Override
    public void onBackPressed() {
        preview.toggleMenu();
    }

    private static final class PreviewView extends GLSurfaceView
            implements GLSurfaceView.Renderer, Choreographer.FrameCallback {
        static {
            System.loadLibrary("yhana_preview");
        }

        private final Activity activity;
        private boolean running;
        private boolean keyboardShown;
        private boolean callbackPending;
        private long lastFrame;
        private long lastInteraction;
        private int primaryPointer = -1;
        private volatile boolean nativeReady;
        private volatile boolean keyboardRequested;
        private volatile boolean needsFrames = true;
        private volatile boolean dirty = true;
        private volatile boolean frameQueued;

        PreviewView(Activity activity) {
            super(activity);
            this.activity = activity;
            setEGLContextClientVersion(3);
            setEGLConfigChooser(8, 8, 8, 0, 0, 0);
            setPreserveEGLContextOnPause(false);
            setFocusableInTouchMode(true);
            setRenderer(this);
            setRenderMode(RENDERMODE_WHEN_DIRTY);
        }

        void resumePreview() {
            onResume();
            running = true;
            lastFrame = 0;
            frameQueued = false;
            scheduleFrame();
        }

        void pausePreview() {
            running = false;
            Choreographer.getInstance().removeFrameCallback(this);
            callbackPending = false;
            if (nativeReady) {
                CountDownLatch released = new CountDownLatch(1);
                queueEvent(() -> {
                    nativeDestroy();
                    nativeReady = false;
                    released.countDown();
                });
                try {
                    released.await(1, TimeUnit.SECONDS);
                } catch (InterruptedException interrupted) {
                    Thread.currentThread().interrupt();
                }
            }
            keyboardRequested = false;
            setKeyboard(false);
            onPause();
        }

        private void scheduleFrame() {
            dirty = true;
            lastInteraction = System.nanoTime();
            if (running && !callbackPending) {
                callbackPending = true;
                Choreographer.getInstance().postFrameCallback(this);
            }
        }

        @Override
        public void doFrame(long time) {
            callbackPending = false;
            if (!running) return;
            boolean active = primaryPointer >= 0 || keyboardRequested || time - lastInteraction < 800_000_000L;
            long interval = active ? 33_333_333L : 100_000_000L;
            if (!frameQueued && (dirty || needsFrames) && time - lastFrame >= interval) {
                frameQueued = true;
                dirty = false;
                lastFrame = time;
                requestRender();
            }
            if (frameQueued || dirty || needsFrames) {
                callbackPending = true;
                Choreographer.getInstance().postFrameCallback(this);
            }
        }

        @Override
        public void onSurfaceCreated(GL10 unused, EGLConfig config) {
            nativeReady = nativeCreate(this);
            needsFrames = true;
            post(this::scheduleFrame);
            if (!nativeReady) post(() -> {
                Toast.makeText(activity, "OpenGL ES 3 initialization failed", Toast.LENGTH_LONG).show();
                activity.finish();
            });
        }

        @Override
        public void onSurfaceChanged(GL10 unused, int width, int height) {
            nativeResize(width, height);
            post(this::scheduleFrame);
        }

        @Override
        public void onDrawFrame(GL10 unused) {
            int status = nativeFrame();
            needsFrames = (status & 1) != 0;
            boolean wantsKeyboard = (status & 2) != 0;
            if (wantsKeyboard != keyboardRequested) {
                keyboardRequested = wantsKeyboard;
                post(() -> setKeyboard(wantsKeyboard && running));
            }
            frameQueued = false;
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int action = event.getActionMasked();
            if (action == MotionEvent.ACTION_DOWN) {
                primaryPointer = event.getPointerId(0);
                requestFocus();
            }
            if (action == MotionEvent.ACTION_POINTER_DOWN || action == MotionEvent.ACTION_CANCEL) {
                primaryPointer = -1;
                queueEvent(() -> nativePointer(MotionEvent.ACTION_CANCEL, 0, 0));
                scheduleFrame();
                return true;
            }
            int index = event.findPointerIndex(primaryPointer);
            if (index < 0) return true;
            float x = event.getX(index);
            float y = event.getY(index);
            queueEvent(() -> nativePointer(action, x, y));
            scheduleFrame();
            if (action == MotionEvent.ACTION_UP) {
                primaryPointer = -1;
                performClick();
            }
            return true;
        }

        @Override
        public boolean performClick() {
            super.performClick();
            return true;
        }

        void toggleMenu() {
            boolean editing = keyboardShown || keyboardRequested;
            queueEvent(() -> {
                if (editing) nativeUnfocus();
                else nativeToggle();
            });
            keyboardRequested = false;
            setKeyboard(false);
            scheduleFrame();
        }

        void keyboardHidden() {
            keyboardShown = false;
            keyboardRequested = false;
            queueEvent(PreviewView::nativeUnfocus);
            scheduleFrame();
        }

        private void setKeyboard(boolean show) {
            if (show == keyboardShown) return;
            keyboardShown = show;
            InputMethodManager manager = (InputMethodManager) getContext()
                    .getSystemService(Context.INPUT_METHOD_SERVICE);
            if (show) {
                requestFocus();
                manager.showSoftInput(this, InputMethodManager.SHOW_IMPLICIT);
            } else manager.hideSoftInputFromWindow(getWindowToken(), 0);
        }

        @Override
        public boolean onCheckIsTextEditor() {
            return true;
        }

        @Override
        public InputConnection onCreateInputConnection(EditorInfo info) {
            info.inputType = android.text.InputType.TYPE_CLASS_TEXT
                    | android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
            info.imeOptions = EditorInfo.IME_ACTION_DONE | EditorInfo.IME_FLAG_NO_EXTRACT_UI;
            return new BaseInputConnection(this, false) {
                private final Editable composing = new SpannableStringBuilder();

                @Override
                public Editable getEditable() { return composing; }

                @Override
                public boolean commitText(CharSequence text, int cursor) {
                    String value = text.toString();
                    queueEvent(() -> nativeText(value));
                    composing.clear();
                    scheduleFrame();
                    return true;
                }

                @Override
                public boolean finishComposingText() {
                    if (composing.length() > 0) commitText(composing.toString(), 1);
                    return super.finishComposingText();
                }

                @Override
                public boolean deleteSurroundingText(int before, int after) {
                    if (composing.length() > 0) return super.deleteSurroundingText(before, after);
                    for (int count = 0; count < Math.min(before, 48); ++count) pressKey(KeyEvent.KEYCODE_DEL);
                    return true;
                }

                @Override
                public boolean performEditorAction(int action) {
                    pressKey(KeyEvent.KEYCODE_ENTER);
                    return true;
                }

                @Override
                public boolean sendKeyEvent(KeyEvent event) {
                    return handleKey(event) || super.sendKeyEvent(event);
                }
            };
        }

        private void pressKey(int key) {
            queueEvent(() -> { nativeKey(key, true, 0); nativeKey(key, false, 0); });
            scheduleFrame();
        }

        private boolean handleKey(KeyEvent event) {
            int key = event.getKeyCode();
            boolean supported = event.isPrintingKey() || (key >= 19 && key <= 22)
                    || (key >= 111 && key <= 161) || (key >= 57 && key <= 62)
                    || key == KeyEvent.KEYCODE_DEL || key == KeyEvent.KEYCODE_ENTER
                    || key == KeyEvent.KEYCODE_MENU || key == KeyEvent.KEYCODE_PAGE_UP
                    || key == KeyEvent.KEYCODE_PAGE_DOWN;
            if (!supported) return false;
            boolean down = event.getAction() == KeyEvent.ACTION_DOWN;
            int modifiers = event.getMetaState();
            queueEvent(() -> nativeKey(key, down, modifiers));
            int unicode = event.getUnicodeChar();
            if (down && unicode >= 32 && !event.isCtrlPressed() && !event.isMetaPressed()) {
                String text = new String(Character.toChars(unicode));
                queueEvent(() -> nativeText(text));
            }
            scheduleFrame();
            return true;
        }

        @Override
        public boolean onKeyDown(int key, KeyEvent event) { return handleKey(event) || super.onKeyDown(key, event); }

        @Override
        public boolean onKeyUp(int key, KeyEvent event) { return handleKey(event) || super.onKeyUp(key, event); }

        @Override
        public boolean onKeyPreIme(int key, KeyEvent event) {
            if (key == KeyEvent.KEYCODE_BACK && event.getAction() == KeyEvent.ACTION_UP && keyboardShown) {
                queueEvent(PreviewView::nativeUnfocus);
                keyboardRequested = false;
                setKeyboard(false);
                scheduleFrame();
                return true;
            }
            return super.onKeyPreIme(key, event);
        }

        public String readClipboard() {
            ClipboardManager clipboard = (ClipboardManager) getContext().getSystemService(Context.CLIPBOARD_SERVICE);
            ClipData clip = clipboard.getPrimaryClip();
            CharSequence text = clip != null && clip.getItemCount() > 0 ? clip.getItemAt(0).getText() : null;
            return text != null ? text.toString() : "";
        }

        public void writeClipboard(String text) {
            post(() -> {
                ClipboardManager clipboard = (ClipboardManager) getContext().getSystemService(Context.CLIPBOARD_SERVICE);
                clipboard.setPrimaryClip(ClipData.newPlainText("YHANA", text));
            });
        }

        private static native boolean nativeCreate(PreviewView view);
        private static native void nativeResize(int width, int height);
        private static native int nativeFrame();
        private static native void nativePointer(int action, float x, float y);
        private static native void nativeText(String text);
        private static native void nativeKey(int key, boolean down, int modifiers);
        private static native void nativeUnfocus();
        private static native void nativeToggle();
        private static native void nativeDestroy();
    }
}
