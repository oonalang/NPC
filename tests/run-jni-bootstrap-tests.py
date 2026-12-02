#!/usr/bin/env python3
from pathlib import Path
import os
import shlex
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
java = shutil.which("java")
if java is None:
    raise SystemExit("A JDK is required")
java_home = Path(java).resolve().parents[1]
include_override = os.environ.get("JNI_INCLUDE_DIR")
candidates = [Path(include_override)] if include_override else [
    java_home / "include",
    Path("/workspace/toolchains/android-ndk-r22/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include"),
]
headers = next((path for path in candidates if (path / "jni.h").is_file()), None)
if headers is None:
    raise SystemExit("Set JNI_INCLUDE_DIR to a JDK or Android NDK JNI header directory")
source_path = Path(os.environ.get("JNI_BOOTSTRAP_SOURCE", root / "src/main/jni/CaptureOverlay/HideRecord.h"))
source = source_path.read_text()
start = source.index("static JavaVM* g_vm = nullptr;")
end = source.index('extern "C"\nANativeActivity* GetANativeActivity()', start)

fixtures = {
    "android/app/Activity.java": "package android.app; public class Activity {}",
    "android/app/ActivityThread.java": """package android.app;
public class ActivityThread {
    public static ActivityThread currentActivityThread() { return null; }
}""",
    "com/unity3d/player/UnityPlayer.java": """package com.unity3d.player;
public class UnityPlayer {
    public static android.app.Activity currentActivity;
    static {
        System.setProperty("jni.fixture.unity.initialized", "true");
        if (!Boolean.getBoolean("jni.fixture.empty")) currentActivity = new android.app.Activity();
    }
}""",
    "com/android/support/NativeBootstrapTest.java": """package com.android.support;
public class NativeBootstrapTest {
    private static native boolean hasCachedClass();
    private static native void cacheAgain();
    private static native boolean readOnWorker();
    private static native boolean readWithoutCache();
    public static void main(String[] args) {
        System.load(args[0]);
        if (System.getProperty("jni.fixture.unity.initialized") != null)
            throw new AssertionError("Loading the native library initialized UnityPlayer");
        if (args[1].equals("missing")) {
            if (hasCachedClass()) throw new AssertionError("A missing class was retained");
        } else {
            if (!hasCachedClass()) throw new AssertionError("The app class loader's class was lost");
            cacheAgain();
            if (System.getProperty("jni.fixture.unity.initialized") != null)
                throw new AssertionError("Repeated bootstrap initialized UnityPlayer");
            boolean found = args[1].equals("empty") ? readWithoutCache() : readOnWorker();
            if (found == args[1].equals("empty")) throw new AssertionError("Wrong Activity lookup result");
            if (!"true".equals(System.getProperty("jni.fixture.unity.initialized")))
                throw new AssertionError("The Activity was never looked up on demand");
        }
        System.out.println("JNI bootstrap passed, mode=" + args[1]);
    }
}""",
}

with tempfile.TemporaryDirectory(prefix="shaihub-jni-bootstrap-") as directory:
    output = Path(directory)
    (output / "production-jni-bootstrap.inc").write_text(source[start:end])
    jni_headers = output / "jni-include"
    jni_headers.mkdir()
    shutil.copyfile(headers / "jni.h", jni_headers / "jni.h")
    flags = ["-I" + str(jni_headers), "-I" + str(output)]
    if (headers / "linux/jni_md.h").is_file():
        shutil.copyfile(headers / "linux/jni_md.h", jni_headers / "jni_md.h")
        flags.append("-DJNI_ATTACH_USES_VOID")
    library = output / "bootstrap.so"
    subprocess.run([*shlex.split(os.environ.get("CXX", "c++")), "-std=c++17", "-O1", "-g", "-shared", "-fPIC",
        "-pthread", *flags, str(root / "tests/jni_bootstrap_test.cpp"), "-o", str(library)], check=True)
    classes = output / "classes"
    java_sources = []
    for name, content in fixtures.items():
        path = output / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)
        java_sources.append(str(path))
    subprocess.run([java, "--module", "jdk.compiler/com.sun.tools.javac.Main", "-d", str(classes), *java_sources], check=True)
    command = [java, "-Xcheck:jni", "-cp", str(classes), "com.android.support.NativeBootstrapTest", str(library)]
    subprocess.run([*command, "normal"], check=True)
    subprocess.run([java, "-Xcheck:jni", "-Djni.fixture.empty=true", *command[2:], "empty"], check=True)
    (classes / "com/unity3d/player/UnityPlayer.class").unlink()
    subprocess.run([*command, "missing"], check=True)
