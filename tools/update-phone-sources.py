#!/usr/bin/env python3
"""Install pinned sources; patch only Main.cpp's frame toggles and preserve custom code."""
import argparse
import datetime
import errno
import hashlib
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import tempfile
import time
import urllib.error
import urllib.request
from xml.parsers import expat

REPOSITORY = "https://raw.githubusercontent.com/oonalang/NPC"
MANIFEST = "tools/phone-update.sha256"
MAIN = "src/main/jni/Main.cpp"
ANDROID = "http://schemas.android.com/apk/res/android|"
PROVIDER = "com.android.support.MusicWindowInitProvider"
OLD_FRAME_LINES = (
    b"if(features&&Config.ExtraMenu.WallHack) Patches.A1.Modify();else Patches.A1.Restore();",
    b"if(features&&Config.ExtraMenu.NoCrouch) Patches.NoCrouch.Modify();else Patches.NoCrouch.Restore();",
)
NEW_FRAME_LINES = (
    b"static npc_perf::PatchSwitch wallPatch, crouchPatch;",
    b"wallPatch.Update(Patches.A1,features&&Config.ExtraMenu.WallHack);",
    b"crouchPatch.Update(Patches.NoCrouch,features&&Config.ExtraMenu.NoCrouch);",
)


def with_frame_patch(data):
    """Match one known block, retain line endings, and leave every other byte intact."""
    def matches(lines):
        expression = rb"(?m)^([ \t]*)" + re.escape(lines[0])
        for line in lines[1:]:
            expression += rb"\r?\n\1" + re.escape(line)
        return list(re.finditer(expression + rb"(?=\r?$)", data))
    old, new = matches(OLD_FRAME_LINES), matches(NEW_FRAME_LINES)
    if len(new) == 1 and not old:
        return data
    if len(old) != 1 or new:
        raise ValueError("Main.cpp must contain one recognized WallHack/NoCrouch frame-toggle block; no files were installed")
    match = old[0]
    newline = b"\r\n" if b"\r\n" in match.group(0) else b"\n"
    indentation = match.group(1)
    replacement = newline.join(indentation + line for line in NEW_FRAME_LINES)
    return data[:match.start()] + replacement + data[match.end():]


def with_music_provider(data):
    """Insert only our provider. Expat gives byte positions without rewriting XML."""
    parser = expat.ParserCreate(namespace_separator="|")
    depth = 0
    application_depth = None
    application_end = None
    provider = None

    def start(name, attrs):
        nonlocal depth, application_depth, provider
        depth += 1
        if name == "application":
            if application_depth is not None:
                raise ValueError("Manifest contains more than one application")
            application_depth = depth
        if name == "provider" and depth == (application_depth or -2) + 1:
            if attrs.get(ANDROID + "name") == PROVIDER:
                if provider is not None:
                    raise ValueError("Duplicate Spotify provider entries")
                provider = attrs

    def end(name):
        nonlocal depth, application_end
        if name == "application":
            application_end = parser.CurrentByteIndex
        depth -= 1

    def no_doctype(*unused):
        raise ValueError("A manifest with a DOCTYPE is unsupported")

    parser.StartElementHandler = start
    parser.EndElementHandler = end
    parser.StartDoctypeDeclHandler = no_doctype
    parser.Parse(data, True)
    if application_end is None:
        raise ValueError("No application closing tag in AndroidManifest.xml")
    if provider is not None:
        if provider.get(ANDROID + "exported") != "false" or not provider.get(ANDROID + "authorities"):
            raise ValueError("Existing music provider must be non-exported and have an authority")
        return data
    # A self-closing application has no place for a child in the current text.
    if not data[application_end:].startswith(b"</application"):
        raise ValueError("A self-closing application tag is unsupported")
    line_start = data.rfind(b"\n", 0, application_end) + 1
    indentation = data[line_start:application_end]
    if indentation.strip():
        line_start = application_end
        indentation = b""
    newline = b"\r\n" if b"\r\n" in data else b"\n"
    indent = indentation + b"    "
    entry = newline.join([
        indent + b"<provider",
        indent + b'    android:name="com.android.support.MusicWindowInitProvider"',
        indent + b'    android:authorities="${applicationId}.shai.music.window"',
        indent + b'    android:exported="false"',
        indent + b'    android:initOrder="50" />',
    ]) + newline
    result = data[:line_start] + entry + data[line_start:]
    # Also validates the existing namespace declaration used by the inserted attributes.
    check = expat.ParserCreate(namespace_separator="|")
    check.Parse(result, True)
    return result


