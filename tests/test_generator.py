"""Offline integration tests for arcade new, including real C++ replay checks."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
CLT = Path("/Library/Developer/CommandLineTools")
CXX = str(CLT / "usr/bin/c++") if (CLT / "usr/bin/c++").exists() else shutil.which("c++")
REQUIRES_CXX = unittest.skipUnless(CXX, "C++20 compiler required for proof replay")
FILES = ("meta.json", "art.json", "game.hpp", "DESIGN.md")
SKILL = Path(".agents/skills/3d-pixel-game")
RULES = ("SKILL.md", "references/contract.md", "references/critique.md", "references/genres.md")
WORLD_RULES = ("SKILL.md", "references/contract-25d.md", "references/critique.md", "references/genres.md")
OPUS = "claude-opus-5-5"
CONCEPT = "A tiny garden & a courier"


def fixture(slug, **replace):
    folder = ROOT / "games" / slug
    return "".join(f"@@ {name}\n{replace.get(name, (folder / name).read_text()).strip()}\n"
                   for name in FILES)


# This scene deliberately exceeds the old diamond-board limit. The model
# omits renderer from its response so the requested mode must survive import.
WORLD_GAME = """
struct Game {
    int outcome=0, note=0;
    void step(const Input& i) { if(i.dx==1 && i.moveX==1 && i.moveY==0) outcome=1; }
    void paint(Scene& s) const {
        s.board(48,48);
        s.focus(outcome ? 47 : 0,24,outcome ? 32.f : 8.f);
        s.tile(0,24,1,0,-16);
        s.tile(47,24,1,7,128);
        s.prop(0,1,24,2,0,.2f,0);
        s.prop(11,46,24,3,0,4.f,3);
        s.glow(1,24,4,21,.5f);
        s.actor(outcome ? 47 : 0,24,outcome ? "walk" : "hero");
        s.status("Test world");
        s.hint("Right to cross");
    }
};
"""


def world_fixture(game=WORLD_GAME):
    meta = json.loads((ROOT / "games/floe-post/meta.json").read_text())
    meta.pop("renderer", None)
    meta.update(title="Test world", solution="R")
    return fixture("floe-post", **{"meta.json": json.dumps(meta), "game.hpp": game})


# Both CLI shims run in the generator's own scratch directory. The test controls
# their output and records their complete input without inheriting provider keys.
MODEL = r"""#!/usr/bin/env python3
import json, os, sys
from pathlib import Path
root = Path(os.environ["FIXTURES"])
engine = Path(sys.argv[0]).name
args = sys.argv[1:]
i = len(list(root.glob("call-*.json")))
(root / f"call-{i}.json").write_text(json.dumps(
    dict(engine=engine, args=args, prompt=sys.stdin.read(), cwd=str(Path.cwd()))))
text = (root / f"reply-{i}.txt").read_text()
if engine == "codex":
    Path(args[args.index("-o") + 1]).write_text(text)
    print("model: fixture-codex", file=sys.stderr)
else:
    print(json.dumps(dict(result=text, modelUsage={os.environ["USAGE_MODEL"]: {}})))
