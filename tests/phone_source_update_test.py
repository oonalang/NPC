#!/usr/bin/env python3
import hashlib
import errno
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("phone_update", ROOT / "tools/update-phone-sources.py")
update = importlib.util.module_from_spec(spec)
spec.loader.exec_module(update)

MANIFEST = b'''<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="custom.host">
    <!-- Do not insert into this comment: </application> -->
    <application android:label="Custom game">
        <activity android:name="custom.game.Entry" android:exported="true" />
        <service android:name="custom.KeepMe" />
    </application>
</manifest>
'''
CUSTOM_MAIN = (b"// User's custom Main.cpp\n// Keep every byte\n" +
               b"\n".join(b"    " + line for line in update.OLD_FRAME_LINES) +
               b"\n// Additional user code stays here\n")


class PhoneSourceUpdateTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.project = self.root / "SHAI ULTIMA"
        self.main = self.project / update.MAIN
        self.main.parent.mkdir(parents=True)
        self.main.write_bytes(CUSTOM_MAIN)
        self.manifest = self.project / "src/main/AndroidManifest.xml"
        self.manifest.write_bytes(MANIFEST)
        self.previous = self.project / "src/main/jni/Lite/Menu.h"
        self.previous.parent.mkdir(parents=True)
        self.previous.write_bytes(b"original menu\n")
        self.files = {
            "src/main/jni/Lite/Menu.h": b"updated menu\n",
            "src/main/java/com/android/support/SpotifyWindow.java": b"new java\n",
        }

    def fetch(self, name):
        if name == update.MANIFEST:
            return "".join(hashlib.sha256(data).hexdigest() + "  " + path + "\n"
                           for path, data in self.files.items()).encode()
        return self.files[name]

    def test_installs_with_only_targeted_main_patch_and_preserves_manifest(self):
        main_before = self.main.read_bytes()
        main_stat = self.main.stat()
        with patch.object(update, "atomic_write", wraps=update.atomic_write) as writer:
            backup = update.install(self.project, self.fetch, self.root)
        for name, data in self.files.items():
            self.assertEqual((self.project / name).read_bytes(), data)
        self.assertEqual(self.main.read_bytes(), update.with_frame_patch(main_before))
        before, after = main_before.split(b"    " + update.OLD_FRAME_LINES[0], 1)
        after = after.split(update.OLD_FRAME_LINES[-1], 1)[1]
        self.assertTrue(self.main.read_bytes().startswith(before))
        self.assertTrue(self.main.read_bytes().endswith(after))
        self.assertEqual([call.args[0] for call in writer.call_args_list].count(self.main), 1)
        self.assertEqual((backup / update.MAIN).read_bytes(), main_before)
        self.assertEqual((backup / "src/main/jni/Lite/Menu.h").read_bytes(), b"original menu\n")
        self.assertEqual((backup / "src/main/AndroidManifest.xml").read_bytes(), MANIFEST)
        result = self.manifest.read_bytes()
        self.assertIn(b'<activity android:name="custom.game.Entry" android:exported="true" />', result)
        self.assertIn(b'<service android:name="custom.KeepMe" />', result)
        self.assertEqual(result.replace(result[result.index(b"        <provider"):result.index(b"    </application>")], b""), MANIFEST)
        application = ElementTree.fromstring(result).find("application")
        self.assertEqual(len(application.findall("provider")), 1)
        self.assertEqual(application.find("provider").get("{http://schemas.android.com/apk/res/android}exported"), "false")
        main_stat = self.main.stat()
        self.assertIsNone(update.install(self.project, self.fetch, self.root))
        self.assertEqual(self.main.stat().st_mtime_ns, main_stat.st_mtime_ns)
        self.assertEqual(self.manifest.read_bytes(), result)

    def test_corrupt_download_leaves_all_sources_untouched(self):
        def corrupt(name):
            return b"corrupted" if name.endswith("SpotifyWindow.java") else self.fetch(name)
        with self.assertRaisesRegex(ValueError, "Checksum mismatch"):
            update.install(self.project, corrupt, self.root)
        self.assertEqual(self.previous.read_bytes(), b"original menu\n")
        self.assertEqual(self.manifest.read_bytes(), MANIFEST)
        self.assertFalse(list(self.root.glob("SHAI-backup-*")))

    def test_partial_install_restores_old_files_and_removes_new_files(self):
        # Put a new file first to cover removal as well as restoring an old file.
        self.files = dict(reversed(list(self.files.items())))
        real_write = update.atomic_write
        def fail_manifest(path, data, mode):
            if path == self.manifest:
                raise OSError("simulated full storage")
            return real_write(path, data, mode)
        with patch.object(update, "atomic_write", side_effect=fail_manifest):
            with self.assertRaisesRegex(OSError, "full storage"):
                update.install(self.project, self.fetch, self.root)
        self.assertEqual(self.previous.read_bytes(), b"original menu\n")
        self.assertEqual(self.manifest.read_bytes(), MANIFEST)
        self.assertFalse((self.project / "src/main/java/com/android/support/SpotifyWindow.java").exists())
        self.assertEqual(self.main.read_bytes(), CUSTOM_MAIN)

    def test_provider_insertion_keeps_crlf_and_rejects_exported_provider(self):
        crlf = MANIFEST.replace(b"\n", b"\r\n")
        result = update.with_music_provider(crlf)
        self.assertNotIn(b"\n", result.replace(b"\r\n", b""))
        self.assertEqual(update.with_music_provider(result), result)
        with self.assertRaisesRegex(ValueError, "non-exported"):
            update.with_music_provider(result.replace(b'android:exported="false"', b'android:exported="true"'))

    def test_main_and_traversal_paths_are_rejected(self):
        digest = "0" * 64
        for path in [update.MAIN, "src/main/jni/main.cpp", "src/main/jni/../../Main.cpp",
                     "/src/main/jni/new.h", "src/main/jni//new.h", "unrelated/file"]:
            with self.subTest(path=path), self.assertRaises(ValueError):
                update.parse_checksums((digest + "  " + path + "\n").encode())

    def test_shared_storage_without_chmod_still_accepts_source_update(self):
        with patch.object(update.os, "chmod", side_effect=PermissionError(errno.EPERM, "Shared storage")):
            update.atomic_write(self.previous, b"new content\n", 0o644)
        self.assertEqual(self.previous.read_bytes(), b"new content\n")

    def test_unknown_or_duplicate_main_block_stops_before_installing(self):
        for data in [b"// Custom entry, no recognized toggle block", CUSTOM_MAIN + CUSTOM_MAIN]:
            self.main.write_bytes(data)
            with self.assertRaisesRegex(ValueError, "one recognized"):
                update.install(self.project, self.fetch, self.root)
            self.assertEqual(self.main.read_bytes(), data)
            self.assertEqual(self.previous.read_bytes(), b"original menu\n")
        self.assertFalse(list(self.root.glob("SHAI-backup-*")))

    def test_targeted_main_patch_keeps_crlf_and_every_other_byte(self):
        crlf = CUSTOM_MAIN.replace(b"\n", b"\r\n")
        result = update.with_frame_patch(crlf)
        self.assertNotIn(b"\n", result.replace(b"\r\n", b""))
        original = b"\r\n".join(b"    " + line for line in update.OLD_FRAME_LINES)
        changed = b"\r\n".join(b"    " + line for line in update.NEW_FRAME_LINES)
        self.assertEqual(result, crlf.replace(original, changed, 1))
        self.assertEqual(update.with_frame_patch(result), result)


if __name__ == "__main__":
    unittest.main()
