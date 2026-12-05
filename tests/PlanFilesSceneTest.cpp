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
#include <guillaume/components/focus.hpp>
#include <guillaume/components/transform.hpp>
#include <guillaume/components/text.hpp>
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
		std::shared_ptr<guillaume::entities::TextField> pathField;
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
			pathField = field;
			utility::graphic::Text rendered(
				resources, {}, {}, field->getText(), 16,
				guillaume::theme::fontPath(
					guillaume::theme::FontWeight::Regular));
			require(rendered.getTextDimensions().getWidth() <= 528,
					"long file paths must remain inside the plan card");
		}
		auto &input				= app::context().textInput;
		const auto completePath = input.path.text();
		require(static_cast<bool>(pathField), "file field missing");
		auto &focus = page.getComponentRegistry()
						  .getComponent<guillaume::components::Focus>(
							  pathField->getIdentifier());
		focus.setFocused(true);
		input.path.set("a");
		const auto pose = page.getComponentRegistry()
							  .getComponent<guillaume::components::Transform>(
								  pathField->getIdentifier())
							  .getPose();
		const auto origin = pose.getPosition()
			+ pose.getOrientation().rotateVector(
				utility::math::Vector3F({ 20, -20, 100 }));
		const auto direction = pose.getOrientation().rotateVector(
			utility::math::Vector3F({ 0, 0, -1 }));
		app::context().pointer.releases.push_back(
			{ { origin[0], origin[1], origin[2] },
			  { direction[0], direction[1], direction[2] } });
		app::presentStatus(app::context());
		require(input.path.text() == "a" && input.path.cursor() <= 1,
				"pointer placement after replacing a long draft must use "
				"current boundaries");
		input.path.set(completePath);
		focus.setFocused(false);

		input.active = app::ui::TextTarget::FilePath;
		auto key	 = [&](utility::event::KeyboardEvent::KeyCode code) {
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
		press(editor, "Consignes");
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
					auto &focused =
						editor.getComponentRegistry()
							.getComponent<guillaume::components::Focus>(
								field->getIdentifier());
					focused.setFocused(true);
					if (const auto gained = focused.getOnFocusGainedHandler())
						gained();
					using Key	= utility::event::KeyboardEvent;
					auto select = std::make_shared<Key>();
					select->setKeycode(Key::KeyCode::A)
						.setModifiers(Key::KeyModifiers::LeftGUI)
						.setIsDownEvent(true);
					app::ui::captureTextInput(app::context().textInput, select);
					select->setIsDownEvent(false).setModifiers(
						Key::KeyModifiers::Unknown);
					app::ui::captureTextInput(app::context().textInput, select);
					if (value.empty()) {
						select->setIsDownEvent(true).setKeycode(
							Key::KeyCode::Backspace);
						app::ui::captureTextInput(app::context().textInput,
												  select);
					} else {
						auto text =
							std::make_shared<utility::event::TextInputEvent>();
						text->setText(value);
						app::ui::captureTextInput(app::context().textInput,
												  text);
					}
					app::presentStatus(app::context());
					return;
				}
			}
			throw std::runtime_error("Step instruction field missing");
		};
		const std::string longInstruction(120, 'W');
		instruction(longInstruction);
		app::presentStatus(app::context());
		for (const auto &entity: editor.getEntitiesBreadthFirst()) {
			const auto field =
				std::dynamic_pointer_cast<guillaume::entities::TextField>(
					entity);
			if (!field
				|| editor.getComponentRegistry()
						.getComponent<guillaume::components::TextField>(
							field->getIdentifier())
						.getPlaceholder()
					!= "Consigne de l'étape")
				continue;
			utility::graphic::Text rendered(
				resources, {}, {}, field->getText(), 16,
				guillaume::theme::fontPath(
					guillaume::theme::FontWeight::Regular));
			require(rendered.getTextDimensions().getWidth() <= 528,
					"long instructions must remain inside the plan card");
		}

		std::string preview;
		for (const auto &entity: editor.getEntitiesBreadthFirst()) {
			auto &registry = editor.getComponentRegistry();
			if (!registry.hasComponent<guillaume::components::Text>(
					entity->getIdentifier()))
				continue;
			const auto &content =
				registry
					.getComponent<guillaume::components::Text>(
						entity->getIdentifier())
					.getContent();
			if (!content.empty()
				&& content.find_first_not_of('W') == std::string::npos) {
				utility::graphic::Text rendered(
					resources, {}, {}, content, 12,
					guillaume::theme::fontPath(
						guillaume::theme::FontWeight::Regular));
				require(rendered.getTextDimensions().getWidth() <= 556,
						"each preview line must remain inside the card");
				preview += content;
			}
		}
		require(preview == longInstruction,
				"the preview must include the complete valid instruction");
		press(editor, "Fichiers");
		require(
			input.path.text() == completePath
				&& input.active == app::ui::TextTarget::None,
			"switching tabs must preserve the path and release hidden editors");
		press(editor, "Exporter");
		press(editor, "Confirmer");
		require(parsePlanArchive(readPlanArchive(file), exchange.geometry,
								 exchange.diagonal)
						.route[0]
						.instruction
					== longInstruction,
				"export must preserve the full instruction rather than its "
				"visible window");
		press(editor, "Consignes");
		const std::string invalidInstruction(121, 'W');
		instruction(invalidInstruction);
		press(editor, "Fichiers");
		require(
			input.instruction.text() == invalidInstruction,
			"invalid text must remain editable when leaving a tab is refused");
		press(editor, "Retour au bâtiment");
		require(!editor.wantsToSwitch() && exchange.pendingImport.empty(),
				"invalid instructions must prevent silent loss on return");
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
