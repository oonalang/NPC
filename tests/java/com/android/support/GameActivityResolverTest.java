package com.android.support;

import android.app.Activity;

public final class GameActivityResolverTest {
    public static final class RenamedMainActivity extends Activity {
        static { System.setProperty("npc.game.initialized", "yes"); }
    }
    public static void main(String[] args) throws Exception {
        Activity owner = new Activity();
        String name = RenamedMainActivity.class.getName();
        if (!GameActivityResolver.resolve(owner, name).equals(name)) throw new AssertionError("Preferred game activity missing");
        if (System.getProperty("npc.game.initialized") != null) throw new AssertionError("Game initialized during resolution");
        owner.setActivities(name);
        if (!GameActivityResolver.resolve(owner, "missing.Activity").equals(name)) throw new AssertionError("Merged manifest fallback missing");
        if (System.getProperty("npc.game.initialized") != null) throw new AssertionError("Manifest resolution initialized the game");
        owner.setActivities(owner.getClass().getName());
        try {
            GameActivityResolver.resolve(owner, String.class.getName());
            throw new AssertionError("Non-activity or recursive launcher accepted");
        } catch (ClassNotFoundException expected) {
        }
        Class.forName(name, true, GameActivityResolverTest.class.getClassLoader());
        if (!"yes".equals(System.getProperty("npc.game.initialized"))) throw new AssertionError("Fixture did not initialize");
        System.out.println("Activity resolution: preferred/merged-manifest lookup without initialization, wrong-type and launcher recursion rejection passed");
    }
}
