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

#include "scenes/RouteVisuals.hpp"

#include <algorithm>
#include <cmath>
#include <guillaume/components/bound.hpp>
#include <guillaume/components/color.hpp>
#include <guillaume/components/ellipse.hpp>
#include <guillaume/components/line.hpp>
#include <guillaume/components/transform.hpp>
#include <guillaume/ecs/entity_filler.hpp>
#include <guillaume/systems/line_render.hpp>

namespace app::scenes
{
	namespace
	{
		namespace components = guillaume::components;
		using Entity		 = guillaume::ecs::Entity;
		using Stroke =
			guillaume::ecs::EntityFiller<components::Transform,
										 components::Bound, components::Color,
										 components::Line>;
		using Dot =
			guillaume::ecs::EntityFiller<components::Transform,
										 components::Bound, components::Color,
										 components::Ellipse>;
		const utility::graphic::Color32Bit routeColor(20, 109, 200, 255);
		utility::math::Vector3F vector(const building::Vec3 &point)
		{
			return utility::math::Vector3F({ point[0], point[1], point[2] });
		}
		/** @brief Keep the stroke X axis along the leg and its width facing the
		 * page. */
		utility::graphic::OrientationF
			along(const utility::math::Vector3F &direction,
				  const utility::graphic::OrientationF &pageOrientation)
		{
			// atan2 retains small offsets near -X, where 1 + direction.x
			// cancels.
			const float transverse = std::hypot(direction[1], direction[2]);
			const float half   = std::atan2(transverse, direction[0]) / 2.0f;
			const auto aligned = transverse > 0
				? utility::graphic::OrientationF(
					  0, -direction[2] / transverse * std::sin(half),
					  direction[1] / transverse * std::sin(half),
					  std::cos(half))
				: direction[0] < 0 ? utility::graphic::OrientationF(0, 0, 1, 0)
								   : utility::graphic::OrientationF();
			const auto facing  = -pageOrientation.getForward();
			auto perpendicular = [&](const auto &axis) {
				return utility::math::Vector3F(
					{ axis[1] * direction[2] - axis[2] * direction[1],
					  axis[2] * direction[0] - axis[0] * direction[2],
					  axis[0] * direction[1] - axis[1] * direction[0] });
			};
			auto desiredUp = perpendicular(facing);
			float magnitude =
				std::hypot(desiredUp[0], desiredUp[1], desiredUp[2]);
			if (magnitude < 0.00001f) {
				desiredUp = perpendicular(pageOrientation.getUp());
				magnitude =
					std::hypot(desiredUp[0], desiredUp[1], desiredUp[2]);
			}
			desiredUp		   = utility::math::Vector3F(desiredUp / magnitude);
			const auto up	   = aligned.getUp();
			const auto normal  = -aligned.getForward();
			const float cosine = up[0] * desiredUp[0] + up[1] * desiredUp[1]
				+ up[2] * desiredUp[2];
			const float sine = normal[0] * desiredUp[0]
				+ normal[1] * desiredUp[1] + normal[2] * desiredUp[2];
			const float roll = std::atan2(sine, cosine) / 2.0f;
			return utility::graphic::OrientationF(
				aligned
				* utility::graphic::OrientationF(std::sin(roll), 0, 0,
												 std::cos(roll)));
		}
		void stroke(guillaume::ecs::ComponentRegistry &registry,
					const std::shared_ptr<Entity> &entity,
					const utility::math::Vector3F &start,
					const utility::math::Vector3F &end,
					const utility::graphic::OrientationF &pageOrientation)
		{
			const auto delta   = end - start;
			const float length = std::hypot(delta[0], delta[1], delta[2]);
			auto &color		   = registry.getComponent<components::Color>(
				   entity->getIdentifier());
			if (length < 0.0001f) {
				color.setColor(utility::graphic::Color32Bit(0, 0, 0, 0));
				return;
			}
			color.setColor(routeColor);
			const auto orientation =
				along(utility::math::Vector3F(delta / length), pageOrientation);
			const auto center = (start + end) / 2.0f;
			// LineRender offsets the center along the line's local X axis and
			// adds StrokeLift along its normal.
			const auto lift = -orientation.getForward()
				* guillaume::systems::LineRender::StrokeLift;
			const auto origin =
				center - orientation.getRight() * (length / 2.0f) - lift;
			registry
				.getComponent<components::Transform>(entity->getIdentifier())
				.setPose(utility::graphic::PoseF(
					utility::graphic::PositionF(origin), orientation));
			registry.getComponent<components::Bound>(entity->getIdentifier())
				.setWidth(length)
				.setHeight(0);
			registry.getComponent<components::Line>(entity->getIdentifier())
				.setThickness(1.2f);
		}
	}	 // namespace
	RouteVisuals::RouteVisuals(
		guillaume::Scene &scene,
		const std::shared_ptr<guillaume::entities::View> &viewport)
		: _scene(scene)
	{
		guillaume::entities::View::Builder builder(scene.getComponentRegistry(),
												   *viewport);
		_owner =
			builder.makeDefaultView(viewport, utility::graphic::PoseF(), {});
		_owner->setPadding(0);
	}
	void RouteVisuals::rebuild(const building::InterventionPlan &plan)
	{
		_owner->clearEntities();
		_nodes.clear();
		_legs.clear();
		auto &registry = _scene.getComponentRegistry();
		for (std::size_t index = 0; index < plan.route.size(); ++index) {
			auto dot = std::make_shared<Dot>(registry);
			dot->setParent(_owner);
			_owner->addEntity(dot);
			guillaume::entities::Text::Builder text(registry, *_owner);
			auto label = text.makeText(_owner, "P" + std::to_string(index + 1),
									   guillaume::theme::TypeRole::LabelSmall,
									   routeColor);
			_nodes.push_back({ dot, label });
			if (index == 0)
				continue;
			std::array<std::shared_ptr<Entity>, 3> leg;
			for (auto &entity: leg) {
				entity = std::make_shared<Stroke>(registry);
				entity->setParent(_owner);
				_owner->addEntity(entity);
			}
			_legs.push_back(std::move(leg));
		}
	}
	void RouteVisuals::present(
		const building::InterventionPlan &plan,
		const utility::graphic::PoseF &worldModel,
		const building::Vec3 &localCenter, float scale,
		const utility::graphic::OrientationF &pageOrientation)
	{
		if (_nodes.size() != plan.route.size())
			rebuild(plan);
		auto &registry = _scene.getComponentRegistry();
		std::vector<utility::math::Vector3F> positions;
		positions.reserve(plan.route.size());
		for (std::size_t index = 0; index < plan.route.size(); ++index) {
			const auto anchor = building::resolveRoutePoint(plan, index);
			if (!anchor)
				return;
			const auto offset = worldModel.getOrientation().rotateVector(
				(vector(anchor->point) - vector(localCenter)) * scale);
			const auto normal = worldModel.getOrientation().rotateVector(
				vector(anchor->normal));
			const utility::math::Vector3F point(worldModel.getPosition()
												+ offset + normal * 1.1f);
			positions.push_back(point);
			const auto &node = _nodes[index];
			registry
				.getComponent<components::Transform>(node.dot->getIdentifier())
				.setPose(utility::graphic::PoseF(
					utility::graphic::PositionF(point[0] - 2, point[1] + 2,
												point[2]),
					pageOrientation));
			registry.getComponent<components::Bound>(node.dot->getIdentifier())
				.setWidth(4)
				.setHeight(4);
			registry.getComponent<components::Color>(node.dot->getIdentifier())
				.setColor(routeColor);
			const auto labelPoint = point - pageOrientation.getRight() * 8.0f
				+ pageOrientation.getUp() * 8.0f;
			registry
				.getComponent<components::Transform>(
					node.label->getIdentifier())
				.setPose(utility::graphic::PoseF(
					utility::graphic::PositionF(labelPoint), pageOrientation));
		}
		for (std::size_t index = 0; index < _legs.size(); ++index) {
			const auto &start = positions[index];
			const auto &end	  = positions[index + 1];
			stroke(registry, _legs[index][0], start, end, pageOrientation);
			const auto delta   = end - start;
			const float length = std::hypot(delta[0], delta[1], delta[2]);
			if (length < 0.0001f) {
				stroke(registry, _legs[index][1], start, start,
					   pageOrientation);
				stroke(registry, _legs[index][2], start, start,
					   pageOrientation);
				continue;
			}
			const utility::math::Vector3F direction(delta / length);
			const auto up	  = along(direction, pageOrientation).getUp();
			const float arrow = std::min(length * 0.2f, 4.0f);
			const utility::math::Vector3F tip(start + delta * 0.75f);
			stroke(registry, _legs[index][1],
				   utility::math::Vector3F(tip - direction * arrow
										   + up * arrow * 0.5f),
				   tip, pageOrientation);
			stroke(registry, _legs[index][2],
				   utility::math::Vector3F(tip - direction * arrow
										   - up * arrow * 0.5f),
				   tip, pageOrientation);
		}
	}
}	 // namespace app::scenes
