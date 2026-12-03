#!/usr/bin/env python3
from pathlib import Path
import os
import re
import shlex
import subprocess
import tempfile


root = Path(__file__).resolve().parents[1]
compiler = shlex.split(os.environ.get("CXX", "c++"))
source = (root / "src/main/jni/Main.cpp").read_text()
start = source.index("EGLBoolean hook_eglSwapBuffers(")
initialization = re.search(r"if\s*\(\s*!g_App\s*\)", source[start:])
if initialization is None:
    raise SystemExit("Could not locate the renderer initialization after its production frame guards")
guard = source[start:start + initialization.start()]
guard += "++rendered; return old_eglSwapBuffers(dpy, surface);\n}\n"

headers = Path(os.environ.get("EGL_INCLUDE_DIR", "/usr/include"))
fallback_headers = Path("/workspace/toolchains/graphics-headers")
if not (headers / "EGL/egl.h").is_file() and fallback_headers.is_dir():
    headers = fallback_headers
if not (headers / "EGL/egl.h").is_file():
    raise SystemExit("Set EGL_INCLUDE_DIR to a directory containing EGL and GLES3 headers")
library_directory = os.environ.get("GLES_LIBRARY_DIR", "")
fallback_libraries = Path("/workspace/toolchains/graphics-libs/usr/lib/x86_64-linux-gnu")
if not library_directory and fallback_libraries.is_dir():
    library_directory = str(fallback_libraries)

with tempfile.TemporaryDirectory(prefix="shaihub-renderer-startup-") as directory:
    output = Path(directory)
    (output / "production-renderer-frame-guard.inc").write_text(guard)
    binary = output / "frame-guards"
    subprocess.run([*compiler, "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
        "-fno-omit-frame-pointer", "-I" + str(output),
        str(root / "tests/renderer_frame_guard_test.cpp"), "-o", str(binary)], check=True)
    environment = dict(os.environ, ASAN_OPTIONS="detect_leaks=0", MESA_SHADER_CACHE_DISABLE="true")
    subprocess.run([str(binary)], env=environment, check=True)

    imgui = root / "src/main/jni/ImGui"
    link = ["-Wl,-l:libEGL.so.1,-l:libGLESv2.so.2"]
    if library_directory:
        link = ["-L" + library_directory, "-Wl,-rpath," + library_directory, *link]
    environment["LIBGL_ALWAYS_SOFTWARE"] = "true"
    for fixture in ("renderer_context_test", "graphics_probe_test"):
        binary = output / fixture
        subprocess.run([*compiler, "-std=c++17", "-O1", "-g", "-DIMGUI_IMPL_OPENGL_ES3", "-DETHNIR_LITE=1",
            "-ffunction-sections", "-fdata-sections", "-I" + str(headers), "-I" + str(imgui),
            "-I" + str(root / "src/main/jni"), "-I" + str(root / "src/main/jni/System"),
            str(root / f"tests/{fixture}.cpp"),
            *(str(imgui / name) for name in ("imgui.cpp", "imgui_draw.cpp", "imgui_widgets.cpp",
                "imgui_tables.cpp", "imgui_impl_opengl3.cpp")),
            "-Wl,--gc-sections", *link, "-o", str(binary)], check=True)
        subprocess.run([str(binary)], env=environment, check=True)
