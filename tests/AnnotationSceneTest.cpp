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

	void clickBuilding(
		Page &page, const utility::graphic::ViewF &view,
		const std::shared_ptr<utility::RessourceProvider> &resources,
		app::building::Vec3 target = { -2.0f, 1.5f, 2.0f })
	{
		auto model		= resources->loadModel("building/demo.obj");
		const auto size = model->computeBoundingSize();
		app::building::Vec3 minimum { 1e30f, 1e30f, 1e30f },
			maximum { -1e30f, -1e30f, -1e30f };
		for (const auto &triangle: triangles(*model)) {
			for (const auto &point: { triangle.a, triangle.b, triangle.c }) {
				for (std::size_t axis = 0; axis < 3; ++axis) {
					minimum[axis] = std::min(minimum[axis], point[axis]);
					maximum[axis] = std::max(maximum[axis], point[axis]);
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
			app::context().pointer.releases.push_back(
				{ { origin[0], origin[1], origin[2] },
				  { center[0] + rotated[0] - origin[0],
					center[1] + rotated[1] - origin[1],
					center[2] + rotated[2] - origin[2] } });
			app::presentStatus(app::context());
			return;
		}
		throw std::runtime_error("Model entity missing");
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
		page.onExit();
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
