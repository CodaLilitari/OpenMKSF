"""Use a fake updater process and an invisible WinForms instance on Windows."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
LAUNCHER = HERE.parent / "launcher"
CSC = Path(os.environ.get("SystemRoot", "")) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"


@unittest.skipUnless(os.name == "nt" and CSC.is_file(), "Requires Windows x64 and .NET Framework")
class LauncherUpdates(unittest.TestCase):
    def test_update_consent_fallback_and_handoff(self):
        for edition in ("us", "p1999"):
            with self.subTest(edition=edition), tempfile.TemporaryDirectory() as temp:
                root = Path(temp) / "current version"
                app = root / "app"
                (app / "python").mkdir(parents=True)
                (app / "edition.txt").write_text(edition)
                (app / "levels.txt").write_text("warehouse\tWarehouse\nsewer-2\tSewer 2\n")
                (app / "setup_game.py").touch()
                (app / "update_mksf.py").touch()
                program = root / "Test.exe"
                flags = ["/define:PROTOTYPE"] if edition == "p1999" else []
                subprocess.run([CSC, "/nologo", "/codepage:65001", "/platform:x64", "/main:OpenMKSF.SetupWindow",
                                "/out:" + str(program), *flags, LAUNCHER / "Launcher.cs", LAUNCHER / "Updates.cs",
                                HERE / "LauncherUpdates.cs"], check=True, timeout=30, cwd=root)
                shutil.copyfile(program, app / "python/python.exe")
                result = subprocess.run([program], cwd=root, env=dict(os.environ, LOCALAPPDATA=temp),
                                        capture_output=True, timeout=32, creationflags=subprocess.CREATE_NO_WINDOW)
                self.assertEqual(result.returncode, 0, result.stderr)
