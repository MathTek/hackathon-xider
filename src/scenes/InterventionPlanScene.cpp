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
			.setFixedWidth(600)
			.setPadding(20)
			.setSpacing(12)
			.setBorderRadius(20);
		entities::Text::Builder text(registry, *_page);
		auto title = text.makeText(
			_page, "Fichiers du plan d'intervention",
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
		_path = fields.makeTextField(
			_page, entities::TextField::Variant::Outlined,
			"Fichier du plan (.xiderplan)", "", "", "", false, utf8Path(path));
		_path->setOnFocus([] {
			context().cameraInputEnabled = false;
		});
		_path->setOnBlur([] {
			context().cameraInputEnabled = true;
		});
		_status = text.makeText(
			_page,
			exchange.document.empty()
				? "Importe une copie valide du plan."
				: "Le plan courant est conservé jusqu'à confirmation.",
			guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant));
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
										  _exportPath =
											  pathFromUtf8(_path->getText());
										  exportPlan(false);
									  }),
							   button("Importer",
									  [this] {
										  importPlan();
									  }),
							   button("Retour au bâtiment", [this] {
								   goToScene<gallery::HackathonPage>();
							   }) });
		_page->setEntities({ title, help, _path, actions, _status });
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
		context().pointer.enabled	 = false;
		context().cameraInputEnabled = true;
	}
	void InterventionPlanScene::exportPlan(bool replace)
	{
		try {
			const auto &exchange = context().planExchange;
			if (exchange.document.empty())
				throw std::runtime_error("Aucun plan valide à exporter");
			if (!replace && std::filesystem::exists(_exportPath)) {
				_confirmation->setTitle("Remplacer le fichier ?");
				_confirmation->setMessage(
					"Le fichier choisi existe déjà. Confirmer remplace sa "
					"copie du plan.");
				_confirmation->show();
				return;
			}
			building::writePlanArchive(_exportPath, exchange.document, replace);
			_status->setContent("Plan exporté. Le fichier peut être partagé "
								"avec le même bâtiment.");
		} catch (const std::exception &error) {
			_status->setContent(error.what());
		}
	}
	void InterventionPlanScene::importPlan()
	{
		_candidate.clear();
		try {
			const auto &exchange = context().planExchange;
			auto document =
				building::readPlanArchive(pathFromUtf8(_path->getText()));
			const auto plan = building::parsePlanArchive(
				document, exchange.geometry, exchange.diagonal);
			_candidate = std::move(document);
			_confirmation->setTitle("Remplacer le plan courant ?");
			_confirmation->setMessage(
				std::to_string(plan.annotations.size()) + " repères, "
				+ std::to_string(plan.route.size())
				+ " étapes. Confirmer remplace le plan de ce bâtiment.");
			_confirmation->show();
		} catch (const std::exception &error) {
			_status->setContent(error.what());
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
		context().cameraInputEnabled = true;
		context().pointer.releases.clear();
		getEntityRegistry().clearEntities();
		_confirmation.reset();
		_status.reset();
		_path.reset();
		_page.reset();
		_candidate.clear();
	}
}	 // namespace app::scenes
