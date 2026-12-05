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

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

#include <guillaume/components/button.hpp>
#include <guillaume/components/bound.hpp>
#include <guillaume/entities/button.hpp>
#include <guillaume/components/focus.hpp>
#include <guillaume/components/mesh.hpp>
#include <guillaume/components/ring.hpp>
#include <guillaume/components/text.hpp>
#include <guillaume/components/transform.hpp>
#include <guillaume/entities/text_field.hpp>
#include <utility/system_io/default_system_io.hpp>

#include "AppContext.hpp"
#include "Frame.hpp"
#include "building/Annotations.hpp"
#include "building/PlanArchive.hpp"
#include "scenes/gallery/GalleryPages.hpp"

namespace
{
	using Page = app::scenes::gallery::HackathonPage;
	class FailingStorage: public guillaume::LocalStorage
	{
		public:
		FailingStorage()
			: guillaume::LocalStorage(":memory:")
		{
		}
		bool failWrites = false;
		void setItem(const std::string &key, const std::string &value) override
		{
			if (!failWrites)
				guillaume::LocalStorage::setItem(key, value);
		}
	};
	void require(bool condition, const char *message)
	{
		if (!condition)
			throw std::runtime_error(message);
	}

	void press(Page &page, const std::string &name)
	{
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			auto &registry = page.getComponentRegistry();
			if (!registry.hasComponent<guillaume::components::Button>(
					entity->getIdentifier()))
				continue;
			const auto &button =
				registry.getComponent<guillaume::components::Button>(
					entity->getIdentifier());
			if (button.getLabelContent() == name) {
				button.getOnClick()();
				app::presentStatus(app::context());
				return;
			}
		}
		throw std::runtime_error("Button not found: " + name);
	}

	std::vector<app::building::Triangle>
		triangles(const utility::graphic::Model &model)
	{
		std::vector<app::building::Triangle> result;
		for (const auto &mesh: model.getMeshes()) {
			const auto &vertices = mesh->getVertices();
			const auto &indices	 = mesh->getIndices();
			for (std::size_t index = 0; index + 2 < indices.size();
				 index += 3) {
				const auto a = vertices[indices[index]].getPosition();
				const auto b = vertices[indices[index + 1]].getPosition();
				const auto c = vertices[indices[index + 2]].getPosition();
				result.push_back({ { a[0], a[1], a[2] },
								   { b[0], b[1], b[2] },
								   { c[0], c[1], c[2] } });
			}
		}
		return result;
	}

	app::building::Ray clickBuilding(
		Page &page, const utility::graphic::ViewF &view,
		const std::shared_ptr<utility::RessourceProvider> &resources,
		app::building::Vec3 target = { -2.0f, 1.5f, 2.0f }, bool queue = true)
	{
		auto model		= resources->loadModel("building/demo.obj");
		const auto size = model->computeBoundingSize();
		app::building::Vec3 minimum { 1e30f, 1e30f, 1e30f },
			maximum { -1e30f, -1e30f, -1e30f };
		for (const auto &triangle: triangles(*model)) {
			for (const auto &point: { triangle.a, triangle.b, triangle.c }) {
				for (std::size_t axis = 0; axis < 3; ++axis) {
					const float value = point[static_cast<int>(axis)];
					minimum[axis]	  = std::min(minimum[axis], value);
					maximum[axis]	  = std::max(maximum[axis], value);
				}
			}
		}
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			auto &registry = page.getComponentRegistry();
			if (!registry.hasComponent<guillaume::components::Mesh>(
					entity->getIdentifier()))
				continue;
			const auto &component =
				registry.getComponent<guillaume::components::Mesh>(
					entity->getIdentifier());
			if (component.getMeshPath() != "building/demo.obj")
				continue;
			const auto pose =
				registry
					.getComponent<guillaume::components::Transform>(
						entity->getIdentifier())
					.getPose();
			const float scale =
				component.scaleFor(size.getWidth(), size.getHeight());
			const auto forward = pose.getOrientation().getForward();
			const utility::graphic::PositionF center(
				pose.getPosition()[0] + size.getWidth() * scale / 2.0f
					- forward[0] * (size.getDepth() * scale / 2.0f + 1.0f),
				pose.getPosition()[1] - size.getHeight() * scale / 2.0f
					- forward[1] * (size.getDepth() * scale / 2.0f + 1.0f),
				pose.getPosition()[2]
					- forward[2] * (size.getDepth() * scale / 2.0f + 1.0f));
			utility::math::Vector3F local(
				{ target[0] - (minimum[0] + maximum[0]) / 2.0f,
				  target[1] - (minimum[1] + maximum[1]) / 2.0f,
				  target[2] - (minimum[2] + maximum[2]) / 2.0f });
			const auto rotated =
				pose.getOrientation().rotateVector(local * scale);
			const auto origin = view.getPose().getPosition();
			const app::building::Ray ray { { origin[0], origin[1], origin[2] },
										   { center[0] + rotated[0] - origin[0],
											 center[1] + rotated[1] - origin[1],
											 center[2] + rotated[2]
												 - origin[2] } };
			if (queue) {
				app::context().pointer.releases.push_back(ray);
				app::presentStatus(app::context());
			}
			return ray;
		}
		throw std::runtime_error("Model entity missing");
	}

	void clickHud(Page &page, const std::string &name)
	{
		auto &camera	  = app::context().cameraTour;
		const auto &frame = camera.frame();
		const auto &q	  = frame.pose.orientation;
		const utility::graphic::OrientationF orientation(q[0], q[1], q[2],
														 q[3]);
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			auto &registry = page.getComponentRegistry();
			if (!registry.hasComponent<guillaume::components::Text>(
					entity->getIdentifier()))
				continue;
			if (registry
					.getComponent<guillaume::components::Text>(
						entity->getIdentifier())
					.getContent()
				!= name)
				continue;
			const auto pose =
				registry
					.getComponent<guillaume::components::Transform>(
						entity->getIdentifier())
					.getPose();
			const auto point = pose.getPosition()
				+ orientation.getRight() * 20.0f - orientation.getUp() * 6.0f;
			app::context().pointer.releases.push_back(
				{ frame.pose.position,
				  { point[0] - frame.pose.position[0],
					point[1] - frame.pose.position[1],
					point[2] - frame.pose.position[2] } });
			app::presentStatus(app::context());
			return;
		}
		throw std::runtime_error("HUD label not found: " + name);
	}

	void enter(Page &page, const utility::graphic::ViewF &view)
	{
		page.onEnter();
		press(page, "Exemple");
		page.placeEntitiesInFrontOfView(view);
		app::presentStatus(app::context());
	}
}	 // namespace

