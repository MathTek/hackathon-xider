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

#include <iostream>
#include <limits>
#include <stdexcept>
#include "building/Annotations.hpp"

namespace
{
	using namespace app::building;
	void require(bool ok, const char *message)
	{
		if (!ok)
			throw std::runtime_error(message);
	}
	void rejected(const std::string &text)
	{
		bool threw = false;
		try {
			(void)parsePlan(text);
		} catch (const std::invalid_argument &) {
			threw = true;
		}
		require(threw,
				"invalid route data must be rejected as a complete plan");
	}
	InterventionPlan example()
	{
		InterventionPlan plan;
		addAnnotation(plan, AnnotationKind::Access,
					  { { 0, 0, 0 }, { 0, 0, 1 }, 1 }, 0, "Entrée");
		addAnnotation(plan, AnnotationKind::Risk,
					  { { 4, 0, 0 }, { 0, 0, 1 }, 1 }, 1, "Danger");
		return plan;
	}
	void editing()
	{
		auto plan			= example();
		const auto original = serializePlan(plan);
		require(!appendRouteAnnotation(plan, 2),
				"a risk cannot start an intervention route");
		require(!appendRouteSurface(plan, { { 1, 0, 0 }, { 0, 0, 1 }, 0 }),
				"a route cannot start at a free surface point");
		require(!appendRouteAnnotation(plan, 99)
					&& serializePlan(plan) == original,
				"invalid starts must leave all data unchanged");
		require(appendRouteAnnotation(plan, 1),
				"an access must start the route");
		require(!appendRouteAnnotation(plan, 1),
				"consecutive duplicate references must not be added");
		require(appendRouteSurface(plan, { { 2, 1, 0 }, { 0, 0, 8 }, 1 }),
				"a picked surface can add an intermediate step");
		require(appendRouteAnnotation(plan, 2),
				"the risk can be reached after an intermediate step");
		require(plan.route.size() == 3 && plan.route[0].annotationId == 1
					&& plan.route[2].annotationId == 2,
				"route order must follow the chosen intervention sequence");
		const auto middle = resolveRoutePoint(plan, 1);
		require(middle && middle->point == Vec3 { 2, 1, 0 }
					&& middle->normal == Vec3 { 0, 0, 1 },
				"surface waypoints keep normalized model-space anchors");
		require(resolveRoutePoint(plan, 2)->point == plan.annotations[1].point,
				"marker steps resolve by stable annotation ID");
		require(!resolveRoutePoint(plan, 99),
				"unknown route positions must not resolve");
		require(appendRouteAnnotation(plan, 1),
				"returning to the starting access is allowed");
		require(undoRoute(plan) && plan.route.size() == 3,
				"undo removes only the last step");
		require(renameAnnotation(plan, 1, "Porte sud"),
				"route references must not block renaming");
		require(clearRoute(plan) && plan.route.empty()
					&& plan.annotations.size() == 2,
				"clearing a route keeps its annotations");
		require(!undoRoute(plan) && !clearRoute(plan),
				"empty-route edits report no change");
		appendRouteAnnotation(plan, 1);
		appendRouteAnnotation(plan, 2);
		require(eraseAnnotation(plan, 2) && plan.route.empty()
					&& plan.annotations.size() == 1,
				"deleting a referenced step clears the route instead of "
				"creating a shortcut");
		appendRouteAnnotation(plan, 1);
		addAnnotation(plan, AnnotationKind::Risk,
					  { { 9, 0, 0 }, { 0, 0, 1 }, 0 }, 1, "Other");
		require(eraseAnnotation(plan, 3) && plan.route.size() == 1,
				"deleting an unrelated marker keeps the route");
	}
	void stepDetails()
	{
		InterventionPlan plan;
		addAnnotation(plan, AnnotationKind::Access,
					  { { 0, 0, 0 }, { 0, 0, 1 }, 0 }, 0, "Entrée");
		appendRouteAnnotation(plan, 1);
		appendRouteSurface(plan, { { 1, 0, 0 }, { 0, 0, 1 }, 0 });
		require(
			setRouteInstruction(plan, 0, "Vérifier l'accès puis \"avancer\""),
			"step instructions must accept valid UTF-8 and quoted text");
		require(setRouteCompleted(plan, 0, true),
				"step completion must be explicit and editable");
		const auto saved  = serializePlan(plan);
		const auto loaded = parsePlan(saved);
		require(loaded.route[0].instruction == plan.route[0].instruction
					&& loaded.route[0].completed && !loaded.route[1].completed,
				"step details must survive persistence independently");
		require(!setRouteInstruction(plan, 0, std::string(121, 'x'))
					&& !setRouteInstruction(plan, 9, "Other")
					&& !setRouteInstruction(plan, 0, "line\nnext")
					&& !setRouteCompleted(plan, 9, true),
				"invalid step edits must be rejected");
		require(serializePlan(plan) == saved,
				"invalid instructions must not mutate the plan");
		require(setRouteInstruction(plan, 0, "")
					&& setRouteCompleted(plan, 0, false),
				"instruction and completion can be cleared");
		const auto migrated = parsePlan("INTERVENTION_PLAN 2 2 1\n1 0 0 0 0 0 "
										"0 1 0 \"Entry\"\nROUTE 1\nA 1\n");
		require(migrated.route[0].instruction.empty()
					&& !migrated.route[0].completed,
				"older route plans must migrate without inventing instructions "
				"or completion");
	}
	void persistence()
	{
		const std::string legacy = "INTERVENTION_PLAN 1 3 2\n1 0 0 0 0 0 0 1 0 "
								   "\"Entry\"\n2 1 4 0 0 0 0 1 1 \"Risk\"\n";
		auto plan				 = parsePlan(legacy);
		require(
			plan.annotations.size() == 2 && plan.route.empty(),
			"version-1 plans must retain annotations and gain an empty route");
		appendRouteAnnotation(plan, 1);
		appendRouteSurface(plan, { { 2, 1, 0 }, { 0, 0, 1 }, 0 });
		appendRouteAnnotation(plan, 2);
		const auto serialized = serializePlan(plan);
		const auto restored	  = parsePlan(serialized);
		require(restored.route.size() == 3,
				"saved routes must survive a complete round trip");
		for (std::size_t i = 0; i < plan.route.size(); ++i) {
			require(resolveRoutePoint(plan, i)->point
						== resolveRoutePoint(restored, i)->point,
					"round trip must preserve resolved route anchors");
		}
		require(serialized.starts_with("INTERVENTION_PLAN 3 "),
				"new plans must use the step-aware version");
		require(serializePlan(restored) == serialized,
				"route serialization must be deterministic");
		for (const auto &tail:
			 { "ROUTE 1\nA 99\n", "ROUTE 1\nA 2\n", "ROUTE 1\nS 0 0 0 0 0 1\n",
			   "ROUTE 129\n", "ROUTE 2\nA 1\nA 1\n",
			   "ROUTE 2\nA 1\nS nan 0 0 0 0 1\n",
			   "ROUTE 2\nA 1\nS 0 0 0 0 0 0\n", "ROUTE 2\nA 1\n",
			   "ROUTE 1\nA 1\ngarbage" }) {
			auto header = legacy;
			header.replace(18, 1, "2");
			rejected(header + tail);
		}
		plan.route[0].annotationId = 999;
		bool threw				   = false;
		try {
			(void)serializePlan(plan);
		} catch (const std::invalid_argument &) {
			threw = true;
		}
		require(threw, "externally corrupted references must not be persisted");
	}
	void limits()
	{
		auto plan = example();
		appendRouteAnnotation(plan, 1);
		for (int i = 1; i < 128; ++i)
			require(appendRouteAnnotation(plan, i % 2 ? 2 : 1),
					"route capacity must be usable");
		const auto before = serializePlan(plan);
		require(!appendRouteAnnotation(plan, 1)
					&& serializePlan(plan) == before,
				"a full route must reject additional steps without mutation");
		require(parsePlan(before).route.size() == 128,
				"full routes must remain readable");
		undoRoute(plan);
		require(!appendRouteSurface(plan, { { 0, 0, 0 }, { 0, 0, 0 }, 0 }),
				"invalid surface normals are rejected");
		require(!appendRouteSurface(
					plan,
					{ { std::numeric_limits<float>::infinity(), 0, 0 },
					  { 0, 0, 1 },
					  0 }),
				"nonfinite waypoints are rejected");
	}
}	 // namespace
int main()
{
	try {
		editing();
		stepDetails();
		persistence();
		limits();
		std::cout << "all route checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
