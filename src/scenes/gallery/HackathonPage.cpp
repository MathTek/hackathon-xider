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

#include "scenes/gallery/GalleryPages.hpp"

#include <guillaume/theme.hpp>

#include <guillaume/entities/button.hpp>
#include <guillaume/entities/mesh.hpp>
#include <guillaume/entities/text.hpp>
#include <guillaume/entities/view.hpp>

#include <utility/graphic/pose.hpp>

namespace app::scenes::gallery
{
	namespace entities = guillaume::entities;
	namespace theme	   = guillaume::theme;

	using guillaume::SchemeColorRole;
	using utility::graphic::PoseF;

	void HackathonPage::onEnter(void)
	{
		// A transparent root leaves the room in the surrounding 3D space.
		entities::View::Builder viewBuilder(getComponentRegistry(),
											getEntityRegistry());
		_root = viewBuilder.makeDefaultView(nullptr, PoseF(), {});
		_root->setAxis(entities::View::Axis::Vertical)
			.setCrossAxisAlignment(entities::View::CrossAxisAlignment::Center)
			.setSpacing(12.0f)
			.setPadding(12.0f);

		entities::Text::Builder textBuilder(getComponentRegistry(), *_root);
		auto title = textBuilder.makeText(
			_root, "Pièce 1", theme::TypeRole::HeadlineMedium,
			guillaume::getActiveColor(SchemeColorRole::OnSurface));

		entities::Mesh::Builder meshBuilder(getComponentRegistry(), *_root);
		auto room = meshBuilder.makeMesh(_root, "room/room-display.obj",
										 "room/room.png");
		room->setFitSize(320.0f);

		entities::Button::Builder buttonBuilder(getComponentRegistry(), *_root);
		auto back = buttonBuilder.makeIconButton(
			_root, "Retour", "arrow_back",
			guillaume::components::Glyph::Style::Outlined,
			[this]() {
				goToScene<HomeScene>();
			},
			entities::Button::Color::Tonal, entities::Button::Shape::Round,
			entities::Button::Size::Small, false);

		_root->setEntities({ title, room, back });
	}

	void HackathonPage::onExit(void)
	{
		getEntityRegistry().clearEntities();
		_root.reset();
	}

}	 // namespace app::scenes::gallery
