import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import subprocess
import tempfile
import time


ALLOWED = frozenset("src/main/jni/" + name for name in (
    "Android.mk", "Main.cpp", "Hacks/Feature/Init_Hacks.h",
    "Skin/Thread.h", "System/UI/SkinTab.h", "Skin/GunsmithCamoAppearance.h",
    "System/Hooks/GunsmithCamos.cpp", "System/Hooks/GunsmithCamos.h",
    "System/Core/ConfigState.h", "System/Core/ConfigStorage.h", "System/Core/CosmeticPreferences.h",
    "Lite/Menu.h", "Lite/ProfileVisual.h",
    "System/Core/ConfigManager.h", "System/Core/SaveConfig.h",
    "System/Hooks/ProfileDisplay.cpp", "System/Hooks/ProfileDisplay.h",
    "System/Hooks/ProfileRank.cpp", "System/Hooks/ProfileRank.h",
    "System/Hooks/ProfileStreak.cpp", "System/Hooks/ProfileStreak.h",
))
MAX_FILE = 16 * 1024 * 1024
MAX_TOTAL = 64 * 1024 * 1024


class UpdateError(Exception):
    pass


def relative_path(value):
    if not isinstance(value, str) or not value or "\\" in value:
        raise UpdateError("Invalid relative path in bundle.")
    path = PurePosixPath(value)
    if (path.is_absolute() or str(path) != value or
            any(part in (".", "..") for part in path.parts) or
            any(ord(ch) < 32 or ord(ch) == 127 for ch in value)):
        raise UpdateError("Unsafe relative path in bundle.")
    return value


def checked_path(root, relative=None):
    path = root if relative is None else root / relative
    for part in reversed((path, *path.parents)):
        try:
            mode = part.lstat().st_mode
        except FileNotFoundError:
            continue
        if stat.S_ISLNK(mode):
            raise UpdateError("Symlinks are not supported: " + str(part))
        if part != path and not stat.S_ISDIR(mode):
            raise UpdateError("A parent path is not a directory: " + str(part))
    return path


