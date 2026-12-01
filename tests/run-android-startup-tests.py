#!/usr/bin/env python3
from pathlib import Path
import os
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='npc-android-startup-') as folder:
    output = Path(folder)
    include = output/'include'
    (include/'android').mkdir(parents=True)
    (include/'android/log.h').write_text('''
#pragma once
typedef enum { ANDROID_LOG_DEBUG=3, ANDROID_LOG_INFO=4, ANDROID_LOG_WARN=5, ANDROID_LOG_ERROR=6 } android_LogPriority;
#ifdef __cplusplus
extern "C" {
#endif
int __android_log_print(int, const char*, const char*, ...);
#ifdef __cplusplus
}
#endif
''')
    common = ['-I'+str(include), '-I'+str(root/'src/main/jni')]
    subprocess.run(['cc', '-std=c11', '-D_GNU_SOURCE', '-DPAGE_SIZE=4096', '-ffunction-sections', '-fdata-sections',
        *common, '-c', str(root/'src/main/jni/SDK/Xhook/xh_util.c'), '-o', str(output/'xhook.o')], check=True)
    for directory in ['Substrate', 'And64InlineHook']:
        binary = output/directory
        subprocess.run(['c++', '-std=c++17', '-O1', '-g', '-D__aarch64__', '-ffunction-sections', '-fdata-sections',
            *common, str(root/'tests/android_page_test.cpp'), str(root/'src/main/jni'/directory/'And64InlineHook.cpp'),
            str(output/'xhook.o'), '-Wl,--gc-sections,--wrap=sysconf,--wrap=mprotect', '-o', str(binary)], check=True)
        for page in ['4096', '16384']:
            for denied in ['0', '1']:
                env = dict(os.environ, NPC_TEST_PAGE_SIZE=page, NPC_TEST_DENY_PROTECT=denied)
                subprocess.run([str(binary)], env=env, check=True)
    classes = output/'classes'
    source = (root/'src/main/jni/CaptureOverlay/HideRecord.h').read_text()
    start = source.index('extern "C" void SetANativeActivityVM(JavaVM* vm)\n{')
    (output/'production-vm.inc').write_text(source[start:source.index('static jobject GetCurrentActivity', start)])
    source = (root/'src/main/jni/Main.cpp').read_text()
    start = source.index('EGLBoolean hook_eglSwapBuffers(')
    initialization = re.search(r'if\s*\(\s*!g_App\s*\)\s*\{', source[start:])
    assert initialization
    (output/'production-swap-prefix.inc').write_text(source[start:start+initialization.start()]
        + '    ++renderCalls; return EGL_TRUE;\n}\n')
    subprocess.run(['c++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer',
        '-I'+str(output), str(root/'tests/android_bootstrap_test.cpp'), '-o', str(output/'bootstrap')], check=True)
    subprocess.run([str(output/'bootstrap')], check=True)
    classes.mkdir()
    subprocess.run(['java', '--module', 'jdk.compiler/com.sun.tools.javac.Main', '-source', '8', '-target', '8',
        '-d', str(classes), str(root/'src/main/java/com/android/support/NativeLibrary.java'),
        str(root/'tests/java/com/android/support/NativeLibraryTest.java')], check=True)
    subprocess.run(['java', '-cp', str(classes), 'com.android.support.NativeLibraryTest', *sys.argv[1:]], check=True)
    stubs = {
        'android/app/Activity.java': '''package android.app;
public class Activity {
    private final android.content.pm.PackageManager manager = new android.content.pm.PackageManager();
    public ClassLoader getClassLoader() { return getClass().getClassLoader(); }
    public String getPackageName() { return "fixture"; }
    public android.content.pm.PackageManager getPackageManager() { return manager; }
    public void setActivities(String... names) {
        manager.info.activities = new android.content.pm.ActivityInfo[names.length];
        for (int i=0;i<names.length;i++) { manager.info.activities[i]=new android.content.pm.ActivityInfo(); manager.info.activities[i].name=names[i]; }
    }
}''',
        'android/content/pm/ActivityInfo.java': 'package android.content.pm; public class ActivityInfo { public String name; }',
        'android/content/pm/PackageInfo.java': 'package android.content.pm; public class PackageInfo { public ActivityInfo[] activities; }',
        'android/content/pm/PackageManager.java': '''package android.content.pm;
public class PackageManager {
    public static final int GET_ACTIVITIES=1;
    public final PackageInfo info = new PackageInfo();
    public PackageInfo getPackageInfo(String name,int flags) throws NameNotFoundException { return info; }
    public static class NameNotFoundException extends Exception {}
}'''
    }
    sources = []
    for name, text in stubs.items():
        path = output/'stubs'/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        sources.append(str(path))
    resolver_classes = output/'resolver-classes'
    resolver_classes.mkdir()
    subprocess.run(['java', '--module', 'jdk.compiler/com.sun.tools.javac.Main', '-source', '8', '-target', '8',
        '-d', str(resolver_classes), *sources, str(root/'src/main/java/com/android/support/GameActivityResolver.java'),
        str(root/'tests/java/com/android/support/GameActivityResolverTest.java')], check=True)
    subprocess.run(['java', '-cp', str(resolver_classes), 'com.android.support.GameActivityResolverTest'], check=True)
