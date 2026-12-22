"""Offline updater tests with invented releases, temporary installs and no game data."""
import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import stat
import sys
import tempfile
import time
import unittest
from unittest import mock
import urllib.request
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "launcher"))
import update_mksf as update  # noqa: E402

CURRENT = "v0.1.0-preview.2"
TAG = "v0.1.0-preview.10"


def package(title="OpenMKSF-US", target="us", version=TAG, extra=None, omit=None):
    cfg = "slus_00824" if target == "us" else target
    data = io.BytesIO()
    with zipfile.ZipFile(data, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for name in (title + ".exe", "Start here.txt", "app/setup_game.py", "app/update_mksf.py",
                     "app/build.txt", "app/Level select.cmd", "app/python/python.exe", "app/cc/bin/clang.exe",
                     "app/disc_setup.py", "app/movie.json", "app/tools/mksf_mcp.py", f"app/data/runs-{target}.json",
                     "app/tools/build_headless.py", "app/tools/mksf_cdf.py", "app/psyq-recomp/recomp/psxrecomp.py",
                     "app/engine/objects.json", "app/engine/SDL3.dll", "app/engine/SDL3.lib",
                     f"app/config/{cfg}.json", f"app/data/disc-{target}.json",
                     f"app/data/overlays-{target}.tsv", *(["app/runs/warehouse-forward.txt"] if target == "us" else
                     ["app/runs/p1999-start.txt", "app/runs/p1999-sonya.txt"])):
            if name != omit:
                archive.writestr(title + "/" + name, b"synthetic")
        archive.writestr(title + "/app/edition.txt", target + "\n")
        archive.writestr(title + "/app/version.txt", version + "\n")
        if extra is not None:
            archive.writestr(extra, b"extra")
    return data.getvalue()


def release(blob, tag=TAG, title="OpenMKSF-US"):
    asset = {"name": title + "-win64.zip", "state": "uploaded", "size": len(blob),
             "digest": "sha256:" + hashlib.sha256(blob).hexdigest()}
    return {"tag_name": tag, "draft": False, "prerelease": "-preview." in tag, "assets": [asset]}


class Updates(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.base = Path(temp.name).resolve()
        self.root = self.base / "renamed current folder"
        self.app = self.root / "app"
        self.app.mkdir(parents=True)
        (self.app / "edition.txt").write_text("us\n")
        (self.app / "version.txt").write_text(CURRENT)
        self.home = self.base / "user/OpenMKSF/us"
        self.home.mkdir(parents=True)
        self.stamp = self.home / "last-update-check"
        self.marker = self.home / "auto-update.txt"
        self.dest = self.base / ("OpenMKSF-US-" + TAG)
        self.blob = package()
        self.digest = hashlib.sha256(self.blob).hexdigest()
        self.releases = [release(self.blob)]
        for patch in (mock.patch.dict(os.environ, LOCALAPPDATA=str(self.base / "user")),
                      mock.patch.object(update, "ROOT", self.root),
                      mock.patch.object(update, "fetch", side_effect=self.fetch)):
            patch.start()
            self.addCleanup(patch.stop)

    def fetch(self, url, timeout):
        if url == update.API:
            self.assertEqual(timeout, 5)
            return io.BytesIO(json.dumps(self.releases).encode())
        self.assertEqual(timeout, 15)
        return io.BytesIO(self.blob)

    def cli(self, *command, success=True):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            status = update.main(command)
        self.assertEqual(status, 0 if success else 1, err.getvalue())
        self.assertEqual(bool(err.getvalue()), not success)
        if not success:
            self.assertEqual(out.getvalue(), "")
            self.assertNotIn("Traceback", err.getvalue())
            self.assertNotIn(str(self.base), err.getvalue())
        return out.getvalue().strip()

    def test_default_off_and_manual_is_one_time(self):
        (self.home.parent / "p1999").mkdir()
        (self.home.parent / "p1999/auto-update.txt").touch()
        self.assertEqual(self.cli("--check"), "skip")
        update.fetch.assert_not_called()
        self.assertEqual(self.cli("--check", "--manual"), f"available {TAG} {self.digest}")
        self.assertEqual(self.cli("--check"), "skip")
        update.fetch.assert_called_once_with(update.API, 5)
        self.assertFalse(self.stamp.exists())
        self.assertFalse(self.marker.exists())

    def test_only_successful_checks_throttle_for_24_hours(self):
        self.marker.touch()
        self.releases = {}
        self.cli("--check", success=False)
        self.assertFalse(self.stamp.exists())
        self.releases = []
        self.assertEqual(self.cli("--check"), "none")
        self.assertEqual(self.cli("--check"), "skip")
        self.assertEqual(self.cli("--check", "--manual"), "none")
        previous = time.time() - 86401
        os.utime(self.stamp, (previous, previous))
        self.assertEqual(self.cli("--check"), "none")
        self.assertEqual(update.fetch.call_count, 4)

    def test_numeric_order_stable_channel_and_no_downgrades(self):
        self.releases.extend([release(self.blob, "v0.1.0-preview.9"),
                              release(self.blob, "v0.1.0-invalid"),
                              dict(release(self.blob, "v0.2.0"), draft=True)])
        self.assertEqual(self.cli("--check", "--manual"), f"available {TAG} {self.digest}")
        self.releases.append(release(self.blob, "v0.1.0"))
        self.assertEqual(self.cli("--check", "--manual"), f"available v0.1.0 {self.digest}")
        (self.app / "version.txt").write_text("v0.1.0")
        self.releases.append(release(self.blob, "v1.2.3-preview.1"))
        self.assertEqual(self.cli("--check", "--manual"), "none")
        self.cli("--install", TAG, self.digest, success=False)
        self.releases.extend([release(self.blob, "v0.10.0"), release(self.blob, "v0.9.1")])
        self.assertEqual(self.cli("--check", "--manual"), f"available v0.10.0 {self.digest}")

    def test_reject_unusable_release_metadata(self):
        record = self.releases[0]
        for change in ({"digest": None}, {"digest": "sha256:abc"}, {"size": True}, {"size": 0},
                       {"size": update.MAX_DOWNLOAD + 1}, {"state": "pending"},
                       {"name": "OpenMKSF-Prototype-win64.zip"}):
            with self.subTest(change=change):
                self.releases = [dict(record, assets=[dict(record["assets"][0], **change)])]
                self.cli("--check", "--manual", success=False)
        self.releases = [dict(record, assets=record["assets"] * 2)]
        self.cli("--check", "--manual", success=False)

    def test_redirects_limited_to_github_release_storage(self):
        redirect = update.ReleaseRedirect().redirect_request
        request = urllib.request.Request(update.DOWNLOAD + "/v1.2.3/OpenMKSF-US-win64.zip")
        valid = "https://release-assets.githubusercontent.com/package"
        self.assertEqual(redirect(request, None, 302, "", {}, valid).full_url, valid)
        with self.assertRaises(update.UpdateError):
            redirect(urllib.request.Request(update.API), None, 302, "", {}, valid)
        for url in ("http://objects.githubusercontent.com/file", "https://example.org/file",
                    "https://release-assets.githubusercontent.com@example.org/"):
            with self.subTest(url=url), self.assertRaises(update.UpdateError):
                redirect(request, None, 302, "", {}, url)

    def test_confirmation_cannot_be_reused_for_a_changed_asset(self):
        self.cli("--install", TAG, "0" * 64, success=False)
        self.cli("--install", "v1.0.0", self.digest, success=False)
        self.cli("--install", "../elsewhere", self.digest, success=False)
        self.assertEqual(update.fetch.call_args_list, [mock.call(update.API, 5)] * 2)
        self.assertFalse(self.dest.exists())

    def test_corrupt_or_partial_download_cleans_staging(self):
        original = self.blob
        for bad in (original[:-1], original + b"x", b"x" + original[1:]):
            self.blob = bad
            self.cli("--install", TAG, self.digest, success=False)
            self.assertFalse(self.dest.exists())
            self.assertEqual(list(self.base.glob(".mksf-*")), [])

    def test_timeout_and_extraction_failure_leave_no_partial_install(self):
        with mock.patch.object(update.time, "monotonic", side_effect=[0, 1, 2, 3, 305]):
            self.cli("--install", TAG, self.digest, success=False)
        with mock.patch.object(update.shutil, "copyfileobj", side_effect=OSError("Disk full")):
            self.cli("--install", TAG, self.digest, success=False)
        self.assertFalse(self.dest.exists())
        self.assertEqual(list(self.base.glob(".mksf-*")), [])

    def test_reject_unsafe_or_incomplete_packages_even_with_matching_digest(self):
        link = zipfile.ZipInfo("OpenMKSF-US/app/link")
        link.external_attr = (stat.S_IFLNK | 0o777) << 16
        for change in ({"target": "p1999"}, {"title": "OpenMKSF-Prototype"}, {"version": CURRENT},
                       {"omit": "app/tools/mksf_mcp.py"}, {"omit": "app/runs/warehouse-forward.txt"},
                       {"omit": "app/python/python.exe"}, {"extra": link}, {"extra": "outside.txt"},
                       {"extra": "OpenMKSF-US/app/../../escaped"}, {"extra": "OpenMKSF-US/app/setup_game.PY"},
                       {"extra": "OpenMKSF-US/app/NUL.txt"}, {"extra": "OpenMKSF-US/app/x:stream"},
                       {"extra": "OpenMKSF-US/app/bad. "}, {"extra": "OpenMKSF-US/app/..\\escaped"},
                       {"extra": "OpenMKSF-US/app/disc.bin"}, {"extra": "OpenMKSF-US/game/save.mcd"}):
            with self.subTest(change=change):
                self.blob = package(**change)
                self.releases = [release(self.blob)]
                self.cli("--install", TAG, hashlib.sha256(self.blob).hexdigest(), success=False)
                self.assertEqual(set(self.base.iterdir()), {self.root, self.base / "user"})
        with mock.patch.object(update, "MAX_UNPACKED", 8):
            self.blob = package()
            self.releases = [release(self.blob)]
            self.cli("--install", TAG, self.digest, success=False)
            self.assertFalse(self.dest.exists())

    def test_existing_destination_and_checkout_preserved(self):
        self.dest.mkdir()
        save = self.dest / "save.mcd"
        save.write_bytes(b"progress")
        self.assertEqual(self.cli("--check", "--manual"), f"exists {TAG}")
        self.cli("--install", TAG, self.digest, success=False)
        self.assertEqual(save.read_bytes(), b"progress")
        (self.root / ".git").touch()
        self.cli("--install", "v1.2.3", self.digest, success=False)
        update.fetch.assert_called_once_with(update.API, 5)

    def test_install_both_editions_beside_original_without_copying_user_files(self):
        (self.root / "disc.bin").write_bytes(b"disc")
        (self.home / "save.mcd").write_bytes(b"save")
        for target, title in update.TITLES.items():
            with self.subTest(target=target):
                (self.app / "edition.txt").write_text(target)
                self.blob = package(title, target)
                self.releases = [release(self.blob, title=title)]
                self.releases[0]["assets"][0]["browser_download_url"] = "https://example.org/ignored"
                result = self.cli("--check", "--manual")
                self.assertEqual(self.cli("--install", *result.split()[1:]), "installed " + TAG)
                self.assertEqual(update.fetch.call_args, mock.call(f"{update.DOWNLOAD}/{TAG}/{title}-win64.zip", 15))
                dest = self.base / f"{title}-{TAG}"
                self.assertTrue((dest / f"{title}.exe").is_file())
                self.assertEqual((dest / "app/edition.txt").read_text().strip(), target)
                self.assertFalse((dest / "disc.bin").exists())
                self.assertFalse((dest / "save.mcd").exists())
                self.assertEqual((self.root / "disc.bin").read_bytes(), b"disc")
                self.assertEqual((self.home / "save.mcd").read_bytes(), b"save")
                self.assertEqual(list(self.base.glob(".mksf-*")), [])


if __name__ == "__main__":
    unittest.main()
