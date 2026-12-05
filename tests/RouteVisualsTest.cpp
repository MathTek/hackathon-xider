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

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <guillaume/components/bound.hpp>
#include <guillaume/components/line.hpp>
#include <guillaume/systems/line_render.hpp>
#include <mocks/engine_mock.hpp>
#include <utility/system_io/default_system_io.hpp>
#include "scenes/RouteVisuals.hpp"
using namespace app::building;
void require(bool ok, const char *message)
{
	if (!ok)
		throw std::runtime_error(message);
}
void check(Vec3 end, utility::graphic::OrientationF rotation, float scale)
{
	utility::DefaultSystemIO io;
	auto resources = std::make_shared<utility::RessourceProvider>(io);
	guillaume::LocalStorage storage(":memory:");
	guillaume::SessionStorage session;
	guillaume::Scene scene(resources, storage, session);
	auto &registry = scene.getComponentRegistry();
	guillaume::entities::View::Builder builder(registry,
											   scene.getEntityRegistry());
	auto viewport =
		builder.makeDefaultView(nullptr, utility::graphic::PoseF(), {});
	app::scenes::RouteVisuals visuals(scene, viewport);
	InterventionPlan plan;
	addAnnotation(plan, AnnotationKind::Access, { { 0, 0, 0 }, { 0, 0, 1 }, 0 },
				  0, "Start");
	addAnnotation(plan, AnnotationKind::Risk, { end, { 0, 0, 1 }, 0 }, 1,
				  "Risk");
	appendRouteAnnotation(plan, 1);
	appendRouteAnnotation(plan, 2);
	visuals.rebuild(plan);
	const utility::graphic::PoseF pose(utility::graphic::PositionF(30, 20, 10),
									   rotation);
	visuals.present(plan, pose, { 0, 0, 0 }, scale,
					utility::graphic::OrientationF());
	guillaume::tests::EngineMock engine;
	guillaume::systems::LineRender renderer(engine);
	renderer.bindComponentRegistry(registry);
	int lines = 0;
	for (const auto &entity: scene.getEntitiesBreadthFirst()) {
		if (!registry.hasComponent<guillaume::components::Line>(
				entity->getIdentifier()))
			continue;
		renderer.update(entity->getIdentifier());
		const auto emitted	 = engine.lastCreated();
		const auto &vertices = emitted->getMeshes().front()->getVertices();
		require(vertices.size() == 4, "a solid route stroke must emit a quad");
		if (lines++ != 0)
			continue;
		const auto a = vertices[0].getPosition(), b = vertices[1].getPosition(),
				   c = vertices[2].getPosition(), d = vertices[3].getPosition();
		const auto actualStart = (a + d) / 2.0f, actualEnd = (b + c) / 2.0f;
		const auto normal =
			rotation.rotateVector(utility::math::Vector3F({ 0, 0, 1 }));
		const auto expectedStart = pose.getPosition() + normal * 1.1f;
		const auto expectedEnd	 = pose.getPosition()
			+ rotation.rotateVector(utility::math::Vector3F(
				{ end[0] * scale, end[1] * scale, end[2] * scale }))
			+ normal * 1.1f;
		require(std::hypot(actualStart[0] - expectedStart[0],
						   actualStart[1] - expectedStart[1],
						   actualStart[2] - expectedStart[2])
						< 0.002f
					&& std::hypot(actualEnd[0] - expectedEnd[0],
								  actualEnd[1] - expectedEnd[1],
								  actualEnd[2] - expectedEnd[2])
						< 0.002f,
				"emitted stroke endpoints must match rotated route anchors");
		const auto u = b - a, v = d - a;
		const float area = std::abs(u[0] * v[1] - u[1] * v[0]);
		require(area > 5.0f,
				"a visible 3D route must not collapse to an edge-on ribbon");
	}
	require(lines == 3,
			"each route leg must emit its stroke and two direction chevrons");
}
int main()
{
	try {
		check({ -0.5f, 0.5f, std::sqrt(0.5f) },
			  utility::graphic::OrientationF(), 60);
		check({ 1, 0.001f, 0.0005f },
			  utility::graphic::OrientationF(0, 1, 0, 0), 100);
		check({ 1, 0.5f, 0.25f },
			  utility::graphic::OrientationF(0, 0.38268343f, 0, 0.92387953f),
			  30);
		std::cout << "all emitted route geometry checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
