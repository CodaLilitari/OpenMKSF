"""The recompiler configs, the native code in src/ and the build lists must name the same things."""
import json
import re
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import build_headless  # noqa: E402
import package_windows  # noqa: E402

CONFIGS = ("slus_00824", "p1999")


def unique(pairs):
    """JSON keeps only the last of two equal keys, and says nothing."""
    keys = [key for key, _ in pairs]
    twice = {key for key in keys if keys.count(key) > 1}
    if twice:
        raise ValueError(f"given twice: {', '.join(sorted(twice))}")
    return dict(pairs)


class Configs(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.configs = {name: json.loads((ROOT / "config" / f"{name}.json").read_text(encoding="utf-8"),
                                        object_pairs_hook=unique) for name in CONFIGS}
        cls.sources = {path.stem: path.read_text(encoding="utf-8") for path in (ROOT / "src").glob("*.c")}
        cls.natives = {}
        for stem, text in cls.sources.items():
            for name in re.findall(r"^void (mksf_\w+)\s*\(psx_cpu \*c\)\s*\{", text, re.M):
                cls.natives[name] = stem

    def overrides(self, name):
        config = self.configs[name]
        return {**config["overrides"], **{a: n for table in config.get("overlay_overrides", {}).values()
                                          for a, n in table.items()}}

    def test_every_override_has_its_native_function_and_every_native_its_override(self):
        used = set()
        for name in CONFIGS:
            for address, native in self.overrides(name).items():
                self.assertIn(native, self.natives, f"{name} {address}")
                self.assertNotIn(native, used, "one native function, one address")
                used.add(native)
        library = {n for n, stem in self.natives.items() if stem.startswith("lib")}
        self.assertEqual(library - used, set())

    def test_library_glue_only_names_entry_points(self):
        """The replacements are psyq-recomp's. What this repository adds is where each build links them."""
        for stem, text in self.sources.items():
            if not stem.startswith("lib"):
                continue
            code = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
            for line in filter(str.strip, code.splitlines()):
                with self.subTest(stem, line=line):
                    if line == '#include "runtime.h"':
                        continue
                    match = re.fullmatch(r"void (mksf_\w+)\s*\(psx_cpu \*c\)\s*\{ psx_lib\w+\(c, 0x([0-9A-F]{8})u"
                                         r"(?:, 0x[0-9A-F]{8}u)?\); \}", line)
                    self.assertIsNotNone(match)
                    address = f"0x{match[2].lower()}"
                    self.assertIn((address, match[1]), [pair for name in CONFIGS for pair in self.overrides(name).items()])

    def test_notes_name_the_native_function_that_answers(self):
        for name in CONFIGS:
            overrides = self.overrides(name)
            for address, note in self.configs[name]["known"].items():
                named = re.findall(r"Overridden natively \((mksf_\w+)", note)
                if named:
                    self.assertEqual(named, [overrides.get(address)], f"{name} {address}")

    def test_build_lists_match_the_files(self):
        self.assertEqual(sorted(package_windows.GLUE), sorted(self.sources))
        runtime = build_headless.toolkit() / "runtime"
        listed = build_headless.RUNTIME_SOURCES
        self.assertEqual([f for f in listed if not (runtime / f).is_file()], [])
        self.assertEqual({p.name for p in runtime.glob("lib*.c")} - set(listed), set())


if __name__ == "__main__":
    unittest.main()
