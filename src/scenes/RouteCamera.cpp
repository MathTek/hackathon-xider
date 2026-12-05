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

#include "scenes/RouteCamera.hpp"

#include <algorithm>
#include <cmath>
#include <guillaume/components/bound.hpp>
#include <guillaume/components/color.hpp>
#include <guillaume/components/transform.hpp>
#include <guillaume/theme.hpp>
#include "AppContext.hpp"

namespace app::scenes
{
	namespace
	{
		namespace components = guillaume::components;
		namespace entities	 = guillaume::entities;
		using guillaume::SchemeColorRole;
		utility::math::Vector3F vector(const building::Vec3 &v)
		{
			return utility::math::Vector3F({ v[0], v[1], v[2] });
		}
		building::Vec3 array(const utility::math::Vector3F &v)
		{
			return { v[0], v[1], v[2] };
		}
		utility::graphic::OrientationF
			orientation(const building::CameraPose &pose)
		{
			const auto &q = pose.orientation;
			return utility::graphic::OrientationF(q[0], q[1], q[2], q[3]);
		}
		std::string shortLabel(std::string name)
		{
			if (name.size() <= 16)
				return name;
			std::size_t end = 16;
			while (end > 0
				   && (static_cast<unsigned char>(name[end]) & 0xc0) == 0x80)
				--end;
			return name.substr(0, end) + "…";
		}
		std::array<std::string, 5> instructionLines(const std::string &value)
		{
			// Pinned utility lays out one baseline per Text; use distinct
			// entities instead of embedding newlines in the rendered content.
			std::array<std::string, 5> result;
			if (value.empty())
				return { "Aucune consigne", "", "", "", "" };
			std::size_t line = 0;
			int column		 = 0;
			for (unsigned char byte: value) {
				if ((byte & 0xc0) != 0x80) {
					if (column == 24) {
						++line;
						column = 0;
					}
					++column;
				}
				result.at(line) += static_cast<char>(byte);
			}
			return result;
		}

	}	 // namespace
	RouteCamera::RouteCamera(guillaume::Scene &scene,
							 const std::shared_ptr<entities::View> &parent,
							 const building::InterventionPlan &plan,
							 std::function<void(const std::string &)> feedback,
							 std::function<void()> onStart,
							 std::function<void(std::uint64_t)> onSelect,
							 std::function<void(std::size_t)> onComplete)
		: _scene(scene)
		, _plan(plan)
		, _feedback(std::move(feedback))
		, _onStart(std::move(onStart))
		, _onSelect(std::move(onSelect))
		, _onComplete(std::move(onComplete))
	{
		entities::View::Builder builder(scene.getComponentRegistry(), *parent);
		_owner = builder.makeDefaultView(parent, utility::graphic::PoseF(), {});
		_owner->setPadding(0);
	}
	RouteCamera::~RouteCamera()
	{
		context().cameraTour.cancel();
	}
	void RouteCamera::start()
	{
		auto &tour = context().cameraTour;
		if (!tour.supported()) {
			_feedback("Suivi caméra sur ordinateur");
			return;
		}
		if (_plan.route.empty()) {
			_feedback("Trace d'abord un parcours");
			return;
		}
		if (!tour.start(_plan.route.size())) {
			_feedback("Caméra indisponible ou déjà guidée");
			return;
		}
		_onStart();
	}
	void RouteCamera::buildHud()
	{
		auto &registry = _scene.getComponentRegistry();
		entities::View::Builder builder(registry, *_owner);
		_panel = builder.makeColorView(
			_owner, utility::graphic::PoseF(),
			guillaume::getActiveColor(SchemeColorRole::Surface), {});
		_panel->setFixedWidth(300)
			.setFixedHeight(building::cameraTourHudHeight)
			.setPadding(0)
			.setBorderRadius(12);
		entities::Text::Builder text(registry, *_owner);
		_title = text.makeText(
			_owner, "Étape", guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));
		for (auto &note: _notes)
			note = text.makeText(
				_owner, "", guillaume::theme::TypeRole::BodySmall,
				guillaume::getActiveColor(SchemeColorRole::OnSurface));
		const std::array<std::string, 4> labels { "Préc.", "Suiv.", "Valider",
												  "Quitter" };
		for (std::size_t index = 0; index < 4; ++index) {
			_tiles[index] = builder.makeColorView(
				_owner, utility::graphic::PoseF(),
				guillaume::getActiveColor(SchemeColorRole::Primary), {});
			_tiles[index]
				->setFixedWidth(66)
				.setFixedHeight(36)
				.setPadding(0)
				.setBorderRadius(18);
			_labels[index] = text.makeText(
				_owner, labels[index], guillaume::theme::TypeRole::BodySmall,
				guillaume::getActiveColor(SchemeColorRole::OnPrimary));
		}
	}
	void RouteCamera::clearHud()
	{
		_owner->clearEntities();
		_panel.reset();
		_title.reset();
		for (auto &note: _notes)
			note.reset();
		for (auto &tile: _tiles)
			tile.reset();
		for (auto &label: _labels)
			label.reset();
	}
	bool RouteCamera::handlePointer(const building::Ray &ray)
	{
		auto &tour = context().cameraTour;
		if (!tour.active() || !_panel)
			return false;
		for (const auto &value: { ray.origin, ray.direction })
			for (float component: value)
				if (!std::isfinite(component))
					return false;
		const auto inverse = orientation(_drawnFrame.pose).inversed();
		const auto origin  = inverse.rotateVector(
			 vector(ray.origin) - vector(_drawnFrame.pose.position));
		const auto direction = inverse.rotateVector(vector(ray.direction));
		if (std::abs(direction[2]) < 0.000001f)
			return false;
		const float t = (-_distance + 1 - origin[2]) / direction[2];
		if (!std::isfinite(t) || t < 0)
			return false;
		const float x = origin[0] + direction[0] * t,
					y = origin[1] + direction[1] * t;
		if (x < -150 || x > 150 || y > _top
			|| y < _top - building::cameraTourHudHeight)
			return false;
		if (y <= _top - building::cameraTourHudHeight + 44
			&& y >= _top - building::cameraTourHudHeight + 8) {
			for (int index = 0; index < 4; ++index) {
				const float center = static_cast<float>(index) * 74 - 111;
				if (std::abs(x - center) > 33)
					continue;
				if (index == 3)
					tour.stop();
				else if (index == 2)
					_onComplete(tour.step());
				else
					tour.move(index == 0 ? -1 : 1);
				break;
			}
		}
		return true;
	}
	void RouteCamera::present(
		const utility::graphic::PoseF &worldModel,
		const building::Vec3 &localCenter, float scale, float diagonal,
		const utility::graphic::OrientationF &pageOrientation)
	{
		auto &tour = context().cameraTour;
		if (!tour.active()) {
			if (_panel)
				clearHud();
			return;
		}
		if (tour.count() != _plan.route.size()
			|| tour.step() >= _plan.route.size()) {
			tour.cancel();
			_feedback("Parcours modifié : retour à la vue");
			if (_panel)
				clearHud();
			return;
		}
		if (tour.needsFocus()) {
			const auto anchor = building::resolveRoutePoint(_plan, tour.step());
			if (!anchor) {
				tour.cancel();
				return;
			}
			const utility::math::Vector3F point(
				worldModel.getPosition()
				+ worldModel.getOrientation().rotateVector(
					(vector(anchor->point) - vector(localCenter)) * scale));
			const auto normal = worldModel.getOrientation().rotateVector(
				vector(anchor->normal));
			const auto focus = building::focusCamera(
				array(point), array(normal), array(pageOrientation.getUp()),
				diagonal * scale, tour.frame());
			if (!focus || !tour.focus(*focus)) {
				tour.cancel();
				_feedback("Fenêtre trop étroite pour le suivi");
				return;
			}
			if (_plan.route[tour.step()].annotationId)
				_onSelect(_plan.route[tour.step()].annotationId);
		}
		if (!_panel)
			buildHud();
		_drawnFrame			= tour.frame();
		const auto distance = building::cameraHudDistance(
			_drawnFrame, 300, building::cameraTourHudHeight);
		if (!distance) {
			tour.cancel();
			clearHud();
			return;
		}
		_distance = *distance;
		_top	  = -_distance * std::tan(_drawnFrame.verticalFov / 2) * 0.9f
			+ building::cameraTourHudHeight;
		const auto cameraOrientation = orientation(_drawnFrame.pose);
		auto world					 = [&](float x, float y, float z) {
			  return utility::math::Vector3F(
				  vector(_drawnFrame.pose.position)
				  + cameraOrientation.rotateVector(
					  utility::math::Vector3F({ x, y, z })));
		};
		auto &registry = _scene.getComponentRegistry();
		auto rectangle = [&](const std::shared_ptr<entities::View> &entity,
							 float x, float y, float z, float width,
							 float height) {
			const auto center = world(x, y, z);
			// Match RectangleRender's global XY center while the whole HUD
			// rotates.
			entity->setPose(utility::graphic::PoseF(
				utility::graphic::PositionF(center[0] - width / 2,
											center[1] + height / 2, center[2]),
				cameraOrientation));
		};
		auto label = [&](const std::shared_ptr<entities::Text> &entity, float x,
						 float y, float z) {
			registry
				.getComponent<components::Transform>(entity->getIdentifier())
				.setPose(utility::graphic::PoseF(
					utility::graphic::PositionF(world(x, y, z)),
					cameraOrientation));
		};
		rectangle(_panel, 0, _top - building::cameraTourHudHeight / 2,
				  -_distance, 300, building::cameraTourHudHeight);
		std::string name	 = "Point intermédiaire";
		const auto reference = _plan.route[tour.step()].annotationId;
		if (reference)
			for (const auto &marker: _plan.annotations)
				if (marker.id == reference) {
					name = marker.name;
					break;
				}
		_title->setContent(
			"Étape " + std::to_string(tour.step() + 1) + "/"
			+ std::to_string(tour.count()) + " · " + shortLabel(name)
			+ (_plan.route[tour.step()].completed ? " · OK" : ""));
		label(_title, -140, _top - 7, -_distance + 2);
		const auto lines =
			instructionLines(_plan.route[tour.step()].instruction);
		for (std::size_t index = 0; index < _notes.size(); ++index) {
			_notes[index]->setContent(lines[index]);
			label(_notes[index], -140,
				  _top - 28 - 14 * static_cast<float>(index), -_distance + 2);
		}
		_labels[2]->setContent(_plan.route[tour.step()].completed ? "Réouvrir"
																  : "Valider");
		for (std::size_t index = 0; index < 4; ++index) {
			const float x = static_cast<float>(index) * 74 - 111;
			rectangle(_tiles[index], x,
					  _top - building::cameraTourHudHeight + 26, -_distance + 1,
					  66, 36);
			label(_labels[index], x - 24,
				  _top - building::cameraTourHudHeight + 34, -_distance + 2);
			const bool disabled = (index == 0 && tour.step() == 0)
				|| (index == 1 && tour.step() + 1 == tour.count());
			_tiles[index]->setColor(
				guillaume::getActiveColor(disabled ? SchemeColorRole::Surface
												   : SchemeColorRole::Primary));
			registry
				.getComponent<components::Color>(
					_labels[index]->getIdentifier())
				.setColor(guillaume::getActiveColor(
					disabled ? SchemeColorRole::OnSurfaceVariant
							 : SchemeColorRole::OnPrimary));
		}
	}
}	 // namespace app::scenes
