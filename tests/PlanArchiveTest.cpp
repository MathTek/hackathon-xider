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

#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include "building/PlanArchive.hpp"
using namespace app::building;
void require(bool ok, const char *message)
{
	if (!ok)
		throw std::runtime_error(message);
}
template<class F> void rejects(F action)
{
	bool rejected = false;
	try {
		action();
	} catch (const std::exception &) {
		rejected = true;
	}
	require(rejected, "invalid archive/file must be rejected");
}
int main()
{
	const auto root = std::filesystem::temp_directory_path()
		/ ("xider-plan-test-"
		   + std::to_string(
			   std::chrono::steady_clock::now().time_since_epoch().count()));
	try {
		const std::string geometry = "geometry-v1-0123456789abcdef";
		InterventionPlan plan;
		addAnnotation(plan, AnnotationKind::Access,
					  { { 0, 0, 0 }, { 0, 0, 1 }, 0 }, 0, "Entrée principale");
		addAnnotation(plan, AnnotationKind::Risk,
					  { { 2, 1, 0 }, { 0, 0, 1 }, 0 }, 0.1f, "Électricité");
		appendRouteAnnotation(plan, 1);
		appendRouteSurface(plan, { { 1, 0, 0 }, { 0, 0, 1 }, 0 });
		appendRouteAnnotation(plan, 2);
		InterventionPlan full;
		for (int index = 0; index < 128; ++index) {
			addAnnotation(full, AnnotationKind::Access,
						  { { 3.40282347e38f, -3.40282347e38f, 3.40282347e38f },
							{ 0, 0, 1 },
							0 },
						  0, std::string(120, '"'));
			appendRouteAnnotation(full, static_cast<std::uint64_t>(index + 1));
			setRouteInstruction(full, static_cast<std::size_t>(index),
								std::string(120, '\\'));
		}
		const auto fullDocument = makePlanArchive(geometry, full);
		require(fullDocument.size() > 64 * 1024,
				"worst escaped full-capacity plans must exercise the old "
				"reader limit");
		require(
			serializePlan(parsePlanArchive(fullDocument, geometry, 10))
				== serializePlan(full),
			"a full-capacity escaped plan must remain readable and portable");
		const auto document = makePlanArchive(geometry, plan);
		require(serializePlan(parsePlanArchive(document, geometry, 10))
					== serializePlan(plan),
				"a portable plan must preserve geometry anchors, UTF-8 labels "
				"and ordered route");
		rejects([&] {
			parsePlanArchive(document, "geometry-v1-fedcba9876543210", 10);
		});
		rejects([&] {
			parsePlanArchive(document, geometry, 100);
		});
		rejects([&] {
			parsePlanArchive(document, geometry, 0);
		});
		rejects([&] {
			parsePlanArchive(document + "garbage", geometry, 10);
		});
		rejects([&] {
			parsePlanArchive(document.substr(0, 20), geometry, 10);
		});
		rejects([&] {
			parsePlanArchive(std::string(maximumPlanArchiveBytes + 1, 'x'),
							 geometry, 10);
		});
		rejects([&] {
			makePlanArchive("../different-file", plan);
		});
		std::filesystem::create_directories(root);
		const auto file = root / "plan français.xiderplan";
		writePlanArchive(file, document);
		require(readPlanArchive(file) == document,
				"exported files must survive disk round trip");
		rejects([&] {
			writePlanArchive(file, "replacement");
		});
		require(readPlanArchive(file) == document,
				"refusing overwrite must keep existing bytes");
		rejects([&] {
			writePlanArchive(file, "replacement", true);
		});
		require(readPlanArchive(file) == document,
				"invalid replacement must keep existing bytes");
		plan.annotations[0].name = "Autre entrée";
		const auto changed		 = makePlanArchive(geometry, plan);
		writePlanArchive(file, changed, true);
		require(readPlanArchive(file) == changed,
				"explicit replacement must write the new plan");
		rejects([&] {
			readPlanArchive(root);
		});
		rejects([&] {
			readPlanArchive(root / "missing");
		});
		{
			std::ofstream large(root / "large", std::ios::binary);
			large << std::string(maximumPlanArchiveBytes + 1, 'x');
		}
		rejects([&] {
			readPlanArchive(root / "large");
		});
		require(
			std::distance(std::filesystem::directory_iterator(root),
						  std::filesystem::directory_iterator())
				== 2,
			"successful and refused exports must leave no staging directories");
		std::filesystem::remove_all(root);
		std::cout << "all portable plan checks passed\n";
	} catch (const std::exception &error) {
		std::filesystem::remove_all(root);
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
