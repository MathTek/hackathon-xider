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

#include "scenes/InterventionPlanScene.hpp"
#include <iostream>
#include <algorithm>
#include <guillaume/entities/button.hpp>
#include <guillaume/theme.hpp>
#include "AppContext.hpp"
#include "building/PlanArchive.hpp"
#include "scenes/gallery/GalleryPages.hpp"
namespace app::scenes
{
	namespace entities = guillaume::entities;
	namespace
	{
		std::filesystem::path pathFromUtf8(const std::string &text)
		{
			return std::filesystem::path(
				std::u8string(text.begin(), text.end()));
		}
		std::string utf8Path(const std::filesystem::path &path)
		{
			const auto bytes = path.u8string();
			return { bytes.begin(), bytes.end() };
		}
	}	 // namespace
	using guillaume::SchemeColorRole;
	InterventionPlanScene::~InterventionPlanScene()
	{
		if (_page)
			onExit();
	}
	void InterventionPlanScene::onEnter()
	{
		auto &registry		= getComponentRegistry();
		auto &exchange		= context().planExchange;
		context().textInput = {};
		const auto path =
			pathFromUtf8(exchange.directory.empty() ? "." : exchange.directory)
			/ "intervention.xiderplan";
		context().textInput.path.set(utf8Path(path));
		_draft	 = {};
		_step	 = 0;
		_changed = false;
		_hasPlan = false;
		_tab	 = Tab::Files;
		_requestedTab.reset();
		std::string status =
			"Le plan courant est conservé jusqu'à confirmation.";
		try {
			if (!exchange.document.empty()) {
				_draft = building::parsePlanArchive(
					exchange.document, exchange.geometry, exchange.diagonal);
				_hasPlan = true;
			}
		} catch (const std::exception &error) {
			status = error.what();
		}
		if (!_draft.route.empty())
			context().textInput.instruction.set(_draft.route[0].instruction);
		entities::View::Builder views(registry, getEntityRegistry());
		_page = views.makeColorView(
			nullptr, {}, guillaume::getActiveColor(SchemeColorRole::Surface),
			{});
		_page->setAxis(entities::View::Axis::Vertical)
			.setFixedWidth(600)
			.setPadding(20)
			.setSpacing(8)
			.setBorderRadius(20);
		entities::Text::Builder text(registry, *_page);
		_title = text.makeText(
			_page, "Plan d'intervention · Fichiers",
			guillaume::theme::TypeRole::HeadlineSmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));
		entities::View::Builder rows(registry, *_page);
		auto tabs = rows.makeDefaultView(_page, {}, {});
		tabs->setPadding(0).setSpacing(8);
		entities::Button::Builder buttons(registry, *tabs);
		_fileTab = buttons.makeButton(
			tabs, "Fichiers",
			[this] {
				if (!_confirmation->isVisible())
					_requestedTab = Tab::Files;
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		_instructionTab = buttons.makeButton(
			tabs, "Consignes",
			[this] {
				if (!_confirmation->isVisible())
					_requestedTab = Tab::Instructions;
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		tabs->setEntities({ _fileTab, _instructionTab });
		_body = rows.makeDefaultView(_page, {}, {});
		_body->setAxis(entities::View::Axis::Vertical)
			.setFixedWidth(560)
			.setFixedHeight(320)
			.setPadding(0)
			.setSpacing(8);
		_status = std::make_unique<ui::WrappedText>(*this, _page, 560.0f, 2,
													getRessourceProvider());
		_status->set(status);
		entities::Button::Builder footer(registry, *_page);
		auto back = footer.makeButton(
			_page, "Retour au bâtiment",
			[this] {
				returnToViewer();
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		_page->setEntities({ _title, tabs, _body, _status->view(), back });
		entities::Dialog::Builder dialogs(registry, *_page);
		dialogs.addAction("Annuler", [this] {
			_candidate.clear();
			_confirmation->hide();
		});
		dialogs.addAction("Confirmer", [this] {
			confirm();
		});
		_confirmation = dialogs.makeDialog(
			_page, entities::Dialog::Variant::Confirmation,
			"Remplacer le plan ?", "Confirme le remplacement.");
		buildBody();
		context().pointer.enabled = true;
		context().presentScene	  = [this] {
			   present();
		};
		context().cameraInputEnabled = false;
	}
	void InterventionPlanScene::buildBody()
	{
		context().textInput.active = ui::TextTarget::None;
		context().pointer.releases.clear();
		_body->clearEntities();
		_path.reset();
		_instruction.reset();
		_preview.reset();
		_stepStatus.reset();
		_complete.reset();
		_fileTab->setDisabled(_tab == Tab::Files);
		_instructionTab->setDisabled(_tab == Tab::Instructions);
		_title->setContent(_tab == Tab::Files
							   ? "Plan d'intervention · Fichiers"
							   : "Plan d'intervention · Consignes");
		if (_tab == Tab::Files)
			buildFiles();
		else
			buildInstructions();
	}
	void InterventionPlanScene::buildFiles()
	{
		auto &registry = getComponentRegistry();
		auto help = std::make_unique<ui::WrappedText>(*this, _body, 560.0f, 2,
													  getRessourceProvider());
		help->set("Exporter pour partager ; importer pour remplacer le plan de "
				  "ce bâtiment.");
		_path = std::make_unique<ui::BoundedTextField>(
			*this, _body, context().textInput, ui::TextTarget::FilePath,
			"Fichier du plan (.xiderplan)", getRessourceProvider());
		entities::View::Builder rows(registry, *_body);
		auto actions = rows.makeDefaultView(_body, {}, {});
		actions->setPadding(0).setSpacing(8);
		entities::Button::Builder buttons(registry, *actions);
		auto exportAction = buttons.makeButton(
			actions, "Exporter",
			[this] {
				_candidate.clear();
				_exportPath = pathFromUtf8(context().textInput.path.text());
				exportPlan(false);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto importAction = buttons.makeButton(
			actions, "Importer",
			[this] {
				importPlan();
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		actions->setEntities({ exportAction, importAction });
		_body->setEntities({ help->view(), _path->view(), actions });
	}
	void InterventionPlanScene::buildInstructions()
	{
		auto &registry = getComponentRegistry();
		_stepStatus = std::make_unique<ui::WrappedText>(*this, _body, 560.0f, 2,
														getRessourceProvider());
		entities::View::Builder rows(registry, *_body);
		auto actions = rows.makeDefaultView(_body, {}, {});
		actions->setPadding(0).setSpacing(8);
		entities::Button::Builder buttons(registry, *actions);
		auto previous = buttons.makeButton(
			actions, "Étape précédente",
			[this] {
				moveStep(-1);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		auto next = buttons.makeButton(
			actions, "Étape suivante",
			[this] {
				moveStep(1);
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		_complete = buttons.makeButton(
			actions, "Valider étape",
			[this] {
				completeStep();
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		actions->setEntities({ previous, next, _complete });
		_instruction = std::make_unique<ui::BoundedTextField>(
			*this, _body, context().textInput, ui::TextTarget::Instruction,
			"Consigne de l'étape", getRessourceProvider());
		_preview = std::make_unique<ui::WrappedText>(*this, _body, 560.0f, 6,
													 getRessourceProvider());
		entities::Button::Builder applyButtons(registry, *_body);
		auto apply = applyButtons.makeButton(
			_body, "Appliquer consigne",
			[this] {
				if (captureInstruction())
					_status->set("Consigne appliquée ; elle sera enregistrée "
								 "au retour.");
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		const bool available = _hasPlan && !_draft.route.empty();
		apply->setDisabled(!available);
		_complete->setDisabled(!available);
		_body->setEntities({ _stepStatus->view(), actions, _instruction->view(),
							 _preview->view(), apply });
		showStep();
	}
	void InterventionPlanScene::present()
	{
		if (_requestedTab) {
			const auto requested = *_requestedTab;
			_requestedTab.reset();
			if (requested != _tab && captureInstruction()) {
				_tab = requested;
				buildBody();
				_status->set(
					_tab == Tab::Files
						? "Exporter ou importer le plan de ce bâtiment."
						: "Les consignes seront enregistrées au retour au "
						  "bâtiment.");
			}
		}
		const bool editable = !_confirmation->isVisible();
		if (_path)
			_path->setEnabled(editable);
		if (_instruction)
			_instruction->setEnabled(editable && _hasPlan
									 && !_draft.route.empty());
		for (const auto &ray: context().pointer.releases) {
			if (_path)
				_path->pick(ray);
			if (_instruction)
				_instruction->pick(ray);
		}
		context().pointer.releases.clear();
		if (_path)
			_path->present();
		if (_instruction)
			_instruction->present();
		if (_preview)
			_preview->set(context().textInput.instruction.text().empty()
							  ? "Aucune consigne"
							  : context().textInput.instruction.text());
		context().cameraInputEnabled = false;
	}
	void InterventionPlanScene::exportPlan(bool replace)
	{
		try {
			if (!captureInstruction())
				return;
			const auto &exchange = context().planExchange;
			if (!_hasPlan)
				throw std::runtime_error("Aucun plan valide à exporter");
			if (!replace && std::filesystem::exists(_exportPath)) {
				_confirmation->setTitle("Remplacer le fichier ?");
				_confirmation->setMessage("Le fichier sera remplacé.");
				_confirmation->show();
				return;
			}
			building::writePlanArchive(
				_exportPath,
				building::makePlanArchive(exchange.geometry, _draft), replace);
			_status->set("Plan exporté. Le fichier peut être partagé "
						 "avec le même bâtiment.");
		} catch (const std::exception &error) {
			_status->set(error.what());
		}
	}
	void InterventionPlanScene::importPlan()
	{
		_candidate.clear();
		try {
			const auto &exchange = context().planExchange;
			auto document		 = building::readPlanArchive(
				   pathFromUtf8(context().textInput.path.text()));
			const auto plan = building::parsePlanArchive(
				document, exchange.geometry, exchange.diagonal);
			_candidate = std::move(document);
			_confirmation->setTitle("Remplacer le plan courant ?");
			_confirmation->setMessage(std::to_string(plan.annotations.size())
									  + " repères, "
									  + std::to_string(plan.route.size())
									  + " étapes. Le plan sera remplacé.");
			_confirmation->show();
		} catch (const std::exception &error) {
			_status->set(error.what());
		}
	}
	bool InterventionPlanScene::captureInstruction()
	{
		if (!_hasPlan || _draft.route.empty())
			return true;
		const auto &value = context().textInput.instruction.text();
		if (value == _draft.route[_step].instruction)
			return true;
		if (!building::setRouteInstruction(_draft, _step, value)) {
			_status->set("Consigne trop longue ou texte invalide");
			return false;
		}
		_changed = true;
		return true;
	}
	void InterventionPlanScene::showStep()
	{
		const bool available = _hasPlan && !_draft.route.empty();
		if (_instruction)
			_instruction->setEnabled(available);
		if (!available) {
			if (_stepStatus)
				_stepStatus->set(
					"Trace d'abord un parcours dans le visualiseur.");
			context().textInput.instruction.set("");
			return;
		}
		const auto &step = _draft.route[_step];
		std::string name = "Point intermédiaire";
		for (const auto &marker: _draft.annotations)
			if (marker.id == step.annotationId) {
				name = marker.name;
				break;
			}
		if (_stepStatus)
			_stepStatus->set("Étape " + std::to_string(_step + 1) + "/"
							 + std::to_string(_draft.route.size()) + " · "
							 + (step.completed ? "Terminée" : "À faire") + " · "
							 + name);
		if (context().textInput.instruction.text() != step.instruction)
			context().textInput.instruction.set(step.instruction);
		if (_complete)
			_complete->setLabelContent(step.completed ? "Réouvrir étape"
													  : "Valider étape");
	}
	void InterventionPlanScene::moveStep(int delta)
	{
		if (!captureInstruction() || _draft.route.empty())
			return;
		_step = static_cast<std::size_t>(std::clamp<long long>(
			static_cast<long long>(_step) + delta, 0,
			static_cast<long long>(_draft.route.size() - 1)));
		showStep();
	}
	void InterventionPlanScene::completeStep()
	{
		if (!captureInstruction() || _draft.route.empty())
			return;
		if (building::setRouteCompleted(_draft, _step,
										!_draft.route[_step].completed)) {
			_changed = true;
			showStep();
		}
	}
	void InterventionPlanScene::returnToViewer()
	{
		if (!captureInstruction())
			return;
		try {
			if (_changed)
				context().planExchange.pendingImport =
					building::makePlanArchive(context().planExchange.geometry,
											  _draft);
			goToScene<gallery::HackathonPage>();
		} catch (const std::exception &error) {
			_status->set(error.what());
		}
	}

	void InterventionPlanScene::confirm()
	{
		if (!_candidate.empty()) {
			context().planExchange.pendingImport = std::move(_candidate);
			_confirmation->hide();
			goToScene<gallery::HackathonPage>();
		} else {
			_confirmation->hide();
			exportPlan(true);
		}
	}
	void InterventionPlanScene::onExit()
	{
		context().presentScene		 = {};
		context().textInput			 = {};
		context().pointer.enabled	 = false;
		context().cameraInputEnabled = true;
		context().pointer.releases.clear();
		getEntityRegistry().clearEntities();
		_instruction.reset();
		_preview.reset();
		_body.reset();
		_title.reset();
		_fileTab.reset();
		_instructionTab.reset();
		_requestedTab.reset();
		_stepStatus.reset();
		_complete.reset();
		_confirmation.reset();
		_status.reset();
		_path.reset();
		_page.reset();
		_candidate.clear();
	}
}	 // namespace app::scenes