int main(void)
{
	try {
		utility::DefaultSystemIO io;
		auto resources = std::make_shared<utility::RessourceProvider>(io);
		guillaume::LocalStorage storage(":memory:");
		guillaume::SessionStorage session;
		utility::graphic::ViewF view;
		view.setPerspective(1.0f, 1.6f);
		view.setViewportSize(utility::math::Vector2F({ 1280.0f, 800.0f }));
		const auto key = "building.plan.v1."
			+ app::building::modelFingerprint(triangles(
				*resources->loadModel("building/demo.obj")));
		// The visible model remains pickable after moving beyond its original
		// panel.
		for (const auto &[control, count]:
			 std::vector<std::pair<std::string, int>> { { "X -", 25 },
														{ "Y +", 25 },
														{ "Loin", 30 },
														{ "Proche", 10 } }) {
			guillaume::LocalStorage movedStorage(":memory:");
			guillaume::SessionStorage movedSession;
			Page moved(resources, movedStorage, movedSession);
			enter(moved, view);
			for (int index = 0; index < count; ++index)
				press(moved, control);
			press(moved, "Accès");
			clickBuilding(moved, view, resources);
			require(movedStorage.getItem(key).has_value(),
					"translated surfaces must accept access placement");
			press(moved, "Risque");
			clickBuilding(moved, view, resources, { 1, 1.5f, 2 });
			auto translated =
				app::building::parsePlan(*movedStorage.getItem(key));
			require(translated.annotations.size() == 2,
					"translated surfaces must accept risk placement");
			press(moved, "Préc.");
			press(moved, "Tracer");
			press(moved, "+ repère");
			clickBuilding(moved, view, resources, { -0.5f, 2.7f, 2 });
			require(app::building::parsePlan(*movedStorage.getItem(key))
							.route.size()
						== 2,
					"translated surfaces must accept route waypoints");
			// Put a real UI button over the same surface ray: UI must win.
			press(moved, "Terminer");
			press(moved, "Accès");
			const auto before = *movedStorage.getItem(key);
			const auto ray =
				clickBuilding(moved, view, resources, { -2, 1.5f, 2 }, false);
			auto &registry = moved.getComponentRegistry();
			guillaume::entities::Button::Builder blockerBuilder(
				registry, moved.getEntityRegistry());
			auto blocker = blockerBuilder.makeButton(
				nullptr, "Overlay",
				[] {
				},
				guillaume::entities::Button::Color::Tonal,
				guillaume::entities::Button::Shape::Round,
				guillaume::entities::Button::Size::Small, false);
			registry
				.getComponent<guillaume::components::Transform>(
					blocker->getIdentifier())
				.setPose(utility::graphic::PoseF(
					utility::graphic::PositionF(
						ray.origin[0] + ray.direction[0] * 0.99f - 5,
						ray.origin[1] + ray.direction[1] * 0.99f + 43,
						ray.origin[2] + ray.direction[2] * 0.99f),
					utility::graphic::OrientationF()));
			registry
				.getComponent<guillaume::components::Bound>(
					blocker->getIdentifier())
				.setWidth(60)
				.setHeight(40);
			app::context().pointer.releases.push_back(ray);
			app::presentStatus(app::context());
			require(movedStorage.getItem(key) == before,
					"UI accessibility targets over a translated surface must "
					"not place markers");
			if (control == "X -") {
				press(moved, "Fichiers");
				auto &exchange = app::context().planExchange;
				require(!exchange.document.empty() && exchange.source == 0,
						"opening file actions must preserve the chosen model");
				auto imported = app::building::parsePlanArchive(
					exchange.document, exchange.geometry, exchange.diagonal);
				imported.annotations[0].name = "Entrée importée";
				exchange.pendingImport =
					app::building::makePlanArchive(exchange.geometry, imported);
				moved.onExit();
				moved.onEnter();
				moved.placeEntitiesInFrontOfView(view);
				app::presentStatus(app::context());
				require(app::building::parsePlan(*movedStorage.getItem(key))
								.annotations[0]
								.name
							== "Entrée importée",
						"returning must apply and persist the confirmed import "
						"to the matching model");
				const auto returned = clickBuilding(moved, view, resources,
													{ -2, 1.5f, 2 }, false);
				require(returned.direction == ray.direction,
						"returning from plan files must restore the displaced "
						"overview");
			}
			moved.onExit();
		}
		Page page(resources, storage, session);
		page.onEnter();
		bool roomSelected = false;
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			auto &registry = page.getComponentRegistry();
			if (registry.hasComponent<guillaume::components::Mesh>(
					entity->getIdentifier())
				&& registry
						.getComponent<guillaume::components::Mesh>(
							entity->getIdentifier())
						.getMeshPath()
					== "room/room-display.obj")
				roomSelected = true;
		}
		require(
			roomSelected,
			"the room scan integrated on main must remain the default model");
		page.onExit();
		enter(page, view);
		press(page, "Accès");
		clickBuilding(page, view, resources);
		require(storage.getItem(key).has_value(),
				"placing an access must save the plan");
		auto plan = app::building::parsePlan(*storage.getItem(key));
		require(plan.annotations.size() == 1
					&& plan.annotations[0].kind
						== app::building::AnnotationKind::Access,
				"one surface access was expected");
		press(page, "Risque");
		clickBuilding(page, view, resources, { 1.0f, 1.5f, 2.0f });
		plan = app::building::parsePlan(*storage.getItem(key));
		require(plan.annotations.size() == 2,
				"one risk must be added after one access");
		const float oldRadius = plan.annotations[1].radius;
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			if (const auto field =
					std::dynamic_pointer_cast<guillaume::entities::TextField>(
						entity))
				field->setText("Zone électrique");
		}
		press(page, "Appliquer le nom");
		press(page, "Rayon +");
		plan = app::building::parsePlan(*storage.getItem(key));
		require(plan.annotations[1].name == "Zone électrique"
					&& plan.annotations[1].radius > oldRadius,
				"risk editing must persist name and radius");
		press(page, "Tracer");
		press(page, "+ repère");
		require(app::building::parsePlan(*storage.getItem(key)).route.empty(),
				"the route tool must require an access as its first step");
		const auto beforeMiss = *storage.getItem(key);
		app::context().pointer.releases.push_back(
			{ { 0, 0, 0 }, { 10000, 10000, -1 } });
		app::presentStatus(app::context());
		require(storage.getItem(key) == beforeMiss,
				"a click outside the model viewport must not add a route step");
		clickBuilding(page, view, resources);
		clickBuilding(page, view, resources, { -0.5f, 2.7f, 2.0f });
		press(page, "Suiv.");
		press(page, "+ repère");
		press(page, "Terminer");
		plan = app::building::parsePlan(*storage.getItem(key));
		require(plan.route.size() == 3 && plan.route.front().annotationId == 1
					&& !plan.route[1].annotationId
					&& plan.route.back().annotationId == 2,
				"tracing must save access, surface waypoint and risk in the "
				"chosen order");
		press(page, "Retirer point");
		require(app::building::parsePlan(*storage.getItem(key)).route.size()
					== 2,
				"undo must remove only the last route step");
		press(page, "+ repère");
		press(page, "Terminer");
		plan = app::building::parsePlan(*storage.getItem(key));
		const std::string fullInstruction = "É" + std::string(118, 'W');
		require(app::building::setRouteInstruction(plan, 0, fullInstruction),
				"the full instruction must be valid");
		storage.setItem(key, app::building::serializePlan(plan));
		page.onExit();
		enter(page, view);
		// Camera following is transient: it must never change the saved plan.
		auto &camera = app::context().cameraTour;
		app::building::CameraFrame cameraFrame;
		const auto eye			  = view.getPose().getPosition();
		cameraFrame.pose.position = { eye[0], eye[1], eye[2] };
		camera.setSupported(true);
		camera.observe(cameraFrame);
		const auto beforeTour = *storage.getItem(key);
		press(page, "Suivre");
		require(
			camera.active() && camera.step() == 0 && !camera.needsFocus(),
			"following must request a camera focus for the first route point");
		for (int frame = 0; frame < 8; ++frame)
			(void)camera.advance(0.1);
		app::presentStatus(app::context());
		std::string drawnInstruction;
		std::size_t instructionLines = 0;
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			auto &registry = page.getComponentRegistry();
			if (!registry.hasComponent<guillaume::components::Text>(
					entity->getIdentifier()))
				continue;
			const auto &content =
				registry
					.getComponent<guillaume::components::Text>(
						entity->getIdentifier())
					.getContent();
			if (content.starts_with("ÉW") || content.starts_with("W")) {
				require(
					content.find('\n') == std::string::npos
						&& content.size() <= 25,
					"HUD instructions must use separate bounded render lines");
				drawnInstruction += content;
				++instructionLines;
			}
		}
		require(drawnInstruction == fullInstruction && instructionLines == 5,
				"the HUD must preserve the complete UTF-8 instruction across "
				"lines");
		require(camera.frame().pose.position != cameraFrame.pose.position,
				"following must move the camera toward the selected surface");
		clickHud(page, "Suiv.");
		require(camera.step() == 1,
				"the floating next control must select the next route step");
		clickHud(page, "Préc.");
		require(
			camera.step() == 0,
			"the floating previous control must select the prior route step");
		press(page, "Risque");
		clickBuilding(page, view, resources);
		press(page, "Pièce scannée");
		press(page, "Effacer tracé");
		press(page, "Fichiers");
		require(!page.wantsToSwitch(),
				"file exchange must remain blocked during camera guidance");
		require(storage.getItem(key) == beforeTour,
				"guided viewing must block plan edits and model changes");
		clickHud(page, "Valider");
		require(
			app::building::parsePlan(*storage.getItem(key)).route[0].completed
				&& camera.active(),
			"validating the guided step must persist completion without ending "
			"the visit");
		clickHud(page, "Quitter");
		require(
			!camera.active() && camera.busy(),
			"quitting must retain camera ownership until restoration finishes");
		for (int tick = 0; tick < 8; ++tick)
			(void)camera.advance(0.1);
		app::presentStatus(app::context());
		require(!camera.busy()
					&& camera.frame().pose.position
						== cameraFrame.pose.position,
				"leaving the tour must restore the initial camera pose");
		press(page, "Suivre");
		(void)camera.advance(0.1);
		page.onExit();
		(void)camera.advance(0);
		require(!camera.busy(),
				"scene teardown must release and restore a guided camera");
		enter(page, view);
		bool lastRouteLabel = false;
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			auto &registry = page.getComponentRegistry();
			if (registry.hasComponent<guillaume::components::Text>(
					entity->getIdentifier())
				&& registry
						.getComponent<guillaume::components::Text>(
							entity->getIdentifier())
						.getContent()
					== "P3")
				lastRouteLabel = true;
		}
		require(lastRouteLabel,
				"reentering must restore the route's visible ordered labels");
		press(page, "Effacer tracé");
		plan = app::building::parsePlan(*storage.getItem(key));
		require(plan.route.empty() && plan.annotations.size() == 2,
				"clearing a visible route must preserve its access and risk "
				"annotations");
		press(page, "Tracer");
		clickBuilding(page, view, resources);
		clickBuilding(page, view, resources, { -0.5f, 2.7f, 2.0f });
		clickBuilding(page, view, resources, { 1.0f, 1.5f, 2.0f });
		press(page, "Terminer");
		require(
			app::building::parsePlan(*storage.getItem(key))
					.route.back()
					.annotationId
				== 2,
			"a surface click inside a risk must snap the route to that marker");
		const auto saved = *storage.getItem(key);
		press(page, "Droite");
		press(page, "Zoom +");
		require(*storage.getItem(key) == saved,
				"view controls must not alter model-space anchors");
		press(page, "Supprimer");
		plan = app::building::parsePlan(*storage.getItem(key));
		require(plan.annotations.size() == 1 && plan.annotations[0].id == 1,
				"deleting the selected risk must retain the access");
		require(plan.route.empty(),
				"deleting a referenced risk must invalidate its route");
		page.onExit();
		require(!app::context().pointer.enabled && !app::context().presentScene
					&& app::context().cameraInputEnabled,
				"exit must release scene input and camera state");
		Page restored(resources, storage, session);
		enter(restored, view);
		std::size_t markers = 0;
		for (const auto &entity: restored.getEntitiesBreadthFirst()) {
			if (restored.getComponentRegistry()
					.hasComponent<guillaume::components::Ring>(
						entity->getIdentifier()))
				++markers;
		}
		require(markers == 1,
				"reentering must restore the saved access marker");
		restored.onExit();
		// An unreadable plan must survive attempts to add or save annotations.
		const std::string corrupt = "invalid plan bytes";
		storage.setItem(key, corrupt);
		Page unreadable(resources, storage, session);
		enter(unreadable, view);
		press(unreadable, "Accès");
		clickBuilding(unreadable, view, resources);
		press(unreadable, "Tracer");
		press(unreadable, "+ repère");
		press(unreadable, "Enregistrer");
		require(storage.getItem(key) == corrupt,
				"an unreadable plan must never be replaced with an empty plan");
		unreadable.onExit();

		{
			FailingStorage importedStorage;
			importedStorage.setItem(key, app::building::serializePlan({}));
			app::building::InterventionPlan importedPlan;
			app::building::addAnnotation(
				importedPlan, app::building::AnnotationKind::Access,
				{ { -2, 1.5f, 2 }, { 0, 0, 1 }, 0 }, 0, "Import à conserver");
			auto &exchange		   = app::context().planExchange;
			exchange.source		   = 0;
			exchange.pendingImport = app::building::makePlanArchive(
				key.substr(std::string("building.plan.v1.").size()),
				importedPlan);
			importedStorage.failWrites = true;
			Page importedPage(resources, importedStorage, session);
			importedPage.onEnter();
			importedPage.placeEntitiesInFrontOfView(view);
			app::presentStatus(app::context());
			press(importedPage, "Accueil");
			require(!importedPage.wantsToSwitch(),
					"a failed imported-plan save must block navigation and "
					"retain the replacement");
			importedStorage.failWrites = false;
			press(importedPage, "Enregistrer");
			require(app::building::parsePlan(*importedStorage.getItem(key))
							.annotations[0]
							.name
						== "Import à conserver",
					"retry must preserve the unsaved imported plan");
			importedPage.onExit();
		}
		// A failed write must retain edits and block navigation until retry
		// works.
		FailingStorage failing;
		Page unsaved(resources, failing, session);
		enter(unsaved, view);
		failing.failWrites = true;
		press(unsaved, "Risque");
		clickBuilding(unsaved, view, resources);
		require(!failing.getItem(key),
				"the injected storage fault must reject the write");
		press(unsaved, "Exemple");
		press(unsaved, "Accueil");
		require(!unsaved.wantsToSwitch(),
				"unsaved edits must block leaving the scene");
		failing.failWrites = false;
		press(unsaved, "Enregistrer");
		require(
			app::building::parsePlan(*failing.getItem(key)).annotations.size()
				== 1,
			"retrying a save after a blocked model switch must preserve the "
			"pending risk");
		press(unsaved, "Accès");
		clickBuilding(unsaved, view, resources);
		failing.failWrites = true;
		press(unsaved, "Tracer");
		press(unsaved, "+ repère");
		require(app::building::parsePlan(*failing.getItem(key)).route.empty(),
				"the injected route save failure must leave the previous "
				"stored plan intact");
		press(unsaved, "Accueil");
		press(unsaved, "Exemple");
		require(!unsaved.wantsToSwitch(),
				"unsaved route edits must block navigation");
		failing.failWrites = false;
		press(unsaved, "Enregistrer");
		require(app::building::parsePlan(*failing.getItem(key)).route.size()
					== 1,
				"retrying the route save must preserve the pending starting "
				"access");
		for (const auto &entity: unsaved.getEntitiesBreadthFirst()) {
			if (const auto field =
					std::dynamic_pointer_cast<guillaume::entities::TextField>(
						entity)) {
				const auto &focus =
					unsaved.getComponentRegistry()
						.getComponent<guillaume::components::Focus>(
							field->getIdentifier());
				focus.getOnFocusGainedHandler()();
				require(!app::context().cameraInputEnabled,
						"typing must release camera controls");
				focus.getOnFocusLostHandler()();
				require(app::context().cameraInputEnabled,
						"leaving the name field must restore camera controls");
			}
		}
		unsaved.onExit();
		std::cout << "all annotation scene checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
