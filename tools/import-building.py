#!/usr/bin/env python3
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

"""Validate and package a building OBJ and an optional single texture atlas."""

import argparse
import math
import os
from pathlib import Path
import shutil
import sys
import tempfile


def cross(left, right):
    """Return a three-dimensional cross product."""
    return (left[1] * right[2] - left[2] * right[1],
            left[2] * right[0] - left[0] * right[2],
            left[0] * right[1] - left[1] * right[0])


def subtract(left, right):
    """Return a three-dimensional difference."""
    return tuple(a - b for a, b in zip(left, right))


def segments_intersect(a, b, c, d, epsilon):
    """Reject crossing or touching non-adjacent edges in the polygon plane."""
    def orientation(p, q, r):
        value = (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
        return 0 if abs(value) <= epsilon else (1 if value > 0 else -1)

    def contains(p, q, r):
        return all(min(p[axis], q[axis]) <= r[axis] <= max(p[axis], q[axis])
                   for axis in (0, 1))

    o1, o2 = orientation(a, b, c), orientation(a, b, d)
    o3, o4 = orientation(c, d, a), orientation(c, d, b)
    if o1 * o2 < 0 and o3 * o4 < 0:
        return True
    return ((o1 == 0 and contains(a, b, c)) or (o2 == 0 and contains(a, b, d))
            or (o3 == 0 and contains(c, d, a)) or (o4 == 0 and contains(c, d, b)))


def prepare_obj(source):
    """Validate indices/numbers and triangulate convex, planar OBJ faces."""
    records = []
    vertices = []
    counts = [0, 0, 0]
    faces = []
    for line_number, raw in enumerate(source.read_text(encoding="utf-8-sig").splitlines(), 1):
        parts = raw.split("#", 1)[0].split()
        if not parts:
            continue
        kind, values = parts[0], parts[1:]
        try:
            if kind in ("v", "vt", "vn"):
                required = 2 if kind == "vt" else 3
                numbers = [float(value) for value in values]
                if len(numbers) < required or not all(math.isfinite(n) and abs(n) <= 1e30 for n in numbers):
                    raise ValueError("invalid or non-finite coordinates")
                if kind == "v":
                    if len(numbers) == 4 and numbers[3] != 1:
                        raise ValueError("export Cartesian vertices (homogeneous w must be 1)")
                    vertices.append(tuple(numbers[:3]))
                counts[("v", "vt", "vn").index(kind)] += 1
                records.append(" ".join(parts))
            elif kind == "f":
                if len(values) < 3:
                    raise ValueError("a face needs at least three vertices")
                face = []
                for value in values:
                    indices = value.split("/")
                    if len(indices) > 3 or not indices[0]:
                        raise ValueError("invalid face reference")
                    resolved = []
                    for axis, index in enumerate(indices):
                        if not index:
                            resolved.append("")
                            continue
                        number = int(index)
                        if number == 0:
                            raise ValueError("OBJ indices cannot be zero")
                        number = number if number > 0 else counts[axis] + number + 1
                        if number < 1:
                            raise ValueError("face index is out of range")
                        resolved.append(str(number))
                    face.append(resolved)
                faces.append((line_number, face))
            elif kind in ("o", "g", "s"):
                # Names are unnecessary for a single combined building mesh.
                continue
            elif kind not in ("mtllib", "usemtl"):
                raise ValueError("unsupported OBJ record: " + kind)
        except ValueError as error:
            raise ValueError("line {}: {}".format(line_number, error)) from error

    triangles = 0
    for line_number, face in faces:
        for reference in face:
            for axis, index in enumerate(reference):
                if index and int(index) > counts[axis]:
                    raise ValueError("line {}: face index is out of range".format(line_number))
        positions = [vertices[int(reference[0]) - 1] for reference in face]
        normal = cross(subtract(positions[1], positions[0]), subtract(positions[2], positions[0]))
        normal_size = math.sqrt(sum(n * n for n in normal))
        if normal_size == 0:
            raise ValueError("line {}: degenerate face; repair the mesh before import".format(line_number))
        if len(face) > 3:
            extent = max(math.dist(positions[0], point) for point in positions)
            drop_axis = max(range(3), key=lambda axis: abs(normal[axis]))
            projected = [tuple(value for axis, value in enumerate(point) if axis != drop_axis)
                         for point in positions]
            for first in range(len(face)):
                for second in range(first + 1, len(face)):
                    if second == first + 1 or (first == 0 and second == len(face) - 1):
                        continue
                    if segments_intersect(projected[first], projected[(first + 1) % len(face)],
                                          projected[second], projected[(second + 1) % len(face)],
                                          extent * extent * 1e-10):
                        raise ValueError("line {}: self-intersecting face".format(line_number))
            for index, point in enumerate(positions):
                distance = abs(sum(a * b for a, b in zip(subtract(point, positions[0]), normal))) / normal_size
                turn = cross(subtract(positions[(index + 1) % len(face)], point),
                             subtract(positions[(index + 2) % len(face)], positions[(index + 1) % len(face)]))
                if distance > extent * 1e-5 or sum(a * b for a, b in zip(turn, normal)) <= 0:
                    raise ValueError("line {}: triangulate non-convex/non-planar faces before import".format(line_number))
        for index in range(1, len(face) - 1):
            records.append("f " + " ".join("/".join(ref) for ref in (face[0], face[index], face[index + 1])))
            triangles += 1
    if not triangles:
        raise ValueError("the OBJ contains no triangle mesh")
    return "# Building imported for XIDER; original coordinates preserved.\n" + "\n".join(records) + "\n", triangles


def install_scan(destination, geometry, texture):
    """Stage and replace the pair, restoring both old files after an I/O failure."""
    names = ("scan.obj", "scan-texture")
    destination.mkdir(parents=True, exist_ok=True)
    staging = Path(tempfile.mkdtemp(prefix=".import-", dir=str(destination)))
    keep_backups = False
    try:
        (staging / "scan.obj").write_text(geometry, encoding="utf-8")
        if texture is not None:
            (staging / "scan-texture").write_bytes(texture)
        existed = {name: (destination / name).exists() for name in names}
        for name in names:
            if existed[name]:
                shutil.copy2(destination / name, staging / ("previous-" + name))
        try:
            if texture is not None:
                os.replace(staging / "scan-texture", destination / "scan-texture")
            os.replace(staging / "scan.obj", destination / "scan.obj")
            if texture is None and existed["scan-texture"]:
                (destination / "scan-texture").unlink()
        except OSError as error:
            try:
                for name in names:
                    if existed[name]:
                        os.replace(staging / ("previous-" + name), destination / name)
                    elif (destination / name).exists():
                        (destination / name).unlink()
            except OSError as rollback_error:
                keep_backups = True
                raise OSError("replacement and recovery failed; remaining backups are in {}: {}"
                              .format(staging, rollback_error)) from error
            raise
    finally:
        if not keep_backups:
            shutil.rmtree(staging)


def main():
    """Import only after validation; an existing scan requires explicit replacement."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="building OBJ exported by the scanning software")
    parser.add_argument("--texture", type=Path, help="optional PNG/JPEG atlas used by the OBJ UVs")
    parser.add_argument("--output-dir", type=Path,
                        default=Path(__file__).resolve().parents[1] / "assets" / "building")
    parser.add_argument("--force", action="store_true", help="replace the previously imported scan")
    args = parser.parse_args()
    try:
        if args.source.suffix.lower() != ".obj":
            raise ValueError("export the building as an OBJ mesh first")
        geometry, triangles = prepare_obj(args.source)
        texture = args.texture.read_bytes() if args.texture else None
        if texture is not None and not (texture.startswith(b"\x89PNG\r\n\x1a\n") or texture.startswith(b"\xff\xd8\xff")):
            raise ValueError("the texture must be a PNG or JPEG image")
        destination = args.output_dir
        if (destination / "scan.obj").exists() and not args.force:
            raise ValueError("a scan already exists; use --force to replace it")
        install_scan(destination, geometry, texture)
        print("Imported {} triangle(s) into {}".format(triangles, destination))
        print("Rebuild and restart the application, then choose 'Scan du batiment'.")
        print("OBJ materials are ignored; textures require one atlas supplied with --texture.")
        if triangles > 50000:
            print("Large scan: simplify the mesh and measure performance on the target device.", file=sys.stderr)
    except (OSError, UnicodeError, ValueError) as error:
        parser.exit(1, "Import failed: {}\n".format(error))


if __name__ == "__main__":
    main()
