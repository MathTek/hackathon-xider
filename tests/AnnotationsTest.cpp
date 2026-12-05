/*
 Copyright (c) 2026 ETIB Corporation

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in
 the Software without restriction, including without limitation the rights to
 use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 of the Software, and to permit persons to whom the Software is furnished to do
 so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
 */

/** @file @brief Exercise model-space picking and persistent intervention plans.
 */

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

#include "building/Annotations.hpp"

namespace
{
	using namespace app::building;
	int failures		 = 0;
	const float infinity = std::numeric_limits<float>::infinity();

	void expect(bool condition, std::string_view message)
	{
		if (!condition) {
			std::cerr << "FAILED: " << message << '\n';
			++failures;
		}
	}

	bool close(float actual, float expected)
	{
		return std::abs(actual - expected) < 0.00001f;
	}

	void expectRejected(std::string_view text, std::string_view message)
	{
		bool rejected = false;
		try {
			(void)parsePlan(text);
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		expect(rejected, message);
	}

	void testPicking()
	{
		const Triangle front { { -1, -1, 0 }, { 1, -1, 0 }, { 0, 1, 0 } };
		const Triangle back { { -1, -1, -2 }, { 0, 1, -2 }, { 1, -1, -2 } };
		const std::array triangles { back, front };
		const auto hit =
			intersectTriangles({ { 0, 0, 3 }, { 0, 0, -4 } }, triangles);
		expect(hit.has_value(), "a forward ray hits the surface");
		if (hit) {
			expect(hit->point == Vec3 { 0, 0, 0 } && close(hit->distance, 3),
				   "the nearest surface occludes farther triangles with unit "
				   "distance");
			expect(hit->normal == Vec3 { 0, 0, 1 },
				   "the normal faces the ray origin");
		}
		const auto reverse = intersectTriangles({ { 0, 0, -1 }, { 0, 0, 1 } },
												std::span(&front, 1));
		expect(reverse && reverse->normal == Vec3 { 0, 0, -1 },
			   "back faces are picked and their normals face the ray origin");
		expect(!intersectTriangles({ { 3, 0, 1 }, { 0, 0, -1 } }, triangles),
			   "a missed ray produces no placement");
		expect(!intersectTriangles({ { 0, 0, 1 }, { 0, 0, 1 } }, triangles),
			   "triangles behind the origin are ignored");
		expect(!intersectTriangles({ { 0, 0, 1 }, { 0, 0, 0 } }, triangles),
			   "zero directions are invalid");
		expect(!intersectTriangles({ { infinity, 0, 1 }, { 0, 0, -1 } },
								   triangles),
			   "nonfinite origins are invalid");
		expect(!intersectTriangles({ { 0, 0, 1 }, { 0, infinity, -1 } },
								   triangles),
			   "nonfinite directions are invalid");
		expect(!intersectTriangles({ { 0, 0, 1 }, { 1, 0, 0 } }, triangles),
			   "parallel rays are ignored");
		expect(!intersectTriangles({ { 0, 0, 1 }, { 0, 0, -1 } }, {}),
			   "missing geometry cannot be picked");
		const std::array invalid {
			Triangle { { 0, 0, 0 }, { 0, 0, 0 }, { 1, 0, 0 } },
			Triangle { { infinity, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 } }, front
		};
		expect(intersectTriangles({ { 0, 0, 1 }, { 0, 0, -1 } }, invalid)
				   .has_value(),
			   "degenerate and corrupt triangles do not hide valid surfaces");
		expect(intersectTriangles({ { -1, -1, 1 }, { 0, 0, -1 } },
								  std::span(&front, 1))
				   .has_value(),
			   "triangle vertices are pickable");
		const Triangle tiny { { 0, 0, 0 }, { 1e-20f, 0, 0 }, { 0, 1e-20f, 0 } };
		expect(intersectTriangles(
				   { { 2e-21f, 2e-21f, 1e-20f }, { 0, 0, -1e-30f } },
				   std::span(&tiny, 1))
				   .has_value(),
			   "picking is stable for tiny geometry and rays");
	}

	void testFingerprint()
	{
		std::array geometry { Triangle {
			{ 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 } } };
		const auto original = modelFingerprint(geometry);
		expect(!original.empty() && original == modelFingerprint(geometry),
			   "finite planar geometry has a stable key");
		geometry[0].b[0] = 2;
		expect(original != modelFingerprint(geometry),
			   "replacement geometry has a separate plan key");
		geometry[0].b[0] = infinity;
		expect(modelFingerprint(geometry).empty(),
			   "nonfinite geometry has no key");
		expect(modelFingerprint({}).empty(), "missing geometry has no key");
	}

	void testPlanEditing()
	{
		InterventionPlan plan;
		const SurfaceHit hit { { 1, 2, 3 }, { 0, 0, 4 }, 8 };
		const auto access =
			addAnnotation(plan, AnnotationKind::Access, hit, 19, "Entrée nord");
		const auto risk =
			addAnnotation(plan, AnnotationKind::Risk, hit, 2, "Danger");
		expect(access == 1 && risk == 2, "new annotations receive stable IDs");
		if (plan.annotations.size() == 2) {
			expect(plan.annotations[0].point == hit.point
					   && plan.annotations[0].normal == Vec3 { 0, 0, 1 }
					   && plan.annotations[0].radius == 0,
				   "access points retain original coordinates and a normalized "
				   "normal");
			expect(plan.annotations[1].radius == 2,
				   "risks retain their model-space radius");
		}
		expect(renameAnnotation(plan, access, "Porte \"nord\" \\ accès"),
			   "Unicode, quotes and backslashes are valid labels");
		const auto saved = serializePlan(plan);
		for (const std::string &name:
			 { std::string {}, std::string("   "), std::string("bad\nname"),
			   std::string(121, 'x'), std::string("a\0b", 3) }) {
			expect(!renameAnnotation(plan, access, name),
				   "invalid renames are rejected");
			expect(addAnnotation(plan, AnnotationKind::Access, hit, 0, name)
					   == 0,
				   "invalid names cannot create annotations");
			expect(serializePlan(plan) == saved,
				   "failed edits leave the complete plan unchanged");
		}
		expect(addAnnotation(plan, AnnotationKind::Risk, hit, 0, "bad") == 0,
			   "risk radius must be positive");
		expect(addAnnotation(plan, AnnotationKind::Risk, hit, infinity, "bad")
				   == 0,
			   "risk radius must be finite");
		expect(
			addAnnotation(plan, static_cast<AnnotationKind>(9), hit, 1, "bad")
				== 0,
			"invalid annotation kinds are rejected");
		expect(addAnnotation(plan, AnnotationKind::Access,
							 { { infinity, 0, 0 }, { 0, 0, 1 }, 1 }, 0, "bad")
				   == 0,
			   "nonfinite placement points are rejected");
		expect(addAnnotation(plan, AnnotationKind::Access,
							 { { 0, 0, 0 }, { 0, 0, 0 }, 1 }, 0, "bad")
				   == 0,
			   "zero normals are rejected");
		expect(!renameAnnotation(plan, 999, "unknown"),
			   "unknown IDs cannot be renamed");
		expect(!resizeRisk(plan, access, 2, 10),
			   "access markers cannot be resized");
		expect(resizeRisk(plan, risk, 0.001f, 10),
			   "small risk radii are clamped");
		if (plan.annotations.size() > 1) {
			expect(close(plan.annotations[1].radius, 0.1f),
				   "radius has a one-percent lower bound");
		}
		expect(resizeRisk(plan, risk, 100, 10), "large risk radii are clamped");
		if (plan.annotations.size() > 1) {
			expect(close(plan.annotations[1].radius, 2.5f),
				   "radius has a twenty-five-percent upper bound");
		}
		const auto beforeInvalidResize = serializePlan(plan);
		for (float diagonal: { 0.0f, -1.0f, infinity }) {
			expect(!resizeRisk(plan, risk, 1, diagonal),
				   "invalid model extents reject resizing");
		}
		for (float radius: { 0.0f, -1.0f, infinity }) {
			expect(!resizeRisk(plan, risk, radius, 10),
				   "invalid requested radii reject resizing");
		}
		expect(serializePlan(plan) == beforeInvalidResize,
			   "failed resizing keeps the plan unchanged");
		expect(eraseAnnotation(plan, access), "deletion removes its target");
		expect(!eraseAnnotation(plan, access),
			   "deleted IDs are no longer present");
		if (plan.annotations.size() == 1) {
			expect(plan.annotations[0].id == risk,
				   "deletion preserves other stable IDs");
		}
		expect(addAnnotation(plan, AnnotationKind::Access, hit, 0, "New") == 3,
			   "deleted IDs are never reused");
	}

	void testPlanLimitsAndPersistence()
	{
		InterventionPlan plan;
		const SurfaceHit hit {
			{ std::nextafter(1.0f, 2.0f), 1e-30f, -1234567.25f }, { 0, 0, 1 }, 1
		};
		addAnnotation(plan, AnnotationKind::Access, hit, 0,
					  "Entrée \"à\" \\ cour");
		addAnnotation(plan, AnnotationKind::Risk, hit,
					  std::nextafter(0.1f, 1.0f), "Électricité ⚡");
		const auto loaded = parsePlan(serializePlan(plan));
		expect(loaded.nextId == 3 && loaded.annotations.size() == 2,
			   "persistent plans retain ID state");
		if (loaded.annotations.size() == 2) {
			expect(loaded.annotations[0].point == hit.point
					   && loaded.annotations[0].name == "Entrée \"à\" \\ cour"
					   && loaded.annotations[1].radius
						   == std::nextafter(0.1f, 1.0f),
				   "round trips preserve float precision and quoted Unicode "
				   "labels");
		}
		for (int index = 2; index < 128; ++index) {
			expect(addAnnotation(plan, AnnotationKind::Access, hit, 0, "Access")
					   != 0,
				   "the supported record capacity is usable");
		}
		const auto full = serializePlan(plan);
		expect(addAnnotation(plan, AnnotationKind::Access, hit, 0, "Excess")
					   == 0
				   && serializePlan(plan) == full,
			   "a full plan cannot be changed by adding a record");
		expect(parsePlan(full).annotations.size() == 128,
			   "full plans can be restored");
		expect(
			parsePlan(serializePlan(InterventionPlan {})).annotations.empty(),
			"empty plans round trip");
		expectRejected("", "missing data is rejected");
		expectRejected("INTERVENTION_PLAN 3 1 0\n",
					   "unknown versions are rejected");
		expectRejected("INTERVENTION_PLAN 1 1 129\n",
					   "oversized record counts are rejected");
		expectRejected("INTERVENTION_PLAN 1 -1 0\n",
					   "negative next IDs are rejected");
		expectRejected("INTERVENTION_PLAN 1 0 0\n",
					   "zero next IDs are rejected");
		const std::string header = "INTERVENTION_PLAN 1 3 2\n";
		const std::string access = "1 0 0 0 0 0 0 1 0 \"Entry\"\n";
		expectRejected(header + access + access,
					   "duplicate annotation IDs are rejected");
		expectRejected("INTERVENTION_PLAN 1 1 1\n" + access,
					   "next IDs cannot collide with records");
		const std::string one = "INTERVENTION_PLAN 1 2 1\n";
		for (const std::string record:
			 { "0 0 0 0 0 0 0 1 0 \"Entry\"\n", "1 9 0 0 0 0 0 1 0 \"Entry\"\n",
			   "1 0 nan 0 0 0 0 1 0 \"Entry\"\n",
			   "1 0 0 0 0 0 0 0 0 \"Entry\"\n", "1 0 0 0 0 0 0 2 0 \"Entry\"\n",
			   "1 0 0 0 0 0 0 1 2 \"Entry\"\n",
			   "1 1 0 0 0 0 0 1 -2 \"Entry\"\n",
			   "1 1 0 0 0 0 0 1 inf \"Entry\"\n", "1 0 0 0 0 0 0 1 0 Entry\n",
			   "1 0 0 0 0 0 0 1 0 \"\"\n", "1 0 0 0 0 0 0 1 0 \"bad\nname\"\n",
			   "1 0 0 0 0 0 0 1 0 \"unfinished\n" }) {
			expectRejected(one + record,
						   "malformed or invalid records are rejected");
		}
		expectRejected(one + access + "garbage",
					   "trailing garbage is rejected");
		expectRejected(one + access.substr(0, access.size() / 2),
					   "truncated plans are rejected");
		expectRejected(std::string(128 * 1024, 'x'),
					   "oversized payloads are rejected");
		expectRejected(one + "1 0 0 0 0 0 0 1 0 \"" + std::string(121, 'x')
						   + "\"\n",
					   "persisted labels have the same size limit");
	}

	void testExtremeValues()
	{
		InterventionPlan plan;
		const SurfaceHit hit { { std::numeric_limits<float>::max(),
								 std::numeric_limits<float>::denorm_min(),
								 -std::numeric_limits<float>::max() },
							   { 0, std::numeric_limits<float>::max(), 0 },
							   0 };
		expect(addAnnotation(plan, AnnotationKind::Risk, hit,
							 std::numeric_limits<float>::denorm_min(),
							 std::string(120, 'x'))
				   == 1,
			   "finite extreme values and a 120-byte label are accepted");
		try {
			const auto loaded = parsePlan(serializePlan(plan));
			expect(loaded.annotations.size() == 1
					   && loaded.annotations[0].point == hit.point
					   && loaded.annotations[0].radius
						   == std::numeric_limits<float>::denorm_min(),
				   "largest and smallest finite float coordinates round trip "
				   "exactly");
		} catch (const std::invalid_argument &) {
			expect(false, "serialized finite extremes must remain parseable");
		}
		const float minimum = std::numeric_limits<float>::denorm_min();
		expect(resizeRisk(plan, 1, 1, minimum * 6),
			   "small finite extents can be resized when a bound is "
			   "representable");
		expect(double(plan.annotations[0].radius) <= double(minimum * 6) * 0.25,
			   "float rounding cannot move the radius above its upper bound");
		expect(resizeRisk(plan, 1, minimum, minimum * 101),
			   "small finite lower bounds are supported");
		expect(double(plan.annotations[0].radius)
				   >= double(minimum * 101) * 0.01,
			   "float rounding cannot move the radius below its lower bound");
		const auto before = serializePlan(plan);
		for (const std::string &name:
			 { std::string("\xc2\xa0"), std::string("\xc2\x85"),
			   std::string("\xed\xa0\x80"), std::string("\xc0\xaf") }) {
			expect(!renameAnnotation(plan, 1, name),
				   "blank, control and malformed Unicode labels are rejected");
		}
		expect(serializePlan(plan) == before,
			   "invalid Unicode edits leave data unchanged");
		plan.nextId = std::numeric_limits<std::uint64_t>::max();
		expect(addAnnotation(plan, AnnotationKind::Access, hit, 0, "Exhausted")
					   == 0
				   && plan.nextId == std::numeric_limits<std::uint64_t>::max(),
			   "ID exhaustion never wraps into duplicate or zero IDs");
		expectRejected("INTERVENTION_PLAN 1 18446744073709551616 0\n",
					   "overflowing IDs are rejected");
		expectRejected("INTERVENTION_PLAN 1 2 1\n1 0 1e100 0 0 0 0 1 0 \"A\"\n",
					   "overflowing coordinates are rejected");
		plan.annotations[0].normal = { 0, 0, 0 };
		bool rejected			   = false;
		try {
			(void)serializePlan(plan);
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		expect(rejected,
			   "serialization rejects invalid externally modified plans");
	}
}	 // namespace

int main()
{
	testPicking();
	testFingerprint();
	testPlanEditing();
	testPlanLimitsAndPersistence();
	testExtremeValues();
	if (failures != 0) {
		std::cerr << failures << " annotation expectation(s) failed\n";
		return EXIT_FAILURE;
	}
	std::cout << "all annotation expectations passed\n";
	return EXIT_SUCCESS;
}
