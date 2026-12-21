import difflib
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock


SCRIPT = Path(__file__).resolve().parents[1] / "tools/apply-profile-update.py"
SPEC = importlib.util.spec_from_file_location("profile_update", SCRIPT)
UPDATE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(UPDATE)
MAIN = "src/main/jni/Main.cpp"
HEADER = "src/main/jni/System/Hooks/ProfileDisplay.h"
NEW = "src/main/jni/System/Hooks/ProfileRank.h"
BASE = b"alpha\ncontext one\ncontext two\ncontext three\nnative call\ncontext four\ncontext five\ncontext six\nomega\n"
NEXT = BASE.replace(b"native call", b"local display call")
ALTERNATE = BASE.replace(b"native call", b"alternate native call")


def patch_for(changes):
    patch = ""
    for relative, before, after in changes:
        patch += "diff --git a/" + relative + " b/" + relative + "\n"
        if before is None:
            patch += "new file mode 100644\n"
        patch += "".join(difflib.unified_diff(
            [] if before is None else before.decode().splitlines(keepends=True),
            after.decode().splitlines(keepends=True),
            fromfile="/dev/null" if before is None else "a/" + relative,
            tofile="b/" + relative,
        ))
    return patch.encode()


@unittest.skipUnless(shutil.which("git"), "git is required")
class ProfileUpdateTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="profile-update-test-", dir=Path.home())
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.home = self.root / "home"
        self.home.mkdir()
        self.project = self.root / "SHAI ULTIMA"
        self.project.mkdir()
        self.bundle = self.root / "profile bundle"
        self.bundle.mkdir()
        self.environment = mock.patch.dict(os.environ, {"HOME": str(self.home)})
        self.environment.start()
        self.addCleanup(self.environment.stop)

    def write(self, relative, data):
        target = self.project / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        return target

    def manifest(self, changes=None, variants=None):
        if variants is None:
            variants = [("old", [(MAIN, BASE, NEXT)] if changes is None else changes)]
        entries = []
        for index, (name, values) in enumerate(variants):
            patch = patch_for(values)
            filename = str(index) + ".patch"
            (self.bundle / filename).write_bytes(patch)
            entries.append({"name": name, "patch": filename,
                            "sha256": hashlib.sha256(patch).hexdigest(),
                            "paths": [value[0] for value in values]})
        (self.bundle / "profile-update.json").write_text(json.dumps({"version": 1, "variants": entries}))
        return entries

    def tree(self):
        return {str(path.relative_to(self.project)): (path.read_bytes(), path.stat().st_mode)
                for path in self.project.rglob("*") if path.is_file()}

    def apply(self, check=False):
        return UPDATE.apply_update(self.project, self.bundle, check)

    def test_custom_main_and_backup(self):
        custom = b"custom prefix\n" + BASE + b"custom suffix\n"
        target = self.write(MAIN, custom)
        target.chmod(0o640)
        self.manifest([(MAIN, BASE, NEXT), (NEW, None, b"new local profile header\n")])
        output = self.apply()
        self.assertIn("Updated 2 files", output)
        self.assertEqual(target.read_bytes(), custom.replace(b"native call", b"local display call"))
        self.assertEqual(target.stat().st_mode & 0o777, 0o640)
        self.assertEqual((self.project / NEW).read_bytes(), b"new local profile header\n")
        backup, = self.home.glob("SHAI-profile-backup-*")
        self.assertEqual((backup / MAIN).read_bytes(), custom)
        self.assertFalse((backup / NEW).exists())
        record = json.loads((backup / "profile-update-backup.json").read_text())
        self.assertFalse(record["files"][NEW]["existed"])
        before = self.tree()
        self.assertIn("Already current", self.apply())
        self.assertEqual(before, self.tree())
        self.assertEqual(len(list(self.home.glob("SHAI-profile-backup-*"))), 1)

    def test_check_has_no_project_writes(self):
        self.write(MAIN, BASE)
        self.manifest([(MAIN, BASE, NEXT), (NEW, None, b"added\n")])
        before = self.tree()
        directories = sorted(str(p.relative_to(self.project)) for p in self.project.rglob("*") if p.is_dir())
        self.assertIn("Check passed", self.apply(check=True))
        self.assertEqual(self.tree(), before)
        self.assertEqual(sorted(str(p.relative_to(self.project)) for p in self.project.rglob("*") if p.is_dir()), directories)
        self.assertEqual(list(self.home.iterdir()), [])

    def test_second_variant_and_reverse_matches(self):
        self.write(MAIN, ALTERNATE)
        self.manifest(variants=[("old", [(MAIN, BASE, NEXT)]), ("split", [(MAIN, ALTERNATE, NEXT)])])
        self.assertIn("using split", self.apply())
        self.assertEqual((self.project / MAIN).read_bytes(), NEXT)
        self.assertIn("Already current", self.apply())

    def test_forward_match_wins_over_reverse(self):
        self.write(MAIN, BASE)
        self.manifest(variants=[("reverse", [(MAIN, ALTERNATE, BASE)]), ("forward", [(MAIN, BASE, NEXT)])])
        self.assertIn("using forward", self.apply())
        self.assertEqual((self.project / MAIN).read_bytes(), NEXT)

    def test_ambiguous_variants_refuse(self):
        self.write(MAIN, BASE)
        self.manifest(variants=[("one", [(MAIN, BASE, NEXT)]), ("two", [(MAIN, BASE, NEXT)])])
        before = self.tree()
        with self.assertRaisesRegex(UPDATE.UpdateError, "Several"):
            self.apply()
        self.assertEqual(before, self.tree())
        self.assertEqual(list(self.home.iterdir()), [])

    def test_unmatched_patch_has_no_partial_writes(self):
        self.write(MAIN, BASE)
        self.write(HEADER, b"edited header\n")
        self.manifest([(MAIN, BASE, NEXT), (HEADER, b"native header\n", b"display header\n")])
        before = self.tree()
        with self.assertRaisesRegex(UPDATE.UpdateError, "No bundle variant"):
            self.apply()
        self.assertEqual(before, self.tree())
        self.assertEqual(list(self.home.iterdir()), [])

    def test_tampered_patch_refuses(self):
        self.write(MAIN, BASE)
        self.manifest()
        with (self.bundle / "0.patch").open("ab") as stream:
            stream.write(b"tampering\n")
        before = self.tree()
        with self.assertRaisesRegex(UPDATE.UpdateError, "SHA256"):
            self.apply()
        self.assertEqual(before, self.tree())

    def test_manifest_and_patch_paths_must_match(self):
        self.write(MAIN, BASE)
        entries = self.manifest()
        entries[0]["paths"] = [HEADER]
        (self.bundle / "profile-update.json").write_text(json.dumps({"version": 1, "variants": entries}))
        before = self.tree()
        with self.assertRaisesRegex(UPDATE.UpdateError, "Patch paths"):
            self.apply()
        self.assertEqual(before, self.tree())

    def test_unapproved_and_traversal_paths_refuse(self):
        self.write(MAIN, BASE)
        for value in ("../Main.cpp", "/etc/passwd", "src/main/jni/../Main.cpp", "src/main/jni/Security/Access.h"):
            with self.subTest(value=value):
                entries = self.manifest()
                entries[0]["paths"] = [value]
                (self.bundle / "profile-update.json").write_text(json.dumps({"version": 1, "variants": entries}))
                with self.assertRaises(UPDATE.UpdateError):
                    self.apply()
        entries = self.manifest()
        entries[0]["patch"] = "../outside.patch"
        (self.bundle / "profile-update.json").write_text(json.dumps({"version": 1, "variants": entries}))
        with self.assertRaises(UPDATE.UpdateError):
            self.apply()
        self.assertEqual((self.project / MAIN).read_bytes(), BASE)

    def test_internal_symlinks_refuse_and_root_alias_works(self):
        target = self.write(MAIN, BASE)
        outside = self.root / "outside.cpp"
        outside.write_bytes(BASE)
        target.unlink()
        target.symlink_to(outside)
        self.manifest()
        with self.assertRaisesRegex(UPDATE.UpdateError, "Symlinks"):
            self.apply()
        target.unlink()
        target.write_bytes(BASE)
        alias = self.root / "alias"
        alias.symlink_to(self.project, target_is_directory=True)
        self.assertIn("Check passed", UPDATE.apply_update(alias, self.bundle, check=True))
        patch = self.bundle / "0.patch"
        contents = patch.read_bytes()
        external_patch = self.root / "external.patch"
        external_patch.write_bytes(contents)
        patch.unlink()
        patch.symlink_to(external_patch)
        with self.assertRaisesRegex(UPDATE.UpdateError, "Symlinks"):
            self.apply()
        patch.unlink()
        patch.write_bytes(contents)
        source = self.project / "src"
        moved = self.root / "source"
        source.rename(moved)
        source.symlink_to(moved, target_is_directory=True)
        with self.assertRaisesRegex(UPDATE.UpdateError, "Symlinks"):
            self.apply()
        self.assertEqual(outside.read_bytes(), BASE)

    def test_crlf_and_custom_code_preserved(self):
        original = (b"custom prefix\n" + BASE + b"custom suffix\n").replace(b"\n", b"\r\n")
        self.write(MAIN, original)
        self.manifest()
        before = self.tree()
        self.assertIn("Check passed", self.apply(check=True))
        self.assertEqual(self.tree(), before)
        self.apply()
        self.assertEqual((self.project / MAIN).read_bytes(), original.replace(b"native call", b"local display call"))
        self.assertIn("Already current", self.apply())

    def test_mixed_newlines_are_unchanged_outside_patch(self):
        original = b"custom prefix\r\n" + BASE + b"custom suffix\r\n"
        self.write(MAIN, original)
        self.manifest()
        self.apply()
        self.assertEqual((self.project / MAIN).read_bytes(), original.replace(b"native call", b"local display call"))

    def test_failed_install_rolls_back_prior_changes(self):
        self.write(MAIN, BASE)
        self.write(HEADER, b"native header\n")
        self.manifest([(MAIN, BASE, NEXT), (HEADER, b"native header\n", b"display header\n")])
        before = self.tree()
        original = UPDATE.atomic_write
        calls = 0

        def fail_second(path, data, mode):
            nonlocal calls
            calls += 1
            if calls == 2:
                raise OSError("simulated write failure")
            original(path, data, mode)

        with mock.patch.object(UPDATE, "atomic_write", side_effect=fail_second):
            with self.assertRaisesRegex(UPDATE.UpdateError, "Installation stopped"):
                self.apply()
        self.assertEqual(self.tree(), before)

    def test_concurrent_edits_are_preserved_during_rollback(self):
        self.write(MAIN, BASE)
        self.write(HEADER, b"native header\n")
        self.manifest([(MAIN, BASE, NEXT), (HEADER, b"native header\n", b"display header\n")])
        original = UPDATE.atomic_write
        calls = 0

        def concurrent_edit(path, data, mode):
            nonlocal calls
            calls += 1
            original(path, data, mode)
            if calls == 1:
                (self.project / HEADER).write_bytes(b"concurrent header edit\n")

        with mock.patch.object(UPDATE, "atomic_write", side_effect=concurrent_edit):
            with self.assertRaisesRegex(UPDATE.UpdateError, "Installation stopped"):
                self.apply()
        self.assertEqual((self.project / MAIN).read_bytes(), BASE)
        self.assertEqual((self.project / HEADER).read_bytes(), b"concurrent header edit\n")

    def test_concurrent_edit_to_updated_file_survives(self):
        self.write(MAIN, BASE)
        self.manifest()
        original = UPDATE.atomic_write

        def concurrent_edit(path, data, mode):
            original(path, data, mode)
            path.write_bytes(b"concurrent main edit\n")

        with mock.patch.object(UPDATE, "atomic_write", side_effect=concurrent_edit):
            with self.assertRaisesRegex(UPDATE.UpdateError, "Concurrent changes"):
                self.apply()
        self.assertEqual((self.project / MAIN).read_bytes(), b"concurrent main edit\n")

    def test_command_line_without_repository(self):
        self.write(MAIN, BASE)
        self.manifest()
        result = subprocess.run([sys.executable, "-B", str(SCRIPT), "--project", str(self.project),
                                 "--bundle", str(self.bundle), "--check"], text=True, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Check passed", result.stdout)
        self.assertEqual((self.project / MAIN).read_bytes(), BASE)


if __name__ == "__main__":
    unittest.main()
