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

"""Check replacement of packaged scans against the real CMake staging step."""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

CMAKE = sys.argv.pop(1) if len(sys.argv) > 1 else "cmake"
STAGER = Path(__file__).resolve().parents[1] / "cmake" / "StageApplicationAssets.cmake"


class RuntimeAssetsTest(unittest.TestCase):
    def test_removed_scan_and_atlas_do_not_survive_the_next_build(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "assets"
            building = source / "building"
            building.mkdir(parents=True)
            runtime = root / "bin"
            (runtime / "shaders").mkdir(parents=True)
            (runtime / "shaders" / "engine.spv").write_bytes(b"engine shader")
            (building / "scan.obj").write_text("first model")
            (building / "scan-texture").write_bytes(b"old atlas")

            def stage():
                result = subprocess.run(
                    [CMAKE, "-DSOURCE_DIR=" + str(source), "-DOUTPUT_DIR=" + str(runtime),
                     "-P", str(STAGER)], capture_output=True, text=True,
                )
                self.assertEqual(result.returncode, 0, result.stderr)

            stage()
            self.assertTrue((runtime / "building" / "scan-texture").exists())
            (building / "scan-texture").unlink()
            (building / "scan.obj").write_text("new untextured model")
            stage()
            self.assertFalse((runtime / "building" / "scan-texture").exists())
            self.assertEqual((runtime / "building" / "scan.obj").read_text(), "new untextured model")
            (building / "scan.obj").unlink()
            stage()
            self.assertFalse((runtime / "building" / "scan.obj").exists())
            self.assertEqual((runtime / "shaders" / "engine.spv").read_bytes(), b"engine shader")

    def test_refuses_to_stage_over_the_source_assets(self):
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary) / "assets"
            (source / "building").mkdir(parents=True)
            scan = source / "building" / "scan.obj"
            scan.write_text("original scan")
            result = subprocess.run(
                [CMAKE, "-DSOURCE_DIR=" + str(source), "-DOUTPUT_DIR=" + str(source),
                 "-P", str(STAGER)], capture_output=True, text=True,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(scan.read_text(), "original scan")


if __name__ == "__main__":
    unittest.main()
