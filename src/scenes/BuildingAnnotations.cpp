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

#include "scenes/BuildingAnnotations.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>
#include <iostream>
#include <limits>
#include <stdexcept>

#include <guillaume/components/bound.hpp>
#include <guillaume/components/button.hpp>
#include <guillaume/components/text_field.hpp>
#include <guillaume/components/color.hpp>
#include <guillaume/components/ellipse.hpp>
#include <guillaume/components/ring.hpp>
#include <guillaume/components/transform.hpp>
#include <guillaume/ecs/entity_filler.hpp>
#include <guillaume/entities/button.hpp>
#include <guillaume/theme.hpp>
#include <guillaume/systems/hit_test.hpp>
#include <utility/graphic/ray.hpp>

#include "AppContext.hpp"
#include "building/PlanArchive.hpp"
#include "scenes/RouteVisuals.hpp"
#include "scenes/RouteCamera.hpp"

namespace app::scenes
{
	namespace entities	 = guillaume::entities;
	namespace components = guillaume::components;
	using guillaume::SchemeColorRole;

	namespace
	{
		using Ring =
			guillaume::ecs::EntityFiller<components::Transform,
										 components::Bound, components::Color,
										 components::Ring>;
		using Dot =
			guillaume::ecs::EntityFiller<components::Transform,
										 components::Bound, components::Color,
										 components::Ellipse>;

		utility::math::Vector3F vector(const building::Vec3 &value)
		{
			return utility::math::Vector3F({ value[0], value[1], value[2] });
		}

		building::Vec3 array(const utility::math::Vector3F &value)
		{
			return { value[0], value[1], value[2] };
		}

		utility::graphic::OrientationF
			surfaceOrientation(const utility::math::Vector3F &normal)
		{
			if (normal[2] < -0.99999f)
				return utility::graphic::OrientationF(1, 0, 0, 0);
			const float divisor = std::sqrt(2.0f * (1.0f + normal[2]));
			return utility::graphic::OrientationF(-normal[1] / divisor,
												  normal[0] / divisor, 0.0f,
												  divisor / 2.0f);
		}
	}	 // namespace

	BuildingAnnotations::BuildingAnnotations(
		guillaume::Scene &scene, guillaume::LocalStorage &storage,
		std::shared_ptr<entities::View> viewport)
		: _scene(scene)
		, _storage(storage)
		, _viewport(std::move(viewport))
	{
		entities::View::Builder builder(_scene.getComponentRegistry(),
										*_viewport);
		_markerOwner =
			builder.makeDefaultView(_viewport, utility::graphic::PoseF(), {});
		_markerOwner->setPadding(0.0f);
		_routeVisuals = std::make_unique<RouteVisuals>(_scene, _viewport);
	}

	BuildingAnnotations::~BuildingAnnotations() = default;