"""

# Stop at the platform boundary, after cartridge embedding and host verification.
PACKAGE = """set -eu
test -s "games/$1/game.hpp"
test -s "build/$1/check/route.log"
test -s "build/$1/$2/autogen.hpp"
test -s "build/$1/$2/typeface.hpp"
echo "$1 $2" >> packages.txt
"""


class GeneratorCase(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.game = self.root / "games/example"
        self.bin = self.root / "bin"
        self.bin.mkdir()
        self.packages = self.root / "packages.txt"
        files = ["arcade", "lib/proof.cpp", "lib/iso/kit.hpp",
                 "games/wick-weir/assets/fonts/BreeSerif.ttf"]
        files.extend(Path("lib/iso") / (part + ".hpp") for part in ("adventure","motion","strategy","rhythm"))
        files.extend(SKILL / f for f in set(RULES + WORLD_RULES))
        files.extend(p.relative_to(ROOT) for p in (ROOT / "tools").glob("*.py"))
        for path in files:
            target = self.root / path
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / path, target)
        (self.root / "tools/compile.sh").write_text(PACKAGE)
        (self.bin / "python3").symlink_to(sys.executable)
        for name in ("codex", "claude"):
            tool = self.bin / name
            tool.write_text(MODEL)
            tool.chmod(0o755)

    def generate(self, *responses, engine="codex", target="web", model=OPUS, repairs=0,
                 draft_only=False, renderer=None):
        offset = len(list(self.root.glob("call-*.json")))
        for i, raw in enumerate(responses, start=offset):
            (self.root / f"reply-{i}.txt").write_text(raw)
        env = dict(PATH=str(self.bin) + os.pathsep + os.defpath, HOME=str(self.root),
                   FIXTURES=str(self.root), TMPDIR=str(self.root), PYTHONUTF8="1",
                   PYTHONNOUSERSITE="1", USAGE_MODEL=model)
        if CXX:
            env["CXX"] = CXX
        if CLT.is_dir():
            env["DEVELOPER_DIR"] = str(CLT)
            env["SDKROOT"] = str(CLT / "SDKs/MacOSX.sdk")
        command = [sys.executable, "arcade", "new", "example", "--engine", engine,
                   "--target", target, "--repairs", str(repairs), CONCEPT]
        if renderer is not None:
            command.extend(["--renderer", renderer])
        if draft_only:
            command.append("--draft-only")
        return subprocess.run(command, cwd=self.root, env=env, text=True,
                              capture_output=True, timeout=120)

    def call(self, i=0):
        return json.loads((self.root / f"call-{i}.json").read_text())

    def assert_rejected(self, result, reason):
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(reason, result.stderr)
        self.assertNotIn("Traceback", result.stderr)
        self.assertFalse(self.game.exists())
        self.assertFalse(self.packages.exists())

    def check_record(self, folder):
        raw = (folder / "creation.json").read_text()
        record = json.loads(raw)
        self.assertNotIn(CONCEPT, raw)
        self.assertNotIn("concept", record)
        self.assertEqual(record["concept_sha256"], hashlib.sha256(CONCEPT.encode()).hexdigest())
        return record


class GeneratorTests(GeneratorCase):
    def check_install(self, result, slug, engine, model, platforms, repaired=False):
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(self.packages.read_text().splitlines(),
                         ["example " + target for target in platforms])
        for name in FILES:
            actual = (self.game / name).read_text()
            original = (ROOT / "games" / slug / name).read_text()
            if name.endswith(".json"):
                self.assertEqual(json.loads(actual), json.loads(original))
            else:
                self.assertEqual(actual.strip(), original.strip())
        self.assertFalse((self.game / "response.txt").exists())
        self.assertFalse((self.game / "request.txt").exists())
        self.assertIn("arcade play example", (self.game / "README.md").read_text())
        record = self.check_record(self.game)
        self.assertEqual(record["renderer"], "isometric")
        self.assertEqual((record["engine"], record["model"], record["repair"]),
                         (engine, model, repaired))
        rules = "\n\n".join((self.root / SKILL / name).read_text() for name in RULES)
        self.assertIn(rules, self.call()["prompt"])
        self.assertIn(CONCEPT, self.call()["prompt"])
        self.assertEqual(record["skill_sha256"], hashlib.sha256(rules.encode()).hexdigest())
        self.assertEqual(record["response_sha256"], hashlib.sha256(fixture(slug).encode()).hexdigest())
        build = self.root / "build/example"
        proof = build / "check"
        self.assertTrue(os.access(proof / "proof", os.X_OK))
        self.assertIn("#define ISO_WORLD_3D 0", (proof / "autogen.hpp").read_text())
        title = json.loads((self.game / "meta.json").read_text())["title"]
        self.assertRegex((proof / "route.log").read_text(), rf"PASS {title} in [1-9]\d* ticks\s*$")
        for target in platforms:
            self.assertEqual((build / target / "autogen.hpp").read_bytes(),
                             (proof / "autogen.hpp").read_bytes())

    @REQUIRES_CXX
    def test_codex_repairs_incomplete_response_and_builds_both(self):
        bad = "@@ meta.json\n{}\n"
        result = self.generate(bad, fixture("floe-post"), repairs=1, target="both")
        self.check_install(result, "floe-post", "codex", "fixture-codex", ["mac", "web"], True)
        first, second = self.call(), self.call(1)
        self.assertEqual(first["engine"], "codex")
        self.assertIn("read-only", first["args"])
        self.assertIn("--ephemeral", first["args"])
        self.assertNotEqual(first["cwd"], second["cwd"])
        self.assertIn(bad, second["prompt"])
        self.assertIn("Expected the four", second["prompt"])

    @REQUIRES_CXX
    def test_claude_model_and_web_proof(self):
        result = self.generate(fixture("chime-grove"), engine="claude")
        self.check_install(result, "chime-grove", "claude", OPUS, ["web"])
        call = self.call()
        self.assertEqual(call["engine"], "claude")
        args = call["args"]
        self.assertEqual(args[args.index("--model") + 1], OPUS)
        self.assertEqual(args[args.index("--tools") + 1], "")

    @REQUIRES_CXX
    def test_compiler_repair_omits_workspace_path(self):
        broken = WORLD_GAME + '\nstatic_assert(false, "repair path test");'
        result = self.generate(world_fixture(broken), world_fixture(), repairs=1, renderer="2.5d")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        correction = self.call(1)["prompt"].split("Check failed:")[-1]
        self.assertIn("repair path test", correction)
        self.assertNotIn(str(self.root.resolve()), correction)

    def test_model_mismatch_rejected_before_draft(self):
        result = self.generate(fixture("chime-grove"), engine="claude", model="other", repairs=1)
        self.assert_rejected(result, "Opus 5.5 unavailable")
        self.assertFalse((self.root / "call-1.json").exists())

    def test_missing_section_keeps_raw_draft_only(self):
        raw = fixture("floe-post").split("@@ DESIGN.md")[0]
        self.assert_rejected(self.generate(raw), "Expected the four")
        saved, = (self.root / "build/drafts").glob("*/0/response.txt")
        self.assertEqual(saved.read_text(), raw)

    def test_draft_only_writes_reviewable_source_without_compiling_or_running(self):
        # Fail any actual compilation, even on a machine with a working toolchain.
        code = (ROOT / "games/floe-post/game.hpp").read_text() + '\nstatic_assert(false);'
        raw = fixture("floe-post", **{"game.hpp": code})
        result = self.generate(raw, target="both", draft_only=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        draft, = (self.root / "build/drafts").glob("*/0")
        self.assertIn(str(draft), result.stdout)
        self.assertEqual((draft / "game.hpp").read_text().strip(), code.strip())
        self.assertEqual((draft / "response.txt").read_text(), raw)
        self.check_record(draft)
        for name in FILES:
            self.assertTrue((draft / name).is_file())
        self.assertFalse((draft / "check").exists())
        self.assertFalse((self.root / "build/example").exists())
        self.assertFalse(self.game.exists())
        self.assertFalse(self.packages.exists())

    def test_duplicate_keys_detected_before_normalization(self):
        for name, value in [
            ("meta.json", '{"title":"first","title":"second"}'),
            ("art.json", '{"sprites":{"hero":["000"],"hero":["111"]}}'),
        ]:
            with self.subTest(section=name):
                raw = fixture("chime-grove", **{name: value})
                self.assert_rejected(self.generate(raw), "duplicate JSON key")

    def test_invalid_types_report_a_validation_error(self):
        meta = json.loads((ROOT / "games/floe-post/meta.json").read_text())
        cases = [
            ("meta.json", [], "needs a JSON object"),
            ("art.json", None, "needs a JSON object"),
            ("art.json", {"sprites": []}, "needs a sprites object"),
            ("art.json", {"sprites": {"hero": ["000", 12]}}, "array of rows"),
            ("art.json", {"sprites": {"hero": "111"}}, "array of rows"),
            ("meta.json", dict(meta, title=12), "Invalid title"),
            ("meta.json", dict(meta, sky={}), "Invalid RGB sky"),
        ]
        for name, value, error in cases:
            with self.subTest(section=name, value=value):
                raw = fixture("floe-post", **{name: json.dumps(value)})
                self.assert_rejected(self.generate(raw), error)
        self.assertFalse(list((self.root / "build").rglob("proof")))

    def test_disallowed_dependency_is_rejected_before_compilation(self):
        raw = fixture("floe-post", **{"game.hpp": "#include <vector>\nstruct Game {};"})
        self.assert_rejected(self.generate(raw), "Disallowed token #")
        self.assertFalse(list((self.root / "build").rglob("autogen.hpp")))

    @REQUIRES_CXX
    def test_nonwinning_replay_is_rejected_after_compilation(self):
        meta = json.loads((ROOT / "games/floe-post/meta.json").read_text())
        meta["solution"] = "."
        raw = fixture("floe-post", **{"meta.json": json.dumps(meta)})
        self.assert_rejected(self.generate(raw), "Replay failed to win")
        proof, = (self.root / "build/drafts").glob("*/0/check/proof")
        self.assertTrue(os.access(proof, os.X_OK))

    def test_duplicate_slug_preserved_without_invoking_model(self):
        self.game.mkdir()
        existing = self.game / "game.hpp"
        existing.write_text("preserve me")
        result = self.generate()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("already exists", result.stderr)
        self.assertEqual(list(self.game.iterdir()), [existing])
        self.assertEqual(existing.read_text(), "preserve me")
        self.assertFalse((self.root / "call-0.json").exists())
        self.assertFalse(self.packages.exists())


class RendererTests(GeneratorCase):
    def test_bad_choice_rejected_before_calling_provider(self):
        result = self.generate(renderer="unknown")
        self.assert_rejected(result, "--renderer")
        self.assertFalse((self.root / "call-0.json").exists())

    def test_explicit_isometric_keeps_board_contract(self):
        meta = json.loads((ROOT / "games/chime-grove/meta.json").read_text())
        meta["renderer"] = "2.5d"  # Ignore conflicting model preferences.
        raw = fixture("chime-grove", **{"meta.json": json.dumps(meta)})
        result = self.generate(raw, renderer="isometric", draft_only=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        prompt = self.call()["prompt"]
        self.assertIn((ROOT / SKILL / RULES[1]).read_text(), prompt)
        self.assertNotIn((ROOT / SKILL / WORLD_RULES[1]).read_text(), prompt)
        draft, = (self.root / "build/drafts").glob("*/0")
        self.assertEqual(json.loads((draft / "meta.json").read_text())["renderer"], "isometric")

    def test_reject_unplayable_board_controls_and_malformed_chords(self):
        for fields,reason in [
            ({"controls":"duet","solution":"R+A"}, "Duet controls"),
            ({"solution":"B+A"}, "Unknown proof input"),
            ({"solution":"R+L12"}, "Unknown proof input"),
            ({"solution":"A2+"}, "Unknown proof input"),
            ({"background":"mist"}, "Use auto"),
            ({"controls":"unknown"}, "Unknown controls")]:
            with self.subTest(fields=fields):
                meta=json.loads((ROOT/"games/floe-post/meta.json").read_text())
                meta.update(fields)
                raw=fixture("floe-post", **{"meta.json":json.dumps(meta)})
                self.assert_rejected(self.generate(raw),reason)

    @REQUIRES_CXX
    def test_two_lane_song_and_moving_action(self):
        # Exercise the duet path through the actual importer and simulation.
        result=self.generate(fixture("neon-tides"))
        self.assertEqual(result.returncode,0,result.stderr)
        header=(self.root/'build/example/check/autogen.hpp').read_text()
        self.assertIn('#define ISO_DUET 1',header)
        self.assertIn('background=2',header)

    @REQUIRES_CXX
    def test_held_chord_in_imported_game(self):
        raw=world_fixture(WORLD_GAME.replace('if(i.dx==1','if(i.a && i.dx==1'))
        raw=raw.replace('"solution": "R"', '"solution": "R+A3"')
        result=self.generate(raw,renderer="2.5d")
        self.assertEqual(result.returncode,0,result.stderr)

    def test_unknown_saved_renderer_rejected_before_compilation(self):
        shutil.copytree(ROOT / "games/floe-post", self.game, ignore=shutil.ignore_patterns("docs"))
        path = self.game / "meta.json"
        meta = json.loads(path.read_text())
        meta["renderer"] = "unknown"
        path.write_text(json.dumps(meta))
        result = subprocess.run([sys.executable, "arcade", "test", "example"], cwd=self.root,
                                text=True, capture_output=True, timeout=30)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Unknown renderer", result.stderr)
        self.assertFalse((self.root / "build/example/check/autogen.hpp").exists())

    @REQUIRES_CXX
    def test_claude_world_contract_repair_and_both_platforms(self):
        result = self.generate("@@ meta.json\n{}\n", world_fixture(), repairs=1, engine="claude",
                               renderer="2.5d", target="both")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        rules = "\n\n".join((ROOT / SKILL / name).read_text() for name in WORLD_RULES)
        for i in range(2):
            call = self.call(i)
            self.assertEqual(call["engine"], "claude")
            self.assertEqual(call["args"][call["args"].index("--model") + 1], OPUS)
            self.assertIn(rules, call["prompt"])
            self.assertNotIn((ROOT / SKILL / RULES[1]).read_text(), call["prompt"])
        record = self.check_record(self.game)
        self.assertEqual(record["renderer"], "2.5d")
        self.assertTrue(record["repair"])
        self.assertEqual(record["skill_sha256"], hashlib.sha256(rules.encode()).hexdigest())
        self.assertEqual(record["request_sha256"], hashlib.sha256(self.call(1)["prompt"].encode()).hexdigest())
        self.assertFalse((self.game / "request.txt").exists())
        for i in range(2):
            request, = (self.root / "build/drafts").glob(f"*/{i}/request.txt")
            self.assertEqual(request.read_text(), self.call(i)["prompt"])
        self.assertEqual(json.loads((self.game / "meta.json").read_text())["renderer"], "2.5d")
        self.assertEqual(self.packages.read_text().splitlines(), ["example mac", "example web"])
        build = self.root / "build/example"
        self.assertIn("PASS Test world", (build / "check/route.log").read_text())
        for directory in ("check", "mac", "web"):
            self.assertIn("#define ISO_WORLD_3D 1", (build / directory / "autogen.hpp").read_text())

    @REQUIRES_CXX
    def test_world_proof_rejects_malformed_commands(self):
        cases = [
            ("s.board(48,48);", "s.board(49,48);"),
            ("s.focus(outcome ? 47 : 0,24,outcome ? 32.f : 8.f);", ""),
            ("s.focus(outcome ? 47 : 0,", "s.focus(48,"),
            ("outcome ? 32.f : 8.f", "7.99f"),
            ("outcome ? 32.f : 8.f", "32.01f"),
            ("s.tile(", "if(outcome)s.tile("),
            ("s.tile(0,", "s.tile(-1,"),
            ("s.tile(47,", "s.tile(48,"),
            ("-16);", "-17);"),
            ("128);", "129);"),
            ("s.prop(", "if(outcome)s.prop("),
            ("s.prop(0,", "s.prop(12,"),
            ("s.prop(0,", "s.prop(-1,"),
            (".2f,0);", ".19f,0);"),
            ("4.f,3);", "4.01f,3);"),
            ("21,.5f", "21,0.f"),
            ('"walk" : "hero"', '"redbox" : "redbox"'),
            # A valid opening alone cannot bypass the world checks on later frames.
            ("s.focus(", "if(!outcome) s.focus("),
        ]
        for source, replacement in cases:
            with self.subTest(source=source, replacement=replacement):
                code = WORLD_GAME.replace(source, replacement)
                self.assertNotEqual(code, WORLD_GAME)
                result = self.generate(world_fixture(code), renderer="2.5d")
                self.assert_rejected(result, "Invalid")
                self.assertNotIn("error:", result.stderr)
                self.assertFalse((self.root / "build/example").exists())


if __name__ == "__main__":
    unittest.main()