def read_file(path, missing=False, limit=MAX_FILE):
    try:
        descriptor = os.open(path, os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0) | getattr(os, "O_NONBLOCK", 0))
    except FileNotFoundError:
        if missing:
            return None
        raise UpdateError("Required file is missing: " + str(path))
    with os.fdopen(descriptor, "rb") as stream:
        info = os.fstat(stream.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_size > limit:
            raise UpdateError("Expected a bounded regular file: " + str(path))
        data = stream.read(limit + 1)
        if len(data) > limit:
            raise UpdateError("File exceeds the size limit: " + str(path))
        return data, stat.S_IMODE(info.st_mode)


def git_run(git, folder, patch, *options):
    environment = {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}
    environment.update(GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_GLOBAL=os.devnull,
                       GIT_OPTIONAL_LOCKS="0", LC_ALL="C")
    return subprocess.run(
        [git, "apply", "--whitespace=nowarn", *options, str(patch)], cwd=folder,
        env=environment, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, timeout=30, check=False,
    )


def load_bundle(bundle):
    checked_path(bundle)
    if not bundle.is_dir():
        raise UpdateError("Bundle must be a directory.")
    manifest_path = checked_path(bundle, "profile-update.json")
    try:
        manifest = json.loads(read_file(manifest_path, limit=128 * 1024)[0])
    except (ValueError, UnicodeError) as error:
        raise UpdateError("Bundle manifest is invalid JSON.") from error
    if not isinstance(manifest, dict) or type(manifest.get("version")) is not int or manifest["version"] != 1:
        raise UpdateError("Unsupported bundle version.")
    entries = manifest.get("variants")
    if not isinstance(entries, list) or not 1 <= len(entries) <= 8:
        raise UpdateError("Bundle must contain between one and eight variants.")
    variants, names, total = [], set(), 0
    for entry in entries:
        if not isinstance(entry, dict):
            raise UpdateError("Invalid bundle variant.")
        name = entry.get("name")
        if (not isinstance(name, str) or not 1 <= len(name) <= 120 or name in names or
                any(ord(ch) < 32 or ord(ch) == 127 for ch in name)):
            raise UpdateError("Invalid or duplicate variant name.")
        names.add(name)
        patch_name = relative_path(entry.get("patch"))
        paths = entry.get("paths")
        if not isinstance(paths, list) or not 1 <= len(paths) <= len(ALLOWED):
            raise UpdateError("Invalid variant file list.")
        paths = [relative_path(path) for path in paths]
        if len(set(paths)) != len(paths) or not set(paths) <= ALLOWED:
            raise UpdateError("Variant contains duplicate or unapproved source paths.")
        digest = entry.get("sha256")
        if not isinstance(digest, str) or not re.fullmatch(r"[a-f0-9]{64}", digest):
            raise UpdateError("Invalid patch SHA256.")
        patch = read_file(checked_path(bundle, patch_name))[0]
        total += len(patch)
        if total > MAX_TOTAL or hashlib.sha256(patch).hexdigest() != digest:
            raise UpdateError("Patch size or SHA256 verification failed.")
        variants.append({"name": name, "paths": paths, "patch": patch})
    return variants


def crlf_only(data):
    remaining = data.replace(b"\r\n", b"")
    return b"\r\n" in data and b"\n" not in remaining and b"\r" not in remaining


def prepare_stage(folder, snapshots, paths):
    folder.mkdir()
    for relative in paths:
        original = snapshots[relative]
        if original is not None:
            target = folder / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(original[0].replace(b"\r\n", b"\n") if crlf_only(original[0]) else original[0])
            target.chmod(original[1])


def validate_patch(git, folder, patch, paths):
    result = git_run(git, folder, patch, "--numstat", "-z")
    if result.returncode:
        raise UpdateError("Bundle patch could not be parsed.")
    modified = []
    for line in result.stdout.split(b"\0"):
        if not line:
            continue
        try:
            added, removed, raw_path = line.split(b"\t", 2)
            name = relative_path(raw_path.decode("utf-8"))
        except (ValueError, UnicodeError) as error:
            raise UpdateError("Bundle patch has unsupported paths.") from error
        if not added.isdigit() or not removed.isdigit():
            raise UpdateError("Only text source patches are supported.")
        modified.append(name)
    if len(modified) != len(set(modified)) or set(modified) != set(paths):
        raise UpdateError("Patch paths do not match its manifest.")


def stage_result(folder, paths, snapshots):
    actual = set()
    for directory, directories, files in os.walk(folder, followlinks=False):
        for name in directories + files:
            checked_path(folder, str((Path(directory) / name).relative_to(folder)))
        for name in files:
            actual.add((Path(directory) / name).relative_to(folder).as_posix())
    if actual != set(paths):
        raise UpdateError("Patch produced unexpected files or deleted a source file.")
    result = {relative: read_file(checked_path(folder, relative)) for relative in paths}
    for relative, original in snapshots.items():
        if relative in result and original is not None and crlf_only(original[0]):
            data, mode = result[relative]
            result[relative] = (data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"), mode)
    if sum(len(value[0]) for value in result.values()) > MAX_TOTAL:
        raise UpdateError("Patched source exceeds the total size limit.")
    return result


def unchanged(project, relative, original):
    return read_file(checked_path(project, relative), missing=True) == original


def ensure_parents(path, created):
    missing = []
    parent = path.parent
    while not parent.exists():
        missing.append(parent)
        parent = parent.parent
    for folder in reversed(missing):
        checked_path(folder)
        folder.mkdir()
        created.append(folder)


def atomic_write(path, data, mode):
    descriptor, temporary = tempfile.mkstemp(prefix="." + path.name + ".profile-", dir=path.parent)
    try:
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
            os.fchmod(stream.fileno(), mode)
        os.replace(temporary, path)
    finally:
        try:
            os.unlink(temporary)
        except FileNotFoundError:
            pass


def install_result(project, variant, snapshots, result):
    changed = [name for name in variant["paths"]
               if snapshots[name] is None or snapshots[name][0] != result[name][0]]
    if not changed:
        raise UpdateError("The selected patch makes no source changes.")
    for relative in variant["paths"]:
        if not unchanged(project, relative, snapshots[relative]):
            raise UpdateError("Source changed during verification: " + relative)
    backup = Path(tempfile.mkdtemp(prefix="SHAI-profile-backup-" + time.strftime("%Y%m%d-%H%M%S-") , dir=Path.home()))
    record = {"version": 1, "variant": variant["name"], "files": {}}
    for relative in changed:
        original = snapshots[relative]
        if original is not None:
            target = backup / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(original[0])
        record["files"][relative] = {
            "existed": original is not None,
            "sha256": None if original is None else hashlib.sha256(original[0]).hexdigest(),
            "updated_sha256": hashlib.sha256(result[relative][0]).hexdigest(),
        }
    (backup / "profile-update-backup.json").write_text(json.dumps(record, indent=2), encoding="utf-8")
    written, created = [], []
    try:
        for relative in changed:
            target = checked_path(project, relative)
            ensure_parents(target, created)
            if not unchanged(project, relative, snapshots[relative]):
                raise UpdateError("Source changed before installation: " + relative)
            mode = snapshots[relative][1] if snapshots[relative] is not None else 0o644
            written.append((relative, (result[relative][0], mode)))
            atomic_write(target, result[relative][0], mode)
        for relative, expected in written:
            if not unchanged(project, relative, expected):
                raise UpdateError("Source changed during installation: " + relative)
    except BaseException as error:
        preserved = []
        for relative, expected in reversed(written):
            try:
                original = snapshots[relative]
                if unchanged(project, relative, original):
                    continue
                if not unchanged(project, relative, expected):
                    preserved.append(relative)
                    continue
                target = checked_path(project, relative)
                if original is None:
                    target.unlink()
                else:
                    atomic_write(target, original[0], original[1])
            except (OSError, UpdateError):
                preserved.append(relative)
        for folder in reversed(created):
            try:
                folder.rmdir()
            except OSError:
                pass
        message = "Installation stopped. Original files are backed up at " + str(backup)
        if preserved:
            message += ". Concurrent changes were preserved in " + ", ".join(preserved)
        raise UpdateError(message) from error
    return backup, len(changed)


def apply_update(project, bundle, check=False):
    try:
        project = Path(project).expanduser().resolve(strict=True)
        bundle = Path(bundle).expanduser().resolve(strict=True)
    except OSError as error:
        raise UpdateError("Project and bundle directories must exist.") from error
    checked_path(project)
    if not project.is_dir():
        raise UpdateError("Project must be an existing directory.")
    variants = load_bundle(bundle)
    git = shutil.which("git")
    if not git:
        raise UpdateError("Git is required. Install it in Termux with pkg install git.")
    paths = {path for variant in variants for path in variant["paths"]}
    snapshots = {path: read_file(checked_path(project, path), missing=True) for path in paths}
    if sum(len(value[0]) for value in snapshots.values() if value is not None) > MAX_TOTAL:
        raise UpdateError("Project source exceeds the total size limit.")
    matches, reverse_matches = [], []
    with tempfile.TemporaryDirectory(prefix="shai-profile-stage-", dir=Path.home().resolve(strict=True)) as temporary:
        temporary = Path(temporary)
        for index, variant in enumerate(variants):
            folder, patch = temporary / str(index), temporary / (str(index) + ".patch")
            prepare_stage(folder, snapshots, variant["paths"])
            patch.write_bytes(variant["patch"])
            validate_patch(git, folder, patch, variant["paths"])
            if git_run(git, folder, patch, "--check").returncode == 0:
                if git_run(git, folder, patch).returncode:
                    raise UpdateError("A validated patch failed in temporary staging.")
                matches.append((variant, stage_result(folder, variant["paths"], snapshots)))
            else:
                reverse_matches.append((variant, folder, patch))
        if len(matches) > 1:
            raise UpdateError("Several bundle variants match. No source files were changed.")
        if not matches:
            current = [variant["name"] for variant, folder, patch in reverse_matches
                       if git_run(git, folder, patch, "--reverse", "--check").returncode == 0]
            if current:
                return "Already current. No source files were changed."
            raise UpdateError("No bundle variant matches this source. No source files were changed.")
        variant, result = matches[0]
        if check:
            return "Check passed for " + variant["name"] + ". No source files were changed."
        backup, count = install_result(project, variant, snapshots, result)
        return "Updated " + str(count) + " files using " + variant["name"] + ". Backup saved at " + str(backup)


def main():
    parser = argparse.ArgumentParser(description="Apply a verified local profile patch bundle while preserving custom source.")
    parser.add_argument("--project", required=True, type=Path)
    parser.add_argument("--bundle", required=True, type=Path)
    parser.add_argument("--check", action="store_true")
    arguments = parser.parse_args()
    try:
        print(apply_update(arguments.project, arguments.bundle, arguments.check))
    except (UpdateError, OSError, subprocess.SubprocessError) as error:
        parser.exit(1, "Profile update failed. " + str(error) + "\n")


if __name__ == "__main__":
    main()
