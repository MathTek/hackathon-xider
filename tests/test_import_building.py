# Copyright (c) 2026 ETIB Corporation
#
# Permission is hereby granted, free of charge, to any person obtaining a copy of
# this software and associated documentation files (the "Software"), to deal in
# the Software without restriction, including without limitation the rights to
# use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
# of the Software, and to permit persons to whom the Software is furnished to do
# so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""Exercise the importer's real files and CLI, without third-party packages."""

from pathlib import Path
import base64
import contextlib
import io
import math
import os
import runpy
import subprocess
import sys
import tempfile
import unittest
from unittest import mock


IMPORTER = Path(__file__).resolve().parents[1] / "tools" / "import-building.py"
TRIANGLE = "v 10 0 0\nv 12 0 0\nv 10 2 0\nf 1 2 3\n"
PNG = base64.b64decode(
    "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+jRZkAAAAASUVORK5CYII="
)


class ImportBuildingTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.source = self.root / "my building.obj"
        self.output = self.root / "assets"
        self.source.write_text(TRIANGLE, encoding="utf-8")

    def run_import(self, *arguments):
        return subprocess.run(
            [sys.executable, str(IMPORTER), str(self.source),
             "--output-dir", str(self.output), *map(str, arguments)],
            capture_output=True, text=True, check=False,
        )

    def test_imports_geometry_with_spaces_in_path_and_reports_triangles(self):
        result = self.run_import()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("1 triangle", result.stdout)
        self.assertIn("v 10 0 0", (self.output / "scan.obj").read_text())
        self.assertIn("f 1 2 3", (self.output / "scan.obj").read_text())

    def test_triangulates_convex_faces_and_resolves_negative_indices(self):
        self.source.write_text(
            "v 0 0 0\nv 2 0 0\nv 2 2 0\nv 0 2 0\n"
            "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
            "f -4/-4 -3/-3 -2/-2 -1/-1\n"
        )
        result = self.run_import()
        self.assertEqual(result.returncode, 0, result.stderr)
        faces = [line for line in (self.output / "scan.obj").read_text().splitlines()
                 if line.startswith("f ")]
        self.assertEqual(faces, ["f 1/1 2/2 3/3", "f 1/1 3/3 4/4"])

    def test_rejects_bad_geometry_without_replacing_a_valid_scan(self):
        self.output.mkdir()
        destination = self.output / "scan.obj"
        destination.write_text(TRIANGLE)
        invalid = [
            "v nan 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n",
            "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 9\n",
            "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 0 2 3\n",
            "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1/1 2/2 3/3\n",
            "v 0 0 0\nv 1 0 0\nv 0 1 0\n",
            "v 0 0 0\nv 0 0 0\nv 0 0 0\nf 1 2 3\n",
        ]
        for geometry in invalid:
            with self.subTest(geometry=geometry):
                self.source.write_text(geometry)
                result = self.run_import("--force")
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(destination.read_text(), TRIANGLE)

    def test_requires_force_to_replace_a_scan(self):
        first = self.run_import()
        self.assertEqual(first.returncode, 0, first.stderr)
        self.source.write_text(TRIANGLE.replace("12 0 0", "15 0 0"))
        result = self.run_import()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("--force", result.stderr)
        self.assertIn("v 12 0 0", (self.output / "scan.obj").read_text())

    def test_copies_one_atlas_and_removes_it_on_an_untextured_replacement(self):
        texture = self.root / "facade.png"
        texture.write_bytes(PNG)
        first = self.run_import("--texture", texture)
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertEqual((self.output / "scan-texture").read_bytes(), PNG)
        second = self.run_import("--force")
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertFalse((self.output / "scan-texture").exists())

    def test_rejects_an_invalid_texture_before_writing_geometry(self):
        texture = self.root / "broken.png"
        texture.write_text("not an image")
        result = self.run_import("--texture", texture)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse((self.output / "scan.obj").exists())

    def test_rejects_self_intersecting_polygons(self):
        vertices = ["v {} {} 0".format(math.cos(2 * math.pi * index / 5),
                                      math.sin(2 * math.pi * index / 5))
                    for index in range(5)]
        self.source.write_text("\n".join(vertices) + "\nf 1 3 5 2 4\n")
        result = self.run_import()
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse((self.output / "scan.obj").exists())

    def test_restores_both_files_after_a_failed_replacement(self):
        texture = self.root / "facade.png"
        texture.write_bytes(PNG)
        first = self.run_import("--texture", texture)
        self.assertEqual(first.returncode, 0, first.stderr)
        previous = (self.output / "scan.obj").read_bytes()
        self.source.write_text(TRIANGLE.replace("12 0 0", "15 0 0"))
        texture.write_bytes(PNG + b"new atlas")
        importer = runpy.run_path(str(IMPORTER), run_name="import_test")
        real_replace = os.replace
        real_unlink = Path.unlink

        for fault in ("replace", "remove"):
            with self.subTest(fault=fault):
                failed = False

                def replace(source, target):
                    nonlocal failed
                    if fault == "replace" and Path(target).name == "scan.obj" and not failed:
                        failed = True
                        raise OSError("simulated geometry replacement failure")
                    return real_replace(source, target)

                def unlink(path, *args, **kwargs):
                    nonlocal failed
                    if fault == "remove" and path == self.output / "scan-texture" and not failed:
                        failed = True
                        raise OSError("simulated atlas removal failure")
                    return real_unlink(path, *args, **kwargs)

                arguments = [str(IMPORTER), str(self.source), "--output-dir", str(self.output), "--force"]
                if fault == "replace":
                    arguments += ["--texture", str(texture)]
                with mock.patch.object(sys, "argv", arguments), \
                        mock.patch("os.replace", side_effect=replace), \
                        mock.patch.object(Path, "unlink", unlink), \
                        contextlib.redirect_stderr(io.StringIO()), \
                        self.assertRaises(SystemExit):
                    importer["main"]()
                self.assertTrue(failed)
                self.assertEqual((self.output / "scan.obj").read_bytes(), previous)
                self.assertEqual((self.output / "scan-texture").read_bytes(), PNG)


if __name__ == "__main__":
    unittest.main()
