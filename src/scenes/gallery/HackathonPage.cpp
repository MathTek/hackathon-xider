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

/**
 * @file
 * @brief Building overview and controls for the hackathon's first milestone.
 */

#include "scenes/gallery/GalleryPages.hpp"

#include <cmath>
#include <exception>
#include <iostream>
#include <numbers>
#include <string>

#include <guillaume/components/bound.hpp>
#include <guillaume/components/mesh.hpp>
#include <guillaume/components/transform.hpp>
#include <utility/graphic/model.hpp>
#include <utility/graphic/orientation.hpp>

#include "AppContext.hpp"
#include "scenes/BuildingAnnotations.hpp"
#include "scenes/InterventionPlanScene.hpp"

namespace app::scenes::gallery
{
	namespace entities = guillaume::entities;
	namespace theme	   = guillaume::theme;
	using guillaume::SchemeColorRole;

	HackathonPage::HackathonPage(
		std::shared_ptr<utility::RessourceProvider> resources,
		guillaume::LocalStorage &storage, guillaume::SessionStorage &session)
		: guillaume::Scene(std::move(resources), storage, session)
		, _storage(storage)
	{
	}

	HackathonPage::~HackathonPage()
	{
		if (_page)
			onExit();
	}

	void HackathonPage::onEnter(void)
	{
		auto &registry = getComponentRegistry();
		entities::View::Builder pageBuilder(registry, getEntityRegistry());
		_page =
			pageBuilder.makeDefaultView(nullptr, utility::graphic::PoseF(), {});
		_page->setAxis(entities::View::Axis::Horizontal)
			.setCrossAxisAlignment(entities::View::CrossAxisAlignment::Start)
			.setFixedWidth(760.0f)
			.setPadding(12.0f)
			.setSpacing(12.0f)
			.setBorderRadius(24.0f);
		entities::View::Builder viewerBuilder(registry, *_page);
		_viewer =
			viewerBuilder.makeDefaultView(_page, utility::graphic::PoseF(), {});
		_viewer->setAxis(entities::View::Axis::Vertical)
			.setCrossAxisAlignment(entities::View::CrossAxisAlignment::Center)
			.setFixedWidth(420.0f)
			.setPadding(0.0f)
			.setSpacing(6.0f);

		entities::View::Builder headerBuilder(registry, *_viewer);
		auto header = headerBuilder.makeDefaultView(
			_viewer, utility::graphic::PoseF(), {});
		header->setPadding(0).setSpacing(8);
		entities::Text::Builder textBuilder(registry, *_viewer);
		auto title = textBuilder.makeText(
			header, "Plan d'intervention", theme::TypeRole::HeadlineSmall,
			color(SchemeColorRole::InverseOnSurface));
		entities::Button::Builder arButtons(registry, *header);
		_arButton = arButtons.makeButton(
			header, "AR indisponible",
			[this] {
				if (_annotations->canChangeView())
					context().headsetMode.toggle();
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		header->setEntities({ title, _arButton });
		_arStatus = textBuilder.makeText(
			_viewer, context().headsetMode.status, theme::TypeRole::BodySmall,
			color(SchemeColorRole::InverseOnSurface));

		auto subtitle = textBuilder.makeText(
			_viewer, "Explorer le bâtiment en 3D", theme::TypeRole::BodyLarge,
			color(SchemeColorRole::InverseOnSurface));
		_status = textBuilder.makeText(
			_viewer, "Chargement de l'exemple...", theme::TypeRole::BodyMedium,
			color(SchemeColorRole::InverseOnSurface));
		_readout = textBuilder.makeText(
			_viewer, "Vue d'ensemble", theme::TypeRole::BodySmall,
			color(SchemeColorRole::InverseOnSurface));
		_positionReadout = textBuilder.makeText(
			_viewer, "Position X 0 Y 0 Z 0", theme::TypeRole::BodySmall,
			color(SchemeColorRole::InverseOnSurface));

		entities::View::Builder viewportBuilder(registry, *_viewer);
		_viewport = viewportBuilder.makeDefaultView(
			_viewer, utility::graphic::PoseF(), {});
		_viewport->setAxis(entities::View::Axis::Vertical)
			.setCrossAxisAlignment(entities::View::CrossAxisAlignment::Center)
			.setMainAxisAlignment(entities::View::MainAxisAlignment::Center)
			.setFixedWidth(380.0f)
			.setFixedHeight(220.0f)
			.setPadding(0.0f);
		entities::Mesh::Builder meshBuilder(registry, *_viewport);
		_model = meshBuilder.makeMesh(_viewport, "building/demo.obj",
									  "building/demo.png");
		// The model is registered in the viewport but placed manually: Layout
		// must not overwrite the depth compensation in presentBuilding().

		// These controls belong to the scene and never reach Python or evan.
		auto makeRow = [&]() {
			entities::View::Builder builder(registry, *_viewer);
			auto row =
				builder.makeDefaultView(_viewer, utility::graphic::PoseF(), {});
			row->setSpacing(8.0f).setPadding(0.0f);
			return row;
		};
		auto sourceRow = makeRow();
		entities::Button::Builder sourceButtons(registry, *sourceRow);
		auto example = sourceButtons.makeButton(
			sourceRow, "Exemple",
			[this]() {
				loadBuilding(BuildingSource::Example);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto scan = sourceButtons.makeButton(
			sourceRow, "Scan OBJ",
			[this]() {
				loadBuilding(BuildingSource::Scan);
			},
			entities::Button::Color::Filled, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto room = sourceButtons.makeButton(
			sourceRow, "Pièce scannée",
			[this] {
				loadBuilding(BuildingSource::Room);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto home = sourceButtons.makeButton(
			sourceRow, "Accueil",
			[this]() {
				if (_annotations->canSwitchModel())
					goToScene<HomeScene>();
			},
			entities::Button::Color::Outlined, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		sourceRow->setEntities({ example, room, scan, home });

		auto rotationRow = makeRow();
		entities::Button::Builder rotationButtons(registry, *rotationRow);
		auto left = rotationButtons.makeButton(
			rotationRow, "Gauche",
			[this]() {
				if (_annotations->canChangeView())
					_view.turn(-15.0f);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto right = rotationButtons.makeButton(
			rotationRow, "Droite",
			[this]() {
				if (_annotations->canChangeView())
					_view.turn(15.0f);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto up = rotationButtons.makeButton(
			rotationRow, "Haut",
			[this]() {
				if (_annotations->canChangeView())
					_view.tilt(15.0f);
			},
			entities::Button::Color::Outlined, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto down = rotationButtons.makeButton(
			rotationRow, "Bas",
			[this]() {
				if (_annotations->canChangeView())
					_view.tilt(-15.0f);
			},
			entities::Button::Color::Outlined, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		rotationRow->setEntities({ left, right, up, down });

		auto movementLabel = textBuilder.makeText(
			_viewer, "Déplacer la pièce", theme::TypeRole::BodyMedium,
			color(SchemeColorRole::InverseOnSurface));
		auto positionRow = makeRow();
		entities::Button::Builder positionButtons(registry, *positionRow);
		auto makeMoveButton = [&](const std::string &label, float x, float y,
								  float z) {
			return positionButtons.makeButton(
				positionRow, label,
				[this, x, y, z]() {
					if (_annotations->canChangeView())
						_view.moveBy(x, y, z);
				},
				entities::Button::Color::Tonal, entities::Button::Shape::Round,
				entities::Button::Size::Small, false);
		};
		auto xMinus = makeMoveButton("X -", -10.0f, 0.0f, 0.0f);
		auto xPlus	= makeMoveButton("X +", 10.0f, 0.0f, 0.0f);
		auto yMinus = makeMoveButton("Y -", 0.0f, -10.0f, 0.0f);
		auto yPlus	= makeMoveButton("Y +", 0.0f, 10.0f, 0.0f);
		positionRow->setEntities({ xMinus, xPlus, yMinus, yPlus });
		auto depthRow = makeRow();
		entities::Button::Builder depthButtons(registry, *depthRow);
		auto nearer = depthButtons.makeButton(
			depthRow, "Proche",
			[this]() {
				if (_annotations->canChangeView())
					_view.moveBy(0.0f, 0.0f, 10.0f);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto farther = depthButtons.makeButton(
			depthRow, "Loin",
			[this]() {
				if (_annotations->canChangeView())
					_view.moveBy(0.0f, 0.0f, -10.0f);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto recenter = depthButtons.makeButton(
			depthRow, "Centrer",
			[this]() {
				if (_annotations->canChangeView())
					_view.recenter();
			},
			entities::Button::Color::Outlined, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		depthRow->setEntities({ nearer, farther, recenter });

		auto zoomRow = makeRow();
		entities::Button::Builder zoomButtons(registry, *zoomRow);
		auto smaller = zoomButtons.makeButton(
			zoomRow, "Zoom -",
			[this]() {
				if (_annotations->canChangeView())
					_view.zoomBy(0.8f);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto larger = zoomButtons.makeButton(
			zoomRow, "Zoom +",
			[this]() {
				if (_annotations->canChangeView())
					_view.zoomBy(1.25f);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto reset = zoomButtons.makeButton(
			zoomRow, "Réinitialiser",
			[this]() {
				if (_annotations->canChangeView())
					_view = _initialView;
			},
			entities::Button::Color::Outlined, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		zoomRow->setEntities({ smaller, larger, reset });
		_viewer->setEntities({ header, subtitle, _arStatus, sourceRow, _status,
							   _viewport, _readout, _positionReadout,
							   rotationRow, movementLabel, positionRow,
							   depthRow, zoomRow });

		_annotations =
			std::make_unique<BuildingAnnotations>(*this, _storage, _viewport);
		auto tools = _annotations->buildPanel(_page, [this] {
			if (!_annotations->prepareFileExchange())
				return;
			context().planExchange.source = static_cast<int>(_source);
			context().planExchange.view	  = _view;
			goToScene<app::scenes::InterventionPlanScene>();
		});
		_page->setEntities({ _viewer, tools });
		context().pointer			 = {};
		context().pointer.enabled	 = true;
		context().cameraInputEnabled = true;

		// The scan is optional. A missing/broken scan must never leave a blank
		// view.
		auto &exchange		= context().planExchange;
		const bool restored = exchange.source && *exchange.source >= 0
			&& *exchange.source <= 2
			&& loadBuilding(static_cast<BuildingSource>(*exchange.source));
		if (restored && exchange.view)
			_view = *exchange.view;
		exchange.source.reset();
		exchange.view.reset();
		if (!restored && !loadBuilding(BuildingSource::Scan)
			&& !loadBuilding(BuildingSource::Room)) {
			if (loadBuilding(BuildingSource::Example)) {
				_status->setContent(
					"Exemple fictif - scan non ajouté ou invalide");
			}
		}
		context().presentScene = [this]() {
			presentBuilding();
		};
	}

	bool HackathonPage::loadBuilding(BuildingSource source)
	{
		if (_annotations && !_annotations->canSwitchModel())
			return false;
		const bool scan			   = source == BuildingSource::Scan;
		const bool room			   = source == BuildingSource::Room;
		const std::string meshPath = scan ? "building/scan.obj"
			: room						  ? "room/room-display.obj"
										  : "building/demo.obj";
		std::string texturePath	   = scan ? "building/scan-texture"
			   : room					  ? "room/room.png"
										  : "building/demo.png";
		try {
			auto resources = getRessourceProvider();
			auto loaded	   = resources->loadModel(meshPath);
			if (!loaded || loaded->getMeshes().empty()) {
				throw std::runtime_error("Missing or empty triangle mesh");
			}
			const auto size = loaded->computeBoundingSize();
			building::ViewState overview;
			// The supplied room display already contains its inspection
			// rotation.
			if (room) {
				overview.yawDegrees	  = 0;
				overview.pitchDegrees = 0;
			}
			// Validate before changing the current model or its dimensions.
			(void)overview.fitSize(size.getWidth(), size.getHeight(),
								   size.getDepth());
			if (!resources->loadImageMaterial(texturePath)) {
				texturePath.clear();
			}
			if (_annotations && !_annotations->setModel(*loaded)) {
				throw std::runtime_error(
					"Invalid model for surface annotations");
			}
			_width		 = size.getWidth();
			_height		 = size.getHeight();
			_depth		 = size.getDepth();
			_view		 = overview;
			_initialView = overview;
			_source		 = source;
			_model->setMeshPath(meshPath).setTexturePath(texturePath);
			_status->setContent(
				scan	   ? (texturePath.empty() ? "Scan chargé - sans texture"
												  : "Scan du bâtiment charge")
					: room ? "Pièce scannée - modèle complet"
						   : "Exemple fictif - ceci n'est pas votre bâtiment");
			std::cout << "[building] loaded " << meshPath << '\n';
			return true;
		} catch (const std::exception &error) {
			_status->setContent(
				scan	   ? "Scan indisponible - vue précédente conservée"
					: room ? "Pièce scannée indisponible"
						   : "Impossible de charger le modèle d'exemple");
			std::cerr << "[building] cannot load " << meshPath << ": "
					  << error.what() << '\n';
			return false;
		}
	}

	void HackathonPage::presentBuilding(void)
	{
		// guillaume places the page after onEnter(). Read that placed
		// orientation here so the controls work relative to the user on a
		// headset too.
		auto &registry = getComponentRegistry();
		const auto pagePose =
			registry
				.getComponent<guillaume::components::Transform>(
					_page->getIdentifier())
				.getPose();
		auto &transform =
			registry.getComponent<guillaume::components::Transform>(
				_model->getIdentifier());
		auto pose		= transform.getPose();
		const float yaw = _view.yawDegrees * std::numbers::pi_v<float> / 360.0f;
		const float pitch =
			_view.pitchDegrees * std::numbers::pi_v<float> / 360.0f;
		const utility::graphic::OrientationF turn(0.0f, std::sin(yaw), 0.0f,
												  std::cos(yaw));
		const utility::graphic::OrientationF tilt(std::sin(pitch), 0.0f, 0.0f,
												  std::cos(pitch));
		pose.setOrientation(utility::graphic::OrientationF(
			pagePose.getOrientation() * turn * tilt));
		_page->setPose(pagePose);
		_viewer->setPose(registry
							 .getComponent<guillaume::components::Transform>(
								 _viewer->getIdentifier())
							 .getPose());
		const auto viewportPose =
			registry
				.getComponent<guillaume::components::Transform>(
					_viewport->getIdentifier())
				.getPose();
		const auto forward	   = pose.getOrientation().getForward();
		const auto pageForward = pagePose.getOrientation().getForward();
		const auto offset	   = _view.meshOffset(
			 _width, _height, _depth, { forward[0], forward[1], forward[2] },
			 { pageForward[0], pageForward[1], pageForward[2] });
		const auto origin = viewportPose.getPosition();
		const auto right  = pagePose.getOrientation().getRight();
		const auto up	  = pagePose.getOrientation().getUp();
		pose.setPosition(utility::graphic::PositionF(
			origin[0] + 190.0f + offset[0] + right[0] * _view.offsetX
				+ up[0] * _view.offsetY - pageForward[0] * _view.offsetZ,
			origin[1] - 110.0f + offset[1] + right[1] * _view.offsetX
				+ up[1] * _view.offsetY - pageForward[1] * _view.offsetZ,
			origin[2] + offset[2] + right[2] * _view.offsetX
				+ up[2] * _view.offsetY - pageForward[2] * _view.offsetZ));
		transform.setPose(pose);
		_model->setFitSize(_view.fitSize(_width, _height, _depth));
		const float scale = registry
								.getComponent<guillaume::components::Mesh>(
									_model->getIdentifier())
								.scaleFor(_width, _height);
		registry
			.getComponent<guillaume::components::Bound>(_model->getIdentifier())
			.setWidth(_width * scale)
			.setHeight(_height * scale);
		// MeshRender centers the model with this page-space bound offset.
		const float depthOffset = _depth * scale / 2.0f + 1.0f;
		const auto position		= pose.getPosition();
		const utility::graphic::PositionF center(
			position[0] + _width * scale / 2.0f - forward[0] * depthOffset,
			position[1] - _height * scale / 2.0f - forward[1] * depthOffset,
			position[2] - forward[2] * depthOffset);
		_annotations->present(
			utility::graphic::PoseF(center, pose.getOrientation()), scale,
			pagePose.getOrientation());
		_readout->setContent(
			"Rotation " + std::to_string(static_cast<int>(_view.yawDegrees))
			+ " | Inclinaison "
			+ std::to_string(static_cast<int>(_view.pitchDegrees)) + " | Zoom "
			+ std::to_string(static_cast<int>(_view.zoom * 100.0f)) + "%");
		const auto &headset = context().headsetMode;
		_arButton->setLabelContent(!headset.available	   ? "AR indisponible"
									   : headset.requested ? "Annuler AR"
									   : headset.active	   ? "Désactiver AR"
														   : "Activer AR");
		_arStatus->setContent(headset.status);
		_positionReadout->setContent(
			"Position X " + std::to_string(static_cast<int>(_view.offsetX))
			+ " Y " + std::to_string(static_cast<int>(_view.offsetY)) + " Z "
			+ std::to_string(static_cast<int>(_view.offsetZ)));
	}

	void HackathonPage::onExit(void)
	{
		context().presentScene		 = nullptr;
		context().pointer			 = {};
		context().cameraInputEnabled = true;
		getEntityRegistry().clearEntities();
		_annotations.reset();
		_model.reset();
		_viewport.reset();
		_arButton.reset();
		_arStatus.reset();
		_status.reset();
		_readout.reset();
		_positionReadout.reset();
		_viewer.reset();
		_page.reset();
	}
}	 // namespace app::scenes::gallery
