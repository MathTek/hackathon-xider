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
		auto &registry = getComponentRegistry();
		auto &exchange = context().planExchange;
		entities::View::Builder views(registry, getEntityRegistry());
		_page = views.makeColorView(
			nullptr, utility::graphic::PoseF(),
			guillaume::getActiveColor(SchemeColorRole::Surface), {});
		_page->setAxis(entities::View::Axis::Vertical)
			.setPadding(20)
			.setSpacing(12)
			.setBorderRadius(20);
		entities::Text::Builder text(registry, *_page);
		auto title = text.makeText(
			_page, "Plan d'intervention",
			guillaume::theme::TypeRole::HeadlineSmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));
		auto help = text.makeText(
			_page,
			"Exporter pour partager ; importer pour remplacer le plan de ce "
			"bâtiment.",
			guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant));
		entities::TextField::Builder fields(registry, *_page);
		const auto path =
			pathFromUtf8(exchange.directory.empty() ? "." : exchange.directory)
			/ "intervention.xiderplan";
		context().textInput = {};
		context().textInput.path.set(utf8Path(path));
		_path = std::make_unique<ui::BoundedTextField>(
			*this, _page, context().textInput, ui::TextTarget::FilePath,
			"Fichier du plan (.xiderplan)", getRessourceProvider());
		_status = std::make_unique<ui::WrappedText>(*this, _page, 560, 3,
													getRessourceProvider());
		_status->set(
			exchange.document.empty()
				? "Importe une copie valide du plan."
				: "Le plan courant est conservé jusqu'à confirmation.");
		entities::View::Builder rows(registry, *_page);
		auto actions =
			rows.makeDefaultView(_page, utility::graphic::PoseF(), {});
		actions->setPadding(0).setSpacing(8);
		entities::Button::Builder buttons(registry, *actions);
		auto button = [&](const std::string &label,
						  std::function<void()> action) {
			return buttons.makeButton(actions, label, std::move(action),
									  entities::Button::Color::Tonal,
									  entities::Button::Shape::Round,
									  entities::Button::Size::Small, false);
		};
		actions->setEntities({ button("Exporter",
									  [this] {
										  _candidate.clear();
										  _exportPath = pathFromUtf8(
											  context().textInput.path.text());
										  exportPlan(false);
									  }),
							   button("Importer",
									  [this] {
										  importPlan();
									  }),
							   button("Retour au bâtiment", [this] {
								   returnToViewer();
							   }) });
		_draft	 = {};
		_step	 = 0;
		_changed = false;
		_hasPlan = false;
		try {
			if (!exchange.document.empty()) {
				_draft = building::parsePlanArchive(
					exchange.document, exchange.geometry, exchange.diagonal);
				_hasPlan = true;
			}
		} catch (const std::exception &error) {
			_status->set(error.what());
		}
		auto stepTitle = text.makeText(
			_page, "Étapes du parcours",
			guillaume::theme::TypeRole::TitleMedium,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));
		_stepStatus = text.makeText(
			_page, "Parcours vide", guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant));
		auto stepRow =
			rows.makeDefaultView(_page, utility::graphic::PoseF(), {});
		stepRow->setPadding(0).setSpacing(8);
		entities::Button::Builder stepButtons(registry, *stepRow);
		auto stepButton = [&](const std::string &label,
							  std::function<void()> action) {
			return stepButtons.makeButton(stepRow, label, std::move(action),
										  entities::Button::Color::Tonal,
										  entities::Button::Shape::Round,
										  entities::Button::Size::Small, false);
		};
		_complete = stepButton("Valider étape", [this] {
			completeStep();
		});
		stepRow->setEntities({ stepButton("Étape précédente",
										  [this] {
											  moveStep(-1);
										  }),
							   stepButton("Étape suivante",
										  [this] {
											  moveStep(1);
										  }),
							   _complete });
		_instruction =
			fields.makeTextField(_page, entities::TextField::Variant::Outlined,
								 "Consigne de l'étape", "", "", "", false, "");
		_instruction->setOnFocus([] {
			context().cameraInputEnabled = false;
		});
		_instruction->setOnBlur([] {
			context().cameraInputEnabled = true;
		});
		entities::Button::Builder applyButtons(registry, *_page);
		auto apply = applyButtons.makeButton(
			_page, "Appliquer consigne",
			[this] {
				if (captureInstruction())
					_status->set("Consigne appliquée ; elle sera "
								 "enregistrée au retour.");
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);
		_page->setEntities({ title, help, _path->view(), actions,
							 _status->view(), stepTitle, _stepStatus, stepRow,
							 _instruction, apply });
		showStep();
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
		context().pointer.enabled = true;
		context().presentScene	  = [this] {
			   present();
		};
		context().cameraInputEnabled = true;
	}
	void InterventionPlanScene::present()
	{
		_path->setEnabled(!_confirmation->isVisible());
		for (const auto &ray: context().pointer.releases)
			_path->pick(ray);
		context().pointer.releases.clear();
		_path->present();
		context().cameraInputEnabled =
			context().textInput.active == ui::TextTarget::None
			&& !_instruction->isFocused();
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
		const auto value = _instruction->getText();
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
		_instruction->setDisabled(!available);
		if (!available) {
			_stepStatus->setContent(
				"Trace d'abord un parcours dans le visualiseur.");
			_instruction->setText("");
			return;
		}
		const auto &step = _draft.route[_step];
		std::string name = "Point intermédiaire";
		for (const auto &marker: _draft.annotations)
			if (marker.id == step.annotationId) {
				name = marker.name;
				break;
			}
		_stepStatus->setContent("Étape " + std::to_string(_step + 1) + "/"
								+ std::to_string(_draft.route.size()) + " · "
								+ (step.completed ? "Terminée" : "À faire")
								+ " · " + name);
		_instruction->setText(step.instruction);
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
		_stepStatus.reset();
		_complete.reset();
		_confirmation.reset();
		_status.reset();
		_path.reset();
		_page.reset();
		_candidate.clear();
	}
}	 // namespace app::scenes