def parse_checksums(data):
    files = {}
    for line in data.decode("utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        match = re.fullmatch(r"([0-9a-f]{64})  ([A-Za-z0-9_./-]+)", line)
        if not match:
            raise ValueError("Invalid source checksum entry")
        digest, name = match.groups()
        path = PurePosixPath(name)
        if (path.is_absolute() or ".." in path.parts or str(path) != name
                or path.name.lower() == "main.cpp" or name in files
                or not name.startswith(("src/main/jni/", "src/main/java/com/android/support/", "docs/"))):
            raise ValueError("Unsafe or duplicate source path: " + name)
        files[name] = digest
    if not 1 <= len(files) <= 128:
        raise ValueError("Unexpected source file count")
    return files


def atomic_write(destination, data, mode):
    destination.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary = tempfile.mkstemp(prefix=".shai-update-", dir=destination.parent)
    try:
        with os.fdopen(descriptor, "wb") as output:
            output.write(data)
            output.flush()
            os.fsync(output.fileno())
        try:
            os.chmod(temporary, mode)
        except OSError as error:
            # Android shared storage can allow writes while rejecting chmod.
            if error.errno not in (errno.EPERM, errno.EACCES, errno.ENOTSUP):
                raise
        os.replace(temporary, destination)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)


def install(project, fetch, backup_parent):
    project = Path(project).resolve()
    main = project / MAIN
    manifest = project / "src/main/AndroidManifest.xml"
    if not main.is_file() or not manifest.is_file():
        raise ValueError("Choose the AIDE project folder containing src/main/jni/Main.cpp")
    main_before = main.read_bytes()
    main_expected = with_frame_patch(main_before)
    checksums = parse_checksums(fetch(MANIFEST))
    staged = {}
    print("Downloading and verifying source files...", flush=True)
    for name, expected in checksums.items():
        destination = project / name
        try:
            destination.resolve().relative_to(project)
        except ValueError:
            raise ValueError("Source path points outside the project: " + name)
        data = fetch(name)
        if hashlib.sha256(data).hexdigest() != expected:
            raise ValueError("Checksum mismatch: " + name)
        staged[name] = data
    staged["src/main/AndroidManifest.xml"] = with_music_provider(manifest.read_bytes())
    staged[MAIN] = main_expected
    changed = {name: data for name, data in staged.items()
               if not (project / name).is_file() or (project / name).read_bytes() != data}
    if not changed:
        print("Already up to date. Main.cpp left untouched.")
        return None
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S")
    backup = Path(tempfile.mkdtemp(prefix="SHAI-backup-" + stamp + "-", dir=backup_parent))
    previous = {}
    for name in changed:
        destination = project / name
        if destination.exists():
            if not destination.is_file():
                raise ValueError("Source destination is not a file: " + name)
            old = backup / name
            old.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(destination, old)
            previous[name] = (old.read_bytes(), stat.S_IMODE(destination.stat().st_mode))
        else:
            previous[name] = None
    saved_main = backup / MAIN
    saved_main.parent.mkdir(parents=True, exist_ok=True)
    saved_main.write_bytes(main_before)
    print("Backup: " + str(backup), flush=True)
    applied = []
    try:
        for name, data in changed.items():
            if name == MAIN and main.read_bytes() != main_before:
                raise RuntimeError("Main.cpp changed in another process before its targeted patch")
            old = previous[name]
            atomic_write(project / name, data, old[1] if old else 0o644)
            applied.append(name)
        if main.read_bytes() != main_expected:
            raise RuntimeError("Main.cpp changed in another process during this update")
    except (Exception, KeyboardInterrupt):
        failed_restore = []
        for name in reversed(applied):
            old = previous[name]
            try:
                if old is None:
                    (project / name).unlink(missing_ok=True)
                else:
                    if name == MAIN and main.read_bytes() != main_expected:
                        failed_restore.append(name + " (changed in another process)")
                        continue
                    atomic_write(project / name, old[0], old[1])
            except OSError:
                failed_restore.append(name)
        if failed_restore:
            print("Restore these files from the backup after freeing storage: "
                  + ", ".join(failed_restore), flush=True)
        else:
            print("Update failed; installed source changes were rolled back.", flush=True)
        raise
    print("Updated " + str(len(changed)) + " files.")
    if MAIN in changed:
        print("Main.cpp: only the WallHack/NoCrouch toggle block patched; custom code preserved.")
    else:
        print("Main.cpp left untouched; its toggle block was already current.")
    print("Existing manifest entries kept; music provider added only if absent.")
    print("Rebuild the full APK to include Spotify's Java window and provider.")
    return backup


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ref", required=True, help="Full pinned Git commit ID")
    parser.add_argument("--project", default="/storage/emulated/0/AideProjects/SHAI ULTIMA")
    args = parser.parse_args()
    if not re.fullmatch("[0-9a-f]{40}", args.ref):
        parser.error("--ref must be a full 40-character commit ID")

    def fetch(name):
        url = REPOSITORY + "/" + args.ref + "/" + name
        for attempt in range(3):
            try:
                request = urllib.request.Request(url, headers={"User-Agent": "SHAI-source-updater"})
                with urllib.request.urlopen(request, timeout=45) as response:
                    data = response.read(5 * 1024 * 1024 + 1)
                if len(data) > 5 * 1024 * 1024:
                    raise ValueError("Source file is too large: " + name)
                return data
            except (urllib.error.URLError, TimeoutError):
                if attempt == 2:
                    raise
                time.sleep(1)
        raise RuntimeError("Download failed")

    install(args.project, fetch, Path.home())
    print("Source version: " + args.ref[:12])


if __name__ == "__main__":
    try:
        main()
    except (Exception, KeyboardInterrupt) as error:
        raise SystemExit("Update stopped: " + str(error))
