package app.shaihub.graphicscheck;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import android.system.OsConstants;
import android.view.View;
import android.view.WindowInsets;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;
import java.util.Arrays;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class GraphicsCheckActivity extends Activity {
    private GLSurfaceView surface;
    private TextView output;
    private String deviceReport;
    private String currentReport;
    private int surfaceWidth;
    private int surfaceHeight;
    private int contextCount;

    private static native String runGraphicsCheck(int width, int height);

    private int dp(int size) {
        return Math.round(size * getResources().getDisplayMetrics().density);
    }

    private TextView text(String value, int size) {
        TextView view = new TextView(this);
        view.setText(value);
        view.setTextSize(size);
        view.setTextColor(Color.WHITE);
        view.setPadding(0, dp(6), 0, dp(6));
        return view;
    }

    private String gameVersion(String packageName) {
        try {
            PackageInfo info = getPackageManager().getPackageInfo(packageName, 0);
            return packageName + ": " + info.versionName + " (" + info.getLongVersionCode() + ")\n";
        } catch (PackageManager.NameNotFoundException missing) {
            return packageName + ": not visible here\n";
        }
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        final LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.rgb(12, 12, 12));
        root.setPadding(dp(16), dp(16), dp(16), dp(16));
        root.setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() {
            @Override public WindowInsets onApplyWindowInsets(View view, WindowInsets insets) {
                root.setPadding(dp(16) + insets.getSystemWindowInsetLeft(),
                    dp(16) + insets.getSystemWindowInsetTop(),
                    dp(16) + insets.getSystemWindowInsetRight(),
                    dp(16) + insets.getSystemWindowInsetBottom());
                return insets;
            }
        });
        setContentView(root);
        root.addView(text("SHAIHUB Graphics Check", 23));
        root.addView(text("Look for the orange panel, then tap Copy report.", 15));
        root.addView(text("This checks this app's renderer. It cannot inspect the game's graphics API or menu startup.", 13));

        LinearLayout buttons = new LinearLayout(this);
        final Button copy = new Button(this);
        copy.setText("Copy report");
        copy.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View view) {
                ClipboardManager clipboard = (ClipboardManager)getSystemService(CLIPBOARD_SERVICE);
                clipboard.setPrimaryClip(ClipData.newPlainText("SHAIHUB graphics report", currentReport));
                Toast.makeText(GraphicsCheckActivity.this, "Report copied", Toast.LENGTH_SHORT).show();
            }
        });
        buttons.addView(copy, new LinearLayout.LayoutParams(0, -2, 1));
        final Button rerun = new Button(this);
        rerun.setText("Run again");
        rerun.setEnabled(false);
        rerun.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View view) {
                showResult("Waiting for a graphics frame...");
                surface.requestRender();
            }
        });
        buttons.addView(rerun, new LinearLayout.LayoutParams(0, -2, 1));
        root.addView(buttons);
        ScrollView scroll = new ScrollView(this);
        output = text("", 13);
        output.setTextIsSelectable(true);
        output.setTypeface(android.graphics.Typeface.MONOSPACE);
        scroll.addView(output);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));

        ActivityManager manager = (ActivityManager)getSystemService(ACTIVITY_SERVICE);
        int advertisedGles = manager.getDeviceConfigurationInfo().reqGlEsVersion;
        long pageSize = Os.sysconf(OsConstants._SC_PAGESIZE);
        deviceReport = "SHAIHUB standalone graphics report\n"
            + "Device: " + Build.MANUFACTURER + " " + Build.MODEL + "\n"
            + "Android: " + Build.VERSION.RELEASE + " (API " + Build.VERSION.SDK_INT + ")\n"
            + "OS build: " + Build.DISPLAY + "\n"
            + "ABIs: " + Arrays.toString(Build.SUPPORTED_ABIS) + "\n"
            + "64-bit process: " + Process.is64Bit() + "\n"
            + "Runtime page size: " + pageSize + " bytes\n"
            + "Advertised GLES: " + (advertisedGles >> 16) + "." + (advertisedGles & 65535) + "\n"
            + gameVersion("com.garena.game.codm")
            + gameVersion("com.activision.callofduty.shooter") + "\n"
            + "Scope: this app's standard Android GLES surface. The game's graphics API, library loading, and menu callback are untested.\n\n";
        showResult("Waiting for a graphics frame...");
        try {
            // Keep load errors visible in the report instead of failing a static initializer.
            System.loadLibrary("graphicscheck");
        } catch (UnsatisfiedLinkError error) {
            showResult("Native library load: FAIL\n" + error.toString());
            return;
        } catch (SecurityException error) {
            showResult("Native library load: FAIL\n" + error.toString());
            return;
        }
        if (advertisedGles < 0x00030000) {
            showResult("Native library load: PASS\nGraphics check skipped: GLES 3.0 is not advertised.");
            return;
        }
        surface = new GLSurfaceView(this);
        surface.setEGLContextClientVersion(3);
        surface.setEGLConfigChooser(8, 8, 8, 8, 0, 0);
        surface.setRenderer(new GLSurfaceView.Renderer() {
            @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
                ++contextCount;
            }
            @Override public void onSurfaceChanged(GL10 gl, int width, int height) {
                surfaceWidth = width;
                surfaceHeight = height;
            }
            @Override public void onDrawFrame(GL10 gl) {
                final String result = "Native library load: PASS\nSurface creations: " + contextCount + "\n"
                    + runGraphicsCheck(surfaceWidth, surfaceHeight);
                runOnUiThread(new Runnable() {
                    @Override public void run() { showResult(result); }
                });
            }
        });
        surface.setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
        // All native objects are released per check. A recreated surface starts a fresh check.
        root.addView(surface, 3, new LinearLayout.LayoutParams(-1, dp(120)));
        rerun.setEnabled(true);
    }

    private void showResult(String result) {
        currentReport = deviceReport + result;
        output.setText(currentReport);
    }

    @Override protected void onPause() {
        if (surface != null) surface.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (surface != null) {
            surface.onResume();
            surface.requestRender();
        }
    }
}
