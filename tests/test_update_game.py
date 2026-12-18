"""Offline update checks. No Steam installation or disassembler required."""
from collections import Counter
from contextlib import redirect_stdout
from hashlib import sha256
import io
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from tools import update_game as update


class UpdateTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.game = self.root / "common/Dirt Town"
        self.game.mkdir(parents=True)
        self.exe = self.game / "dirttown.exe"
        self.exe.write_bytes(b"fixture")
        self.manifest = self.root / "appmanifest_5275590.acf"
        self.manifest.write_text('"installdir" "Dirt Town"\n"StateFlags" "4"\n'
                                 '"buildid" "123"\n"TargetBuildID" "456"\n"BetaKey" "staging3"')
        self.cache = self.root / "cache"

    def run_update(self, *args):
        with patch.object(update, "CACHE", self.cache), redirect_stdout(io.StringIO()), \
                patch("sys.argv", ["update_game", "--game", str(self.game), *args]):
            return update.main()

    def test_uses_installed_build_and_preserves_cached_reference(self):
        with patch.object(update, "hook_test", return_value=True):
            self.assertEqual(self.run_update(), 0)
            saved = self.cache / "123.exe"
            self.assertEqual(saved.read_bytes(), self.exe.read_bytes())
            self.exe.write_bytes(b"different")
            with self.assertRaisesRegex(ValueError, "already cached"):
                self.run_update()
            self.assertEqual(saved.read_bytes(), b"fixture")

    def test_rejects_pending_update_or_mismatched_build(self):
        with patch.object(update, "hook_test") as hook:
            with self.assertRaisesRegex(ValueError, "correct positive"):
                self.run_update("--build", "456")
            self.manifest.write_text('"installdir" "Dirt Town"\n"StateFlags" "1026"\n"buildid" "123"')
            with self.assertRaisesRegex(ValueError, "Finish the update"):
                self.run_update()
            hook.assert_not_called()

    def test_unsupported_and_offline_modes_require_review(self):
        with patch.object(update, "hook_test", return_value=False) as hook, \
                patch.object(update, "compare") as compare:
            self.assertEqual(self.run_update(), 2)
            self.assertEqual(self.run_update("--compare-only"), 2)
            hook.assert_called_once_with(self.game)
            self.assertEqual(compare.call_count, 2)
            self.assertFalse(self.cache.exists())

    def test_proton_failure_is_not_an_unsupported_build(self):
        def run(command, timeout):
            Path(command[-1]).write_text(json.dumps({"exit_code": 1}))
            return update.subprocess.CompletedProcess(command, 1)

        with patch.object(update, "LAUNCHER", self.exe), patch("subprocess.run", side_effect=run):
            with self.assertRaisesRegex(ValueError, "outside signature validation"):
                self.run_update()

    def test_selects_latest_verified_reference_by_hash(self):
        digest = sha256(b"fixture").hexdigest()
        builds = {1: ("unknown", {}, 0), 2: (digest, {}, 0)}
        self.cache.mkdir()
        (self.cache / "1.exe").write_bytes(b"old")
        (self.cache / "2.exe").write_bytes(b"fixture")
        with patch.object(update, "CACHE", self.cache):
            self.assertEqual(update.choose_reference(None, builds)[1], 2)
            with self.assertRaisesRegex(ValueError, "verified"):
                update.choose_reference(self.cache / "1.exe", builds)

    def test_only_masked_displacements_are_ignored(self):
        alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
        offsets = list(update.mask_offsets("B/A", alphabet))
        self.assertEqual(offsets, [1, 68])
        raw = b"a1234" + bytes(63) + b"5678"
        other = b"a5678" + bytes(63) + b"1234"
        self.assertEqual(update.masked_hash(raw, offsets), update.masked_hash(other, offsets))
        self.assertNotEqual(update.masked_hash(raw, offsets), update.masked_hash(b"b" + raw[1:], offsets))
        self.assertEqual(update.anchors(raw, offsets), [bytes(20)])

    def test_ambiguous_and_weak_evidence(self):
        self.assertEqual(update.ranked_matches(Counter({1: 1})), [])
        self.assertEqual(update.ranked_matches(Counter({1: 4, 2: 3})), [1, 2])
        self.assertEqual(update.ranked_matches(Counter({1: 6, 2: 3})), [1])

    @unittest.skipUnless(os.environ.get("DTVR_TEST_UPDATE_FROM") and os.environ.get("DTVR_TEST_FULL_EXE"),
                         "requires the 27290801 and 27489676 executables")
    def test_replay_staging3_update(self):
        from tools.generate_game_signatures import FULL_27489676, FULL_BUILDS

        before = Path(os.environ["DTVR_TEST_UPDATE_FROM"])
        after = Path(os.environ["DTVR_TEST_FULL_EXE"])
        digest = sha256(after.read_bytes()).hexdigest()
        self.assertEqual(digest, FULL_BUILDS[27489676][0])
        self.assertEqual(sha256(before.read_bytes()).hexdigest(), FULL_BUILDS[27290801][0])
        with redirect_stdout(io.StringIO()):
            update.compare(after, 27489676, digest, before, {}, self.root)
        report = json.loads((self.root / "report.json").read_text())
        resolved = {name: int(info["rva"], 16) for name, info in report["routines"].items()}
        self.assertEqual(resolved, FULL_27489676)
        self.assertEqual(int(report["sdl_table"], 16), FULL_BUILDS[27489676][2])
        self.assertEqual(report["routines"]["playUi"]["calls"]["taskWidget"], ["0x13f45"])
        generated = (self.root / "candidates.inc").read_text().split("\n", 1)[1]
        self.assertEqual(generated.count("inline constexpr CodeSignature"), 13)
        self.assertIn(generated, (update.ROOT / "vr/game_signatures.inc").read_text())
