import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from tools.check_release import check_release


class ReleaseConsistencyTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        (self.root / ".github").mkdir()
        (self.root / ".github/release-status").write_text("hold\n")
        (self.root / "VERSION").write_text(
            "VERSION_MAJOR = 0\nVERSION_MINOR = 4\nPATCHLEVEL = 0\nVERSION_TWEAK = 0\nEXTRAVERSION =\n"
        )
        (self.root / "idf_component.yml").write_text(
            'version: "0.4.0"\ndependencies:\n  openblink/mrubyc-esp32: "^4.0.0"\n'
        )
        self.enterContext(patch("tools.check_release.ROOT", self.root))

    def test_release_tag_matches_both_version_files(self):
        self.assertEqual(check_release("v0.4.0", False), "0.4.0")

    def test_other_or_malformed_tags_are_rejected(self):
        for tag in ("v0.3.4", "v0.4.1", "0.4.0", "v00.4.0"):
            with self.subTest(tag=tag), self.assertRaisesRegex(SystemExit, "does not match"):
                check_release(tag, False)

    def test_matching_tag_cannot_override_release_hold(self):
        with self.assertRaisesRegex(SystemExit, "Release held"):
            check_release("v0.4.0", True)

    def test_ready_still_requires_an_updated_dependency(self):
        (self.root / ".github/release-status").write_text("ready\n")
        with self.assertRaisesRegex(SystemExit, "requires a fixed production"):
            check_release("v0.4.0", True)
        (self.root / "idf_component.yml").write_text(
            'version: "0.4.0"\ndependencies:\n  openblink/mrubyc-esp32: "^4.0.1"\n'
        )
        self.assertEqual(check_release("v0.4.0", True), "0.4.0")


if __name__ == "__main__":
    unittest.main()
