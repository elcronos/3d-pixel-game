"""Run from the repository root with python3 -m unittest discover -s tests."""
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from tools import critic


def character():
    # A helmet, visor with one glint, jacket and boots on a common baseline.
    return {
        "palette": [f"#{i:02x}{i:02x}{i:02x}" for i in range(0, 256, 17)],
        "sprites": {
            "hero": ["..0000..", ".0BBBB0.", ".022F20.", "..0000..",
                     ".066660.", ".066660.", "..0..0..", ".00..00."],
            "walk": ["..0000..", ".0BBBB0.", ".022F20.", "..0000..",
                     ".066660.", ".066660.", ".0....0.", "00....00"],
            "star": [".E.", "EFE", ".E."],
        },
    }


class CriticTests(unittest.TestCase):
    def setUp(self):
        self.art = character()
        self.sprites = self.art["sprites"]

    def test_clean_despite_single_pixel_glint(self):
        self.assertEqual(critic.critique(self.art), [])

    def test_missing_required_sprite(self):
        for key in ("hero", "walk"):
            broken = character()
            del broken["sprites"][key]
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "hero and walk"):
                critic.critique(broken)

    def test_palette(self):
        for bad in (None, [], self.art["palette"][:-1], ["ff0000"]*16, ["#12345z"]*16, [5]*16):
            self.art["palette"] = bad
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, "palette"):
                critic.critique(self.art)

    def test_bad_rows(self):
        for bad in ([], ["123"]*2, ["123"]*49, ["123", "ABCD", "012"],
                    ["123", {}, "456"], ["aA."]*3, ["x.."]*3, ["..."]*3, ["F"*49]*3):
            self.sprites["star"] = bad
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, "star"):
                critic.critique(self.art)

    def test_size_boundaries(self):
        self.sprites["large"] = ["1"*48]*48
        critic.critique(self.art)
        self.sprites["walk"] = self.sprites["walk"][:-1]
        with self.assertRaisesRegex(ValueError, "dimensions"):
            critic.critique(self.art)

    def test_pose_requires_more_than_translation_recolour_or_single_mark(self):
        a = self.sprites["hero"]
        for bad in (a, ["."+r[:-1] for r in a], [r.replace("B", "C") for r in a],
                    [r.replace("F", "2") for r in a]):
            self.sprites["walk"] = bad
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, "pose"):
                critic.critique(self.art)

    def test_invisible_changes_are_ignored(self):
        self.art["palette"][8] = self.art["palette"][6].upper()
        self.sprites["walk"] = list(self.sprites["hero"])
        self.sprites["walk"][4] = ".068860."
        with self.assertRaisesRegex(ValueError, "pose"):
            critic.critique(self.art)

    def test_valid_format_confetti_and_noise_fail(self):
        for bad, reason in (([".F.F.F.F", "........"]*4, "scattered"),
                            (["ABABABAB", "BABABABA"]*4, "clusters")):
            self.sprites["hero"] = bad
            with self.subTest(reason=reason), self.assertRaisesRegex(ValueError, reason):
                critic.critique(self.art)

    def test_style_warnings_are_advisory(self):
        self.art["palette"] = [f"#2222{i:02x}" for i in range(16)]
        self.art["palette"][13] = self.art["palette"][14]
        self.sprites["star"] = ["ABABABAB", "BABABABA"]*4
        warnings = " ".join(critic.critique(self.art))
        self.assertIn("isolated", warnings)
        self.assertIn("value range", warnings)
        self.assertIn("redundant", warnings)

    def test_cli_exit_codes(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"art.json"
            command = [sys.executable, critic.__file__, str(path)]
            self.art["palette"][7] = self.art["palette"][10]
            path.write_text(json.dumps(self.art))
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("WARN", result.stdout)
            for text in ('{"sprites":', '{"palette": [], "palette": []}'):
                path.write_text(text)
                result = subprocess.run(command, capture_output=True, text=True)
                self.assertEqual(result.returncode, 1)
                self.assertIn("ERROR", result.stderr)
                self.assertNotIn("Traceback", result.stderr)

    @unittest.skipUnless(importlib.util.find_spec("PIL"), "optional Pillow contact sheet")
    def test_contact_sheet(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"art.png"
            critic.sheet(self.art, path)
            with Image.open(path) as output:
                self.assertEqual(output.format, "PNG")
                # The one white visor glint stays a sharp 6x6 block in the dark column.
                dark = output.crop((100, 38, 200, 98))
                self.assertIn((36, (255, 255, 255)), dark.getcolors())


if __name__ == "__main__":
    unittest.main()
