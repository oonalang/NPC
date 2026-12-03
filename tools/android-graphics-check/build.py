#!/usr/bin/env python3
"""Build a separate, permission-free ARM64 graphics diagnostic APK."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import zipfile


source = Path(__file__).resolve().parent
root = source.parents[1]
toolchains = Path("/workspace/toolchains")
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("output", type=Path, help="Build directory outside the source tree")
parser.add_argument("--ndk", type=Path, default=os.environ.get("ANDROID_NDK_HOME", toolchains / "android-ndk-r22"))
parser.add_argument("--build-tools", type=Path, default=toolchains / "android-build-tools/android-16")
parser.add_argument("--android-jar", type=Path, default=toolchains / "android-platforms/android-36/android.jar")
args = parser.parse_args()
output = args.output.resolve()
if output == root or root in output.parents:
    raise SystemExit("Choose an output directory outside the source checkout")
output.mkdir(parents=True, exist_ok=True)
classes = output / "classes"
if classes.exists():
    shutil.rmtree(classes)
classes.mkdir()
build_tools = args.build_tools.resolve()
android = args.android_jar.resolve()
prebuilt = args.ndk.resolve() / "toolchains/llvm/prebuilt/linux-x86_64/bin"
compiler = prebuilt / "aarch64-linux-android29-clang++"
for required in (compiler, android, *(build_tools / name for name in ("d8", "aapt2", "zipalign", "apksigner"))):
    if not required.is_file():
        raise SystemExit(f"Required tool not found: {required}")


def run(*command):
    result = subprocess.run([str(item) for item in command], check=True, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.stdout:
        print(result.stdout, end="")
    return result.stdout


revision = run("git", "-C", root, "rev-parse", "HEAD").strip()
dirty = bool(run("git", "-C", root, "status", "--porcelain").strip())
label = revision[:12] + ("-dirty" if dirty else "")
imgui = root / "src/main/jni/ImGui"
library = output / "libgraphicscheck.so"
run(compiler, "-std=c++17", "-shared", "-fPIC", "-O2", "-fvisibility=hidden",
    "-ffunction-sections", "-fdata-sections", "-fstack-protector-strong", "-D_FORTIFY_SOURCE=2",
    "-DETHNIR_LITE=1", "-DIMGUI_IMPL_OPENGL_ES3", f'-DSHAIHUB_CHECK_REVISION="{label}"',
    "-I" + str(imgui), "-I" + str(root / "src/main/jni"), "-I" + str(root / "src/main/jni/System"),
    source / "graphics_check.cpp", *(imgui / name for name in ("imgui.cpp", "imgui_draw.cpp",
        "imgui_widgets.cpp", "imgui_tables.cpp", "imgui_impl_opengl3.cpp")),
    "-lEGL", "-lGLESv3", "-llog", "-landroid", "-static-libstdc++",
    "-Wl,--gc-sections,--strip-all,-z,max-page-size=16384,-z,common-page-size=16384,-z,relro,-z,now,-z,noexecstack",
    "-Wl,-soname,libgraphicscheck.so", "-o", library)

# Check every load segment. ELF alignment and ZIP alignment are independent requirements.
data = library.read_bytes()
assert data[:6] == b"\x7fELF\x02\x01" and struct.unpack_from("<HH", data, 16) == (3, 183)
phoff = struct.unpack_from("<Q", data, 32)[0]
phsize, count = struct.unpack_from("<HH", data, 54)
segments = [struct.unpack_from("<IIQQQQQQ", data, phoff + i * phsize) for i in range(count)]
loads = [segment for segment in segments if segment[0] == 1]
assert loads and all(s[7] >= 16384 and s[2] % 16384 == s[3] % 16384 for s in loads)
assert any(s[0] == 0x6474E552 for s in segments), "Missing GNU RELRO"
assert all(not s[1] & 1 for s in segments if s[0] == 0x6474E551), "Executable stack"

run("java", "--module", "jdk.compiler/com.sun.tools.javac.Main", "-source", "8", "-target", "8",
    "-bootclasspath", android, "-d", classes, source / "GraphicsCheckActivity.java")
jar = output / "classes.jar"
with zipfile.ZipFile(jar, "w", zipfile.ZIP_DEFLATED) as archive:
    for path in sorted(classes.rglob("*.class")):
        archive.write(path, str(path.relative_to(classes)))
dex = output / "dex.zip"
run(build_tools / "d8", "--min-api", "29", "--lib", android, "--output", dex, jar)
unsigned = output / "unsigned.apk"
run(build_tools / "aapt2", "link", "-I", android, "--manifest", source / "AndroidManifest.xml",
    "-A", source / "assets", "-o", unsigned)
with zipfile.ZipFile(dex) as generated, zipfile.ZipFile(unsigned, "a") as apk:
    apk.writestr("classes.dex", generated.read("classes.dex"), compress_type=zipfile.ZIP_DEFLATED)
    apk.write(library, "lib/arm64-v8a/libgraphicscheck.so", compress_type=zipfile.ZIP_STORED)
aligned = output / "aligned.apk"
run(build_tools / "zipalign", "-P", "16", "-f", "4", unsigned, aligned)
keystore = output / "graphics-check.jks"
if not keystore.exists():
    run("keytool", "-genkeypair", "-keystore", keystore, "-storetype", "PKCS12", "-storepass", "android",
        "-keypass", "android", "-alias", "graphicscheck", "-keyalg", "RSA", "-keysize", "2048",
        "-validity", "3650", "-dname", "CN=SHAIHUB Graphics Check")
artifact = output / "SHAIHUB-Graphics-Check.apk"
run(build_tools / "apksigner", "sign", "--ks", keystore, "--ks-key-alias", "graphicscheck",
    "--ks-pass", "pass:android", "--key-pass", "pass:android", "--v2-signing-enabled", "true",
    "--v3-signing-enabled", "true", "--out", artifact, aligned)
signature = run(build_tools / "apksigner", "verify", "--verbose", "--min-sdk-version", "29",
    "--max-sdk-version", "36", artifact)
alignment = run(build_tools / "zipalign", "-c", "-P", "16", "-v", "4", artifact)
badging = run(build_tools / "aapt2", "dump", "badging", artifact)
assert "Verified using v3 scheme (APK Signature Scheme v3): true" in signature
assert "package: name='app.shaihub.graphicscheck'" in badging
assert "minSdkVersion:'29'" in badging and "targetSdkVersion:'36'" in badging
assert "uses-permission:" not in badging
assert "launchable-activity: name='app.shaihub.graphicscheck.GraphicsCheckActivity'" in badging
with zipfile.ZipFile(artifact) as apk:
    assert apk.getinfo("lib/arm64-v8a/libgraphicscheck.so").compress_type == zipfile.ZIP_STORED
    assert "assets/IMGUI-LICENSE.txt" in apk.namelist()
(output / "package-verification.log").write_text(signature + alignment + badging)
(output / "result.json").write_text(json.dumps({"source_commit": revision, "source_dirty": dirty,
    "apk": str(artifact), "sha256": hashlib.sha256(artifact.read_bytes()).hexdigest(),
    "min_api": 29, "target_api": 36, "abi": "arm64-v8a", "elf_page_alignment": 16384,
    "on_device_verification": "pending", "scope": "Standalone Android GLES and production ImGui backend"}, indent=2) + "\n")
print(f"Built {artifact} ({artifact.stat().st_size} bytes)")
