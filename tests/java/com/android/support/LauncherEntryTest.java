package com.android.support;

import android.R;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.os.Build;
import android.util.TypedValue;
import android.view.SurfaceView;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.TextView;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.util.ArrayDeque;
import java.util.Deque;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.Robolectric;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.android.controller.ActivityController;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.GraphicsMode;
import org.robolectric.annotation.LooperMode;
import org.robolectric.shadows.ShadowLooper;
import org.robolectric.shadows.ShadowPausedAsyncTask;
import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@LooperMode(LooperMode.Mode.PAUSED)
@Config(manifest = Config.NONE, sdk = {29, 36})
public final class LauncherEntryTest {
    private final Deque<Runnable> background = new ArrayDeque<>();
    @Before public void setup() throws Exception {
        ShadowPausedAsyncTask.overrideExecutor(background::addLast);
        FixtureActivity.fixture = TestReleases.catalog(); FixtureActivity.fail = false;
    }
    private void complete() {
        assertEquals(1, background.size()); background.removeFirst().run(); ShadowLooper.idleMainLooper();
    }
    private static View root(MainActivity activity) { return activity.findViewById(R.id.content); }
    private static View tagged(MainActivity activity, String tag) { return root(activity).findViewWithTag(tag); }
    private static String status(MainActivity activity) { return ((TextView) tagged(activity, "status")).getText().toString(); }

    @Test @Config(sdk = {29, 30, 31, 32, 33, 34, 35, 36})
    public void opensWithItsOwnThemeWithoutStartingNativeContent() {
        try (ActivityController<MainActivity> controller = Robolectric.buildActivity(MainActivity.class)) {
            MainActivity activity = controller.get(); activity.setTheme(R.style.Theme_NoDisplay); controller.setup();
            assertTrue(activity.hasLaunched); assertFalse(activity.isFinishing());
            TypedValue noDisplay = new TypedValue();
            assertFalse(activity.getTheme().resolveAttribute(R.attr.windowNoDisplay, noDisplay, true) && noDisplay.data != 0);
            assertFalse(containsVideo(root(activity))); assertEquals(1, background.size());
            assertFalse(tagged(activity, "launch").isEnabled());
            assertTrue(status(activity).contains("Checking published libraries"));
            System.out.println("Android API " + Build.VERSION.SDK_INT + " static launcher entry passed");
        }
    }

    @Test public void selectsAcrossCatalogAndBlocksUnavailableLibraries() throws Exception {
        try (ActivityController<FixtureActivity> controller = Robolectric.buildActivity(FixtureActivity.class).setup()) {
            FixtureActivity activity = controller.get(); complete();
            assertEquals(4, ((ViewGroup) tagged(activity, "libraries")).getChildCount());
            tagged(activity, "library:libshai-ethnir-noir.so").performClick(); assertFalse(tagged(activity, "launch").isEnabled());
            tagged(activity, "library:SHAISIM.so").performClick(); assertFalse(tagged(activity, "launch").isEnabled());
            tagged(activity, "library:libethnir-lite.so").performClick(); assertTrue(tagged(activity, "launch").isEnabled());
            tagged(activity, "library:libshaicom.so").performClick();
            tagged(activity, "launch").performClick(); assertFalse(tagged(activity, "refresh").isEnabled());
            assertFalse(tagged(activity, "library:libethnir-lite.so").isEnabled()); complete();
            assertEquals("libshaicom.so", activity.prepared); assertEquals("libshaicom.so", activity.launched);
        }
    }

    @Test public void catalogErrorAndEmptyCatalogCanBeRetried() throws Exception {
        FixtureActivity.fail = true;
        try (ActivityController<FixtureActivity> controller = Robolectric.buildActivity(FixtureActivity.class).setup()) {
            FixtureActivity activity = controller.get(); complete();
            assertTrue(status(activity).contains("Tap Refresh")); assertFalse(tagged(activity, "launch").isEnabled());
            FixtureActivity.fail = false;
            FixtureActivity.fixture = new OnlineRelease.Catalog(java.util.Collections.emptyList(), 0);
            tagged(activity, "refresh").performClick(); complete(); assertTrue(status(activity).contains("No libraries"));
            FixtureActivity.fixture = TestReleases.catalog(); tagged(activity, "refresh").performClick(); complete();
            assertEquals(4, ((ViewGroup) tagged(activity, "libraries")).getChildCount());
        }
    }

    @Test public void destroyingActivityCancelsPendingCatalog() {
        ActivityController<FixtureActivity> controller = Robolectric.buildActivity(FixtureActivity.class).setup();
        FixtureActivity activity = controller.get(); controller.pause().stop().destroy();
        complete(); assertNull(activity.prepared); assertNull(activity.launched);
    }

    @Test @Config(sdk = 29) @GraphicsMode(GraphicsMode.Mode.NATIVE)
    public void capturesStaticPortraitAndLandscape() throws Exception {
        String output = System.getProperty("launcher.capture.dir");
        if (output == null) return;
        try (ActivityController<FixtureActivity> controller = Robolectric.buildActivity(FixtureActivity.class).setup()) {
            FixtureActivity activity = controller.get(); complete(); tagged(activity, "library:libethnir-lite.so").performClick();
            for (int[] size : new int[][]{{420, 900}, {900, 560}}) {
                View view = root(activity);
                view.measure(View.MeasureSpec.makeMeasureSpec(size[0], View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(size[1], View.MeasureSpec.EXACTLY));
                view.layout(0, 0, size[0], size[1]);
                view.measure(View.MeasureSpec.makeMeasureSpec(size[0], View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(size[1], View.MeasureSpec.EXACTLY));
                view.layout(0, 0, size[0], size[1]);
                Bitmap bitmap = Bitmap.createBitmap(size[0], size[1], Bitmap.Config.ARGB_8888); view.draw(new Canvas(bitmap));
                File folder = new File(output); folder.mkdirs();
                try (FileOutputStream file = new FileOutputStream(new File(folder, "launcher-" + size[0] + ".png"))) { bitmap.compress(Bitmap.CompressFormat.PNG, 100, file); }
                bitmap.recycle(); assertFalse(containsVideo(view));
            }
        }
    }

    private static boolean containsVideo(View view) {
        if (view instanceof SurfaceView || view instanceof android.view.TextureView) return true;
        if (view instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) view;
            for (int i = 0; i < group.getChildCount(); i++) if (containsVideo(group.getChildAt(i))) return true;
        }
        return false;
    }
    public static class FixtureActivity extends MainActivity {
        static OnlineRelease.Catalog fixture; static boolean fail;
        String prepared, launched;
        @Override protected OnlineRelease.Catalog loadCatalog() throws Exception { if (fail) throw new IOException("Fixture unavailable"); return fixture; }
        @Override protected File prepareLibrary(OnlineRelease release, LibraryStore.Progress update) throws Exception {
            prepared = release.name; File file = LibraryStore.library(getFilesDir(), release);
            file.getParentFile().mkdirs(); Files.write(file.toPath(), TestReleases.binary(release.name.equals("libshaicom.so") ? "shaicom" : "lite")); update.update(100); return file;
        }
        @Override protected void launchLibrary(File file, OnlineRelease release) { launched = release.name; }
    }
}
