package com.android.support;

import android.app.Activity;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;

final class GameActivityResolver {
    private static final String[] CANDIDATES = {
        "com.garena.game.codm.MainActivity",
        "com.garena.game.codm.CODMainActivity",
        "com.tencent.tmgp.cod.CODMainActivity",
        "com.activision.callofduty.shooter.MainActivity",
        "com.activision.callofduty.shooter.CODMainActivity"
    };

    static String resolve(Activity owner, String preferred) throws ClassNotFoundException {
        if (resolves(owner, preferred)) return preferred;
        for (String name : CANDIDATES) if (resolves(owner, name)) return name;
        try {
            PackageInfo info = owner.getPackageManager().getPackageInfo(owner.getPackageName(), PackageManager.GET_ACTIVITIES);
            if (info.activities != null) for (ActivityInfo activity : info.activities) {
                String name = activity.name;
                if (name != null && name.endsWith("MainActivity") && resolves(owner, name)) return name;
            }
        } catch (PackageManager.NameNotFoundException | SecurityException unavailable) {
        }
        throw new ClassNotFoundException("No game activity is present. Merge this launcher into the matching game APK.");
    }

    private static boolean resolves(Activity owner, String name) {
        if (name == null || name.equals(owner.getClass().getName())) return false;
        try {
            return Activity.class.isAssignableFrom(Class.forName(name, false, owner.getClassLoader()));
        } catch (ClassNotFoundException | LinkageError missing) {
            return false;
        }
    }
}
