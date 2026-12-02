package com.android.support;

import android.R;
import android.app.AlertDialog;
import android.os.Build;
import android.util.TypedValue;
import android.view.SurfaceView;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;
import java.util.ArrayDeque;
import java.util.Deque;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.Robolectric;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.android.controller.ActivityController;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.LooperMode;
import org.robolectric.shadows.ShadowDialog;
import org.robolectric.shadows.ShadowLooper;
import org.robolectric.shadows.ShadowPausedAsyncTask;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

@RunWith(RobolectricTestRunner.class)
@LooperMode(LooperMode.Mode.PAUSED)
@Config(manifest = Config.NONE, sdk = {29, 30, 31, 32, 33, 34, 35, 36})
public final class LauncherEntryTest {
    @Test public void opensWithItsOwnThemeWithoutStartingNativeContent() {
        Deque<Runnable> background = new ArrayDeque<>();
        ShadowPausedAsyncTask.overrideExecutor(background::addLast);
        try (ActivityController<MainActivity> controller = Robolectric.buildActivity(MainActivity.class)) {
            MainActivity activity = controller.get();
            activity.setTheme(R.style.Theme_NoDisplay);
            controller.setup();
            ShadowLooper.idleMainLooper();
            assertTrue(activity.hasLaunched);
            assertFalse(activity.isFinishing());

            TypedValue noDisplay = new TypedValue();
            assertFalse(activity.getTheme().resolveAttribute(R.attr.windowNoDisplay, noDisplay, true)
                && noDisplay.data != 0);
            View root = activity.findViewById(R.id.content);
            assertNotNull(root);
            assertFalse(containsVideoSurface(root));

            AlertDialog dialog = (AlertDialog) ShadowDialog.getLatestDialog();
            if (dialog == null) {
                assertTrue(containsText(root, "Checking published editions"));
                assertEquals(1, background.size());
            } else {
                assertEquals("Launch Lite", dialog.getButton(AlertDialog.BUTTON_POSITIVE).getText().toString());
                assertTrue(background.isEmpty());
                dialog.getButton(AlertDialog.BUTTON_POSITIVE).performClick();
                ShadowLooper.idleMainLooper();
                assertEquals(1, background.size());
            }
            System.out.println("Android API " + Build.VERSION.SDK_INT + " launcher entry passed");
        }
    }

    private static boolean containsVideoSurface(View view) {
        if (view instanceof SurfaceView) return true;
        if (view instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) view;
            for (int i = 0; i < group.getChildCount(); i++) {
                if (containsVideoSurface(group.getChildAt(i))) return true;
            }
        }
        return false;
    }

    private static boolean containsText(View view, String text) {
        if (view instanceof TextView && ((TextView) view).getText().toString().contains(text)) return true;
        if (view instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) view;
            for (int i = 0; i < group.getChildCount(); i++) {
                if (containsText(group.getChildAt(i), text)) return true;
            }
        }
        return false;
    }
}
