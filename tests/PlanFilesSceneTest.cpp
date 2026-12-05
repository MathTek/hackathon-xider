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
#include <iostream>
#include <stdexcept>
#include <guillaume/components/button.hpp>
#include <guillaume/components/text_field.hpp>
#include <guillaume/entities/text_field.hpp>
#include <utility/system_io/default_system_io.hpp>
#include <guillaume/theme.hpp>
#include <utility/graphic/text/text.hpp>
#include <utility/event/keyboard_event.hpp>
#include <utility/event/text_input_event.hpp>
#include "Frame.hpp"
#include "AppContext.hpp"
#include "building/PlanArchive.hpp"
#include "scenes/InterventionPlanScene.hpp"
using namespace app::building;
void require(bool ok, const char *message)
{
	if (!ok)
		throw std::runtime_error(message);
}
void press(guillaume::Scene &scene, const std::string &name)
{
	for (const auto &entity: scene.getEntitiesBreadthFirst()) {
		auto &registry = scene.getComponentRegistry();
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
int main()
{
	const auto root = std::filesystem::temp_directory_path()
		/ ("xider-file-scene-"
		   + std::to_string(
			   std::chrono::steady_clock::now().time_since_epoch().count()));
	try {
		utility::DefaultSystemIO io;
		auto resources = std::make_shared<utility::RessourceProvider>(io);
		guillaume::LocalStorage storage(":memory:");
		guillaume::SessionStorage session;
		auto &exchange	   = app::context().planExchange;
		exchange.directory = (root / std::string(80, 'W')).string();
		exchange.geometry  = "geometry-v1-0123456789abcdef";
		exchange.diagonal  = 10;
		InterventionPlan plan;
		addAnnotation(plan, AnnotationKind::Access,
					  { { 0, 0, 0 }, { 0, 0, 1 }, 0 }, 0, "Entrée");
		appendRouteAnnotation(plan, 1);
		appendRouteSurface(plan, { { 1, 0, 0 }, { 0, 0, 1 }, 0 });
		exchange.document = makePlanArchive(exchange.geometry, plan);
		app::scenes::InterventionPlanScene page(resources, storage, session);
		page.onEnter();
		for (const auto &entity: page.getEntitiesBreadthFirst()) {
			const auto field =
				std::dynamic_pointer_cast<guillaume::entities::TextField>(
					entity);
			if (!field
				|| page.getComponentRegistry()
						.getComponent<guillaume::components::TextField>(
							field->getIdentifier())
						.getPlaceholder()
					!= "Fichier du plan (.xiderplan)")
				continue;
			utility::graphic::Text rendered(
				resources, {}, {}, field->getText(), 16,
				guillaume::theme::fontPath(
					guillaume::theme::FontWeight::Regular));
			require(rendered.getTextDimensions().getWidth() <= 528,
					"long file paths must remain inside the plan card");
		}
		auto &input				= app::context().textInput;
		const auto completePath = input.path.text();
		input.active			= app::ui::TextTarget::FilePath;
		auto key = [&](utility::event::KeyboardEvent::KeyCode code) {
			auto event = std::make_shared<utility::event::KeyboardEvent>();
			event->setKeycode(code).setIsDownEvent(true);
			app::ui::captureTextInput(input, event);
		};
		auto typed = std::make_shared<utility::event::TextInputEvent>();
		key(utility::event::KeyboardEvent::KeyCode::Home);
		typed->setText("é");
		app::ui::captureTextInput(input, typed);
		require(
			input.path.text() == "é" + completePath,
			"typing at the hidden beginning must update the canonical path");
		key(utility::event::KeyboardEvent::KeyCode::Backspace);
		key(utility::event::KeyboardEvent::KeyCode::End);
		key(utility::event::KeyboardEvent::KeyCode::Backspace);
		typed->setText("n");
		app::ui::captureTextInput(input, typed);
		require(input.path.text() == completePath,
				"editing both hidden ends must preserve the complete path");
		input.active = app::ui::TextTarget::None;
		app::presentStatus(app::context());
		press(page, "Exporter");
		const auto file =
			root / std::string(80, 'W') / "intervention.xiderplan";
		require(readPlanArchive(file) == exchange.document,
				"export action must create the portable plan");
		const auto original		 = exchange.document;
		plan.annotations[0].name = "Nouvelle entrée";
		const auto replacement	 = makePlanArchive(exchange.geometry, plan);
		writePlanArchive(file, replacement, true);
		input.active = app::ui::TextTarget::FilePath;
		press(page, "Exporter");
		require(input.active == app::ui::TextTarget::None,
				"confirmation must release hidden editor keyboard ownership");
		require(readPlanArchive(file) == replacement,
				"export must wait for overwrite confirmation");
		press(page, "Annuler");
		require(readPlanArchive(file) == replacement,
				"cancel export must keep the previous file");
		press(page, "Importer");
		require(exchange.pendingImport.empty(),
				"import preview must not modify the current plan");
		press(page, "Annuler");
		require(exchange.pendingImport.empty(),
				"cancel import must leave the plan untouched");
		press(page, "Importer");
		press(page, "Confirmer");
		require(exchange.pendingImport == replacement
					&& exchange.document == original,
				"confirmed import must queue a validated replacement without "
				"losing the source snapshot");
		exchange.pendingImport.clear();
		writePlanArchive(
			file, makePlanArchive("geometry-v1-aaaaaaaaaaaaaaaa", plan), true);
		press(page, "Importer");
		require(exchange.pendingImport.empty(),
				"a different building must never be imported");
		page.onExit();
		app::scenes::InterventionPlanScene editor(resources, storage, session);
		editor.onEnter();
		auto instruction = [&](const std::string &value) {
			for (const auto &entity: editor.getEntitiesBreadthFirst()) {
				const auto field =
					std::dynamic_pointer_cast<guillaume::entities::TextField>(
						entity);
				if (field
					&& editor.getComponentRegistry()
							.getComponent<guillaume::components::TextField>(
								entity->getIdentifier())
							.getPlaceholder()
						== "Consigne de l'étape") {
					field->setText(value);
					return;
				}
			}
			throw std::runtime_error("Step instruction field missing");
		};
		instruction("Vérifier la porte");
		press(editor, "Appliquer consigne");
		press(editor, "Valider étape");
		press(editor, "Étape suivante");
		instruction("Monter au palier");
		press(editor, "Retour au bâtiment");
		const auto edited = parsePlanArchive(
			exchange.pendingImport, exchange.geometry, exchange.diagonal);
		require(edited.route[0].instruction == "Vérifier la porte"
					&& edited.route[0].completed
					&& edited.route[1].instruction == "Monter au palier"
					&& !edited.route[1].completed,
				"the step editor must preserve independent instructions and "
				"explicit completion on return");
		editor.onExit();
		require(app::context().cameraInputEnabled,
				"exit must release field input capture");
		require(app::context().textInput.active == app::ui::TextTarget::None
					&& !app::context().presentScene,
				"exiting must release bounded editor callbacks and ownership");
		std::filesystem::remove_all(root);
		std::cout << "all file scene checks passed\n";
	} catch (const std::exception &error) {
		std::filesystem::remove_all(root);
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