	std::shared_ptr<entities::View> BuildingAnnotations::buildPanel(
		const std::shared_ptr<entities::View> &parent,
		std::function<void()> openFiles)
	{
		_routeCamera = std::make_unique<RouteCamera>(
			_scene, parent, _plan,
			[this](const std::string &message) {
				_message = message;
				refresh();
			},
			[this] {
				_mode = Mode::Select;
				context().pointer.releases.clear();
				_message.clear();
				refresh();
			},
			[this](std::uint64_t id) {
				select(id);
			},
			[this](std::size_t index) {
				if (index < _plan.route.size()
					&& building::setRouteCompleted(
						_plan, index, !_plan.route[index].completed)) {
					_dirty = true;
					save();
				}
			});
		auto &registry = _scene.getComponentRegistry();
		entities::View::Builder builder(registry, *parent);
		auto panel = builder.makeColorView(
			parent, utility::graphic::PoseF(),
			guillaume::getActiveColor(SchemeColorRole::Surface), {});
		panel->setAxis(entities::View::Axis::Vertical)
			.setCrossAxisAlignment(entities::View::CrossAxisAlignment::Center)
			.setFixedWidth(300.0f)
			.setBorderRadius(16.0f)
			.setPadding(8.0f)
			.setSpacing(8.0f);
		entities::Text::Builder text(registry, *panel);
		auto title = text.makeText(
			panel, "Repères", guillaume::theme::TypeRole::TitleLarge,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));
		_hint = text.makeText(
			panel, "Choisis un outil de placement",
			guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant));
		_saveStatus = text.makeText(
			panel, "Plan local", guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant));
		auto row = [&]() {
			entities::View::Builder rowBuilder(registry, *panel);
			auto result = rowBuilder.makeDefaultView(
				panel, utility::graphic::PoseF(), {});
			result->setPadding(0.0f).setSpacing(6.0f);
			return result;
		};
		auto button = [&](const std::shared_ptr<entities::View> &owner,
						  const std::string &label,
						  std::function<void(void)> action) {
			entities::Button::Builder buttons(registry, *owner);
			return buttons.makeButton(owner, label, std::move(action),
									  entities::Button::Color::Tonal,
									  entities::Button::Shape::Round,
									  entities::Button::Size::Small, false);
		};
		auto heading = row();
		heading->setEntities(
			{ title, button(heading, "Fichiers", std::move(openFiles)) });
		auto tools = row();
		tools->setEntities({ button(tools, "Accès",
									[this] {
										setMode(Mode::Access);
									}),
							 button(tools, "Risque",
									[this] {
										setMode(Mode::Risk);
									}),
							 button(tools, "Annuler", [this] {
								 setMode(Mode::Select);
							 }) });
		auto selectionRow = row();
		entities::Text::Builder selectionText(registry, *selectionRow);
		_selection = selectionText.makeText(
			selectionRow, "0 / 0", guillaume::theme::TypeRole::BodyMedium,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));
		selectionRow->setEntities({ button(selectionRow, "Préc.",
										   [this] {
											   stepSelection(-1);
										   }),
									_selection,
									button(selectionRow, "Suiv.", [this] {
										stepSelection(1);
									}) });
		entities::TextField::Builder fields(registry, *panel);
		_name =
			fields.makeTextField(panel, entities::TextField::Variant::Outlined,
								 "Nom du repère", "", "", "", false, "");
		_name->setOnFocus([] {
			context().cameraInputEnabled = false;
		});
		_name->setOnBlur([] {
			context().cameraInputEnabled = true;
		});
		auto naming = row();
		naming->setEntities({ button(naming, "Appliquer le nom", [this] {
			rename();
		}) });
		auto sizing = row();
		entities::Text::Builder radiusText(registry, *sizing);
		_radius = radiusText.makeText(
			sizing, "Rayon : --", guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));
		sizing->setEntities({ button(sizing, "Rayon -",
									 [this] {
										 resize(0.8f);
									 }),
							  _radius, button(sizing, "Rayon +", [this] {
								  resize(1.25f);
							  }) });
		auto actions = row();
		actions->setEntities({ button(actions, "Supprimer",
									  [this] {
										  erase();
									  }),
							   button(actions, "Enregistrer", [this] {
								   save();
							   }) });
		_routeReadout = text.makeText(
			panel, "Tracé manuel : 0 point",
			guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant));
		auto tracing = row();
		_routeAction = button(tracing, "Suivre", [this] {
			if (_mode == Mode::Route)
				setMode(Mode::Select);
			else
				_routeCamera->start();
		});
		tracing->setEntities({ button(tracing, "Tracer",
									  [this] {
										  setMode(Mode::Route);
									  }),
							   button(tracing, "+ repère",
									  [this] {
										  addSelectedToRoute();
									  }),
							   _routeAction });
		auto routeActions = row();
		routeActions->setEntities(
			{ button(routeActions, "Retirer point",
					 [this] {
						 undoRoute();
					 }),
			  button(routeActions, "Effacer tracé", [this] {
				  clearRoute();
			  }) });
		panel->setSpacing(6.0f);
		panel->setEntities({ heading, tools, _hint, selectionRow, _name, naming,
							 sizing, actions, _saveStatus, _routeReadout,
							 tracing, routeActions });
		return panel;
	}

	bool BuildingAnnotations::prepareFileExchange(void)
	{
		if (!canSwitchModel())
			return false;
		try {
			const auto geometry =
				_key.substr(std::string("building.plan.v1.").size());
			const auto document = _readOnly
				? std::string {}
				: building::makePlanArchive(geometry, _plan);
			auto &exchange		= context().planExchange;
			exchange.geometry	= geometry;
			exchange.diagonal	= _diagonal;
			exchange.document	= document;
			exchange.pendingImport.clear();
			return true;
		} catch (const std::exception &error) {
			_message = error.what();
			refresh();
			return false;
		}
	}

	bool BuildingAnnotations::canSwitchModel(void)
	{
		if (!canChangeView())
			return false;
		if (!_dirty)
			return true;
		_message = "Enregistre le plan avant de changer";
		refresh();
		return false;
	}

	bool BuildingAnnotations::canChangeView(void)
	{
		if (!context().cameraTour.busy())
			return true;
		_message = "Quitte le suivi pour modifier la vue";
		refresh();
		return false;
	}

	bool BuildingAnnotations::setModel(const utility::graphic::Model &model)
	{
		if (!canSwitchModel())
			return false;
		std::vector<building::Triangle> triangles;
		const float limit = std::numeric_limits<float>::max();
		building::Vec3 minimum { limit, limit, limit },
			maximum { -limit, -limit, -limit };
		for (const auto &mesh: model.getMeshes()) {
			const auto &vertices = mesh->getVertices();
			const auto &indices	 = mesh->getIndices();
			// MeshRender centers on every vertex, including unused vertices.
			for (const auto &vertex: vertices) {
				const auto point = vertex.getPosition();
				for (std::size_t axis = 0; axis < 3; ++axis) {
					const float value = point[static_cast<int>(axis)];
					if (!std::isfinite(value))
						return false;
					minimum[axis] = std::min(minimum[axis], value);
					maximum[axis] = std::max(maximum[axis], value);
				}
			}
			if (indices.size() % 3 != 0)
				return false;
			for (std::size_t index = 0; index + 2 < indices.size();
				 index += 3) {
				if (indices[index] >= vertices.size()
					|| indices[index + 1] >= vertices.size()
					|| indices[index + 2] >= vertices.size())
					return false;
				const auto a = vertices[indices[index]].getPosition();
				const auto b = vertices[indices[index + 1]].getPosition();
				const auto c = vertices[indices[index + 2]].getPosition();
				triangles.push_back({ { a[0], a[1], a[2] },
									  { b[0], b[1], b[2] },
									  { c[0], c[1], c[2] } });
			}
		}
		const auto fingerprint = building::modelFingerprint(triangles);
		if (fingerprint.empty())
			return false;
		const float diagonal =
			std::hypot(maximum[0] - minimum[0], maximum[1] - minimum[1],
					   maximum[2] - minimum[2]);
		if (!std::isfinite(diagonal) || diagonal <= 0.0f)
			return false;
		_triangles = std::move(triangles);
		_diagonal  = diagonal;
		for (std::size_t axis = 0; axis < 3; ++axis)
			_localCenter[axis] = minimum[axis] / 2.0f + maximum[axis] / 2.0f;
		_key	  = "building.plan.v1." + fingerprint;
		_plan	  = {};
		_readOnly = false;
		_dirty	  = false;
		_mode	  = Mode::Select;
		_message.clear();
		try {
			if (const auto saved = _storage.getItem(_key)) {
				_plan = building::parsePlan(*saved);
				for (const auto &annotation: _plan.annotations) {
					if (annotation.kind == building::AnnotationKind::Risk
						&& (annotation.radius < _diagonal * 0.01f
							|| annotation.radius > _diagonal * 0.25f)) {
						throw std::invalid_argument(
							"Risk radius does not match model bounds");
					}
				}
			}
		} catch (const std::exception &error) {
			_plan	  = {};
			_readOnly = true;
			_message  = "Plan illisible : édition désactivée";
			std::cerr << "[building] cannot read intervention plan: "
					  << error.what() << '\n';
		}
		auto &exchange = context().planExchange;
		if (!exchange.pendingImport.empty()) {
			try {
				auto imported = building::parsePlanArchive(
					exchange.pendingImport,
					_key.substr(std::string("building.plan.v1.").size()),
					_diagonal);
				_plan	  = std::move(imported);
				_readOnly = false;
				_dirty	  = true;
				save();
				if (!_dirty)
					_message = "Plan importé et enregistré";
			} catch (const std::exception &error) {
				_message = error.what();
			}
			exchange.pendingImport.clear();
		}
		_selected =
			_plan.annotations.empty() ? 0 : _plan.annotations.front().id;
		_name->setText(selected() ? selected()->name : "");
		rebuildMarkers();
		_routeVisuals->rebuild(_plan);
		refresh();
		return true;
	}

	building::Annotation *BuildingAnnotations::selected(void)
	{
		const auto found =
			std::find_if(_plan.annotations.begin(), _plan.annotations.end(),
						 [this](const auto &annotation) {
							 return annotation.id == _selected;
						 });
		return found == _plan.annotations.end() ? nullptr : &*found;
	}

	void BuildingAnnotations::setMode(Mode mode)
	{
		if (!canChangeView())
			return;
		if (_readOnly && mode != Mode::Select)
			return;
		_mode = mode;
		_message.clear();
		refresh();
	}

	void BuildingAnnotations::select(std::uint64_t id)
	{
		_selected = id;
		_name->setText(selected() ? selected()->name : "");
		_message.clear();
		refresh();
	}

	void BuildingAnnotations::stepSelection(int step)
	{
		if (_plan.annotations.empty())
			return;
		std::size_t index = 0;
		for (; index < _plan.annotations.size(); ++index)
			if (_plan.annotations[index].id == _selected)
				break;
		const auto count = static_cast<int>(_plan.annotations.size());
		const auto next =
			(static_cast<int>(index % _plan.annotations.size()) + count + step)
			% count;
		select(_plan.annotations[static_cast<std::size_t>(next)].id);
	}

	void BuildingAnnotations::rename(void)
	{
		if (!canChangeView())
			return;
		if (_readOnly)
			return;
		if (!building::renameAnnotation(_plan, _selected, _name->getText())) {
			_message = "Choisis un repère et un nom valide";
			refresh();
			return;
		}
		_dirty = true;
		save();
	}

	void BuildingAnnotations::resize(float factor)
	{
		if (!canChangeView())
			return;
		if (_readOnly)
			return;
		const auto annotation = selected();
		if (!annotation
			|| !building::resizeRisk(_plan, _selected,
									 annotation->radius * factor, _diagonal)) {
			_message = "Sélectionne une zone à risque";
			refresh();
			return;
		}
		_dirty = true;
		save();
	}

	void BuildingAnnotations::erase(void)
	{
		if (!canChangeView())
			return;
		const auto routeSize = _plan.route.size();
		if (_readOnly || !building::eraseAnnotation(_plan, _selected))
			return;
		_selected =
			_plan.annotations.empty() ? 0 : _plan.annotations.front().id;
		_name->setText(selected() ? selected()->name : "");
		rebuildMarkers();
		_routeVisuals->rebuild(_plan);
		_dirty = true;
		save();
		if (!_dirty && routeSize && _plan.route.empty()) {
			_message = "Repère supprimé : parcours effacé";
			refresh();
		}
	}

	void BuildingAnnotations::routeChanged(void)
	{
		_routeVisuals->rebuild(_plan);
		_dirty = true;
		save();
	}

	void BuildingAnnotations::addSelectedToRoute(void)
	{
		if (!canChangeView())
			return;
		if (_readOnly)
			return;
		if (!building::appendRouteAnnotation(_plan, _selected)) {
			_message = _plan.route.empty()
				? "Sélectionne un accès de départ"
				: "Repère déjà ajouté ou limite atteinte";
			refresh();
			return;
		}
		_mode = Mode::Route;
		routeChanged();
	}

	void BuildingAnnotations::undoRoute(void)
	{
		if (!canChangeView())
			return;
		if (!_readOnly && building::undoRoute(_plan))
			routeChanged();
	}

	void BuildingAnnotations::clearRoute(void)
	{
		if (!canChangeView())
			return;
		if (_readOnly || !building::clearRoute(_plan))
			return;
		_mode = Mode::Select;
		routeChanged();
	}

	void BuildingAnnotations::save(void)
	{
		if (_readOnly || _key.empty())
			return;
		try {
			const auto data = building::serializePlan(_plan);
			_storage.setItem(_key, data);
			if (_storage.getItem(_key) != std::optional<std::string>(data)) {
				throw std::runtime_error("Plan write could not be verified");
			}
			_dirty = false;
			_message.clear();
		} catch (const std::exception &error) {
			_dirty	 = true;
			_message = "Sauvegarde impossible : réessaie";
			std::cerr << "[building] cannot save intervention plan: "
					  << error.what() << '\n';
		}
		refresh();
	}

	void BuildingAnnotations::refresh(void)
	{
		if (!_hint)
			return;
		_routeAction->setLabelContent(_mode == Mode::Route ? "Terminer"
														   : "Suivre");
		const bool busy = context().cameraTour.busy();
		if (_name->isDisabled() != busy)
			_name->setDisabled(busy);
		_hint->setContent(
			!_message.empty()			? _message
				: _mode == Mode::Access ? "Clique pour placer un accès"
				: _mode == Mode::Risk	? "Clique pour placer une zone"
				: _mode == Mode::Route
				? (_plan.route.empty() ? "Clique un accès pour démarrer"
									   : "Clique un repère ou une surface")
				: "Clique un repère pour le choisir");
		_routeReadout->setContent(
			"Tracé manuel : " + std::to_string(_plan.route.size())
			+ (_plan.route.size() > 1 ? " points" : " point")
			+ (_mode == Mode::Route ? " · en cours" : ""));
		std::size_t index = 0;
		for (; index < _plan.annotations.size(); ++index)
			if (_plan.annotations[index].id == _selected)
				break;
		_selection->setContent(
			std::to_string(index < _plan.annotations.size() ? index + 1 : 0)
			+ " / " + std::to_string(_plan.annotations.size()));
		const auto annotation = selected();
		_radius->setContent(
			annotation && annotation->kind == building::AnnotationKind::Risk
				? std::to_string(static_cast<int>(
					  std::round(annotation->radius / _diagonal * 100.0f)))
					+ " %"
				: "--");
		_saveStatus->setContent(_readOnly	 ? "Plan enregistré illisible"
									: _dirty ? "Non enregistré"
									: !_storage.isPersistent()
									? "Conservé pour cette session"
									: "Plan enregistré localement");
	}

	void BuildingAnnotations::rebuildMarkers(void)
	{
		_markerOwner->clearEntities();
		_visuals.clear();
		auto &registry = _scene.getComponentRegistry();
		for (const auto &annotation: _plan.annotations) {
			auto ring = std::make_shared<Ring>(registry);
			auto dot  = std::make_shared<Dot>(registry);
			ring->setParent(_markerOwner);
			dot->setParent(_markerOwner);
			_markerOwner->addEntity(ring);
			_markerOwner->addEntity(dot);
			entities::Text::Builder text(registry, *_markerOwner);
			auto label = text.makeText(
				_markerOwner, std::to_string(annotation.id),
				guillaume::theme::TypeRole::LabelSmall,
				guillaume::getActiveColor(SchemeColorRole::OnSurface));
			_visuals.push_back({ annotation.id, ring, dot, label });
		}
	}

	void BuildingAnnotations::pick(const building::Ray &worldRay,
								   const utility::graphic::PoseF &worldModel,
								   float scale)
	{
		const auto &registry = _scene.getComponentRegistry();
		try {
			const utility::graphic::RayF pointer(vector(worldRay.origin),
												 vector(worldRay.direction));
			// The model can leave its original viewport. Give interactive UI
			// precedence, then intersect the actual transformed geometry.
			for (const auto &entity: _scene.getEntitiesBreadthFirst()) {
				const auto id = entity->getIdentifier();
				if ((!registry.hasComponent<components::Button>(id)
					 && !registry.hasComponent<components::TextField>(id))
					|| !registry.hasComponent<components::Bound>(id)
					|| !registry.hasComponent<components::Transform>(id))
					continue;
				if (guillaume::systems::hitTest(
						pointer,
						registry.getComponent<components::Transform>(id)
							.getPose(),
						registry.getComponent<components::Bound>(id),
						guillaume::systems::hitMargin(registry, id)))
					return;
			}
		} catch (const std::invalid_argument &) {
			return;
		}
		const auto inverse = worldModel.getOrientation().inversed();
		const auto relative =
			vector(worldRay.origin) - worldModel.getPosition();
		const auto localOrigin =
			inverse.rotateVector(relative) / scale + vector(_localCenter);
		const auto localDirection =
			inverse.rotateVector(vector(worldRay.direction));
		const auto hit = building::intersectTriangles(
			{ array(localOrigin), array(localDirection) }, _triangles);
		if (!hit) {
			if (_mode != Mode::Select)
				_message = "Vise une surface du bâtiment";
			refresh();
			return;
		}
		if ((_mode == Mode::Access || _mode == Mode::Risk) && !_readOnly) {
			const auto kind = _mode == Mode::Access
				? building::AnnotationKind::Access
				: building::AnnotationKind::Risk;
			const auto id	= building::addAnnotation(
				  _plan, kind, *hit,
				  kind == building::AnnotationKind::Risk ? _diagonal * 0.06f
														 : 0.0f,
				  std::string(kind == building::AnnotationKind::Risk ? "Risque "
																	 : "Accès ")
					  + std::to_string(_plan.nextId));
			if (!id) {
				_message = "Impossible d'ajouter un repère";
				refresh();
				return;
			}
			_mode = Mode::Select;
			select(id);
			rebuildMarkers();
			_dirty = true;
			save();
			return;
		}
		std::uint64_t choice = 0;
		float best			 = std::numeric_limits<float>::max();
		for (const auto &annotation: _plan.annotations) {
			const auto delta = vector(hit->point) - vector(annotation.point);
			const float planeDistance =
				std::abs(delta[0] * annotation.normal[0]
						 + delta[1] * annotation.normal[1]
						 + delta[2] * annotation.normal[2]);
			const float radius =
				annotation.kind == building::AnnotationKind::Risk
				? annotation.radius
				: _diagonal * 0.035f;
			const float distance = std::hypot(delta[0], delta[1], delta[2]);
			if (planeDistance <= _diagonal * 0.01f && distance <= radius
				&& distance / radius < best) {
				choice = annotation.id;
				best   = distance / radius;
			}
		}
		if (_mode == Mode::Route && !_readOnly) {
			const bool added = choice
				? building::appendRouteAnnotation(_plan, choice)
				: building::appendRouteSurface(_plan, *hit);
			if (added) {
				if (choice)
					select(choice);
				routeChanged();
			} else {
				_message = _plan.route.empty()
					? "Clique un accès pour démarrer"
					: "Point déjà ajouté ou limite atteinte";
				refresh();
			}
		} else
			select(choice);
	}

	void BuildingAnnotations::present(
		const utility::graphic::PoseF &worldModel, float scale,
		const utility::graphic::OrientationF &pageOrientation)
	{
		if (_key.empty())
			return;
		auto releases = std::move(context().pointer.releases);
		context().pointer.releases.clear();
		for (const auto &ray: releases) {
			if (context().cameraTour.busy())
				_routeCamera->handlePointer(ray);
			else
				pick(ray, worldModel, scale);
		}
		if (_name->isDisabled() != context().cameraTour.busy())
			refresh();
		auto &registry = _scene.getComponentRegistry();
		for (const auto &visual: _visuals) {
			const auto found =
				std::find_if(_plan.annotations.begin(), _plan.annotations.end(),
							 [&](const auto &annotation) {
								 return annotation.id == visual.id;
							 });
			if (found == _plan.annotations.end())
				continue;
			const auto &annotation = *found;
			const auto normal	   = worldModel.getOrientation().rotateVector(
				 vector(annotation.normal));
			const auto local =
				(vector(annotation.point) - vector(_localCenter)) * scale;
			const auto rotated =
				worldModel.getOrientation().rotateVector(local);
			const auto center =
				worldModel.getPosition() + rotated + normal * 0.7f;
			const auto orientation = surfaceOrientation(normal);
			const float radius =
				annotation.kind == building::AnnotationKind::Risk
				? annotation.radius * scale
				: 4.0f;
			// Surface colours convey annotation kind independently of UI theme.
			const auto color = annotation.kind == building::AnnotationKind::Risk
				? guillaume::getActiveColor(SchemeColorRole::Error)
				: utility::graphic::Color32Bit(24, 151, 90, 255);
			for (const auto &[entity, size]: { std::pair(visual.ring, radius),
											   std::pair(visual.dot, 2.2f) }) {
				registry
					.getComponent<components::Transform>(
						entity->getIdentifier())
					.setPose(utility::graphic::PoseF(
						utility::graphic::PositionF(
							center[0] - size, center[1] + size, center[2]),
						orientation));
				registry
					.getComponent<components::Bound>(entity->getIdentifier())
					.setWidth(size * 2.0f)
					.setHeight(size * 2.0f);
				registry
					.getComponent<components::Color>(entity->getIdentifier())
					.setColor(color);
			}
			registry
				.getComponent<components::Ring>(visual.ring->getIdentifier())
				.setThickness(annotation.id == _selected ? 2.0f : 1.0f);
			const auto labelPosition = center
				+ pageOrientation.getRight() * 5.0f
				+ pageOrientation.getUp() * 5.0f;
			registry
				.getComponent<components::Transform>(
					visual.label->getIdentifier())
				.setPose(utility::graphic::PoseF(
					utility::graphic::PositionF(labelPosition),
					pageOrientation));
		}
		_routeVisuals->present(_plan, worldModel, _localCenter, scale,
							   pageOrientation);
		_routeCamera->present(worldModel, _localCenter, scale, _diagonal,
							  pageOrientation);
	}
}	 // namespace app::scenes
