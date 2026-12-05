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

#include "ui/BoundedTextField.hpp"
#include <cmath>
#include <unordered_map>
#include <guillaume/components/transform.hpp>
#include <guillaume/theme.hpp>
#include <utility/graphic/text/font.hpp>
namespace app::ui
{
	namespace entities = guillaume::entities;
	using guillaume::SchemeColorRole;
	MeasureGlyph glyphMeasurer(
		const std::shared_ptr<utility::RessourceProvider> &resources,
		guillaume::theme::TypeRole role)
	{
		const auto token = guillaume::getTypeToken(role);
		const auto font =
			resources->loadFont(guillaume::theme::fontPath(token.fontWeight));
		const auto size = static_cast<std::uint32_t>(token.fontSize);
		auto cache = std::make_shared<std::unordered_map<std::string, float>>();
		return [font, size, cache](std::string_view glyph) {
			if (glyph.empty())
				return 0.0f;
			const std::string key(glyph);
			if (const auto found = cache->find(key); found != cache->end())
				return found->second;
			auto cp = static_cast<std::uint32_t>(
				static_cast<unsigned char>(glyph.front()));
			if (glyph.size() > 1) {
				cp &= glyph.size() == 2 ? 0x1fu
					: glyph.size() == 3 ? 0x0fu
										: 0x07u;
				for (std::size_t i = 1; i < glyph.size(); ++i)
					cp = (cp << 6)
						| (static_cast<unsigned char>(glyph[i]) & 0x3fu);
			}
			const float width = font->measureText(size, { cp })[0];
			cache->emplace(key, width);
			return width;
		};
	}
	WrappedText::WrappedText(
		guillaume::Scene &scene, const std::shared_ptr<entities::View> &parent,
		float width, std::size_t maximumLines,
		const std::shared_ptr<utility::RessourceProvider> &resources)
		: _measure(
			  glyphMeasurer(resources, guillaume::theme::TypeRole::BodySmall))
		, _width(width - 4)
	{
		auto &registry = scene.getComponentRegistry();
		entities::View::Builder views(registry, *parent);
		_view = views.makeDefaultView(parent, {}, {});
		_view->setAxis(entities::View::Axis::Vertical)
			.setFixedWidth(width)
			.setPadding(0)
			.setSpacing(0);
		entities::Text::Builder text(registry, *_view);
		for (std::size_t i = 0; i < maximumLines; ++i)
			_lines.push_back(text.makeText(
				_view, "", guillaume::theme::TypeRole::BodySmall,
				guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant)));
		set("");
	}
	void WrappedText::set(std::string_view value)
	{
		const auto lines = wrappedLines(value, _width, _lines.size(), _measure);
		std::vector<std::shared_ptr<guillaume::ecs::Entity>> visible;
		for (std::size_t i = 0; i < _lines.size(); ++i) {
			_lines[i]->setContent(i < lines.size() ? lines[i] : "");
			if (i < lines.size())
				visible.push_back(_lines[i]);
		}
		_view->setEntities(visible);
	}
	BoundedTextField::BoundedTextField(
		guillaume::Scene &scene, const std::shared_ptr<entities::View> &parent,
		TextInputState &input, TextTarget target, const std::string &label,
		const std::shared_ptr<utility::RessourceProvider> &resources)
		: _scene(scene)
		, _input(input)
		, _target(target)
		, _measure(
			  glyphMeasurer(resources, guillaume::theme::TypeRole::BodyLarge))
	{
		auto &registry = scene.getComponentRegistry();
		entities::View::Builder views(registry, *parent);
		_view = views.makeDefaultView(parent, {}, {});
		_view->setAxis(entities::View::Axis::Vertical)
			.setFixedWidth(560)
			.setPadding(0)
			.setSpacing(4);
		entities::TextField::Builder fields(registry, *_view);
		_field =
			fields.makeTextField(_view, entities::TextField::Variant::Outlined,
								 label, "", "", "", false, "");
		// The canonical value is edited in our plain buffer, never in this
		// slice.
		_field->setWidth(560).setEditable(false);
		_field->setOnFocus([this] {
			if (_enabled) {
				_input.active		= _target;
				_input.shortcutDown = false;
				_input.feedback.clear();
			}
		});
		_field->setOnBlur([this] {
			if (_input.active == _target)
				_input.active = TextTarget::None;
		});
		entities::Text::Builder text(registry, *_view);
		_hint = text.makeText(
			_view, "", guillaume::theme::TypeRole::BodySmall,
			guillaume::getActiveColor(SchemeColorRole::OnSurfaceVariant));
		_view->setEntities({ _field, _hint });
		present();
	}
	EditableText &BoundedTextField::buffer()
	{
		return _target == TextTarget::FilePath ? _input.path
											   : _input.instruction;
	}
	void BoundedTextField::present()
	{
		if (_enabled && _field->isFocused()
			&& _input.active == TextTarget::None)
			_input.active = _target;
		const bool focused = _enabled && _input.active == _target;
		_window			   = buffer().window(524, _measure, focused);
		if (_field->getText() != _window.display)
			_field->setText(_window.display);
		std::string hint;
		if (focused && !_input.feedback.empty())
			hint = _input.feedback;
		else if (focused && !buffer().selected().empty())
			hint = "Texte sélectionné ; saisir pour remplacer";
		else if (_window.before && _window.after)
			hint = "Texte masqué des deux côtés · flèches pour naviguer";
		else if (_window.before)
			hint = "Début masqué · flèche gauche pour le retrouver";
		else if (_window.after)
			hint = "Fin masquée · flèche droite pour la retrouver";
		else
			hint = focused ? "Flèches : déplacer · Maj : sélectionner"
						   : "Cliquer pour modifier";
		_hint->setContent(hint);
	}
	void BoundedTextField::setEnabled(bool enabled)
	{
		_enabled = enabled;
		_field->setDisabled(!enabled);
		if (!enabled && _input.active == _target)
			_input.active = TextTarget::None;
	}
	bool BoundedTextField::pick(const building::Ray &ray)
	{
		if (!_enabled || !_field->isFocused())
			return false;
		const auto &pose = _scene.getComponentRegistry()
							   .getComponent<guillaume::components::Transform>(
								   _field->getIdentifier())
							   .getPose();
		const auto inverse = pose.getOrientation().inversed();
		const auto origin  = inverse.rotateVector(
			 utility::math::Vector3F(
				 { ray.origin[0], ray.origin[1], ray.origin[2] })
			 - pose.getPosition());
		const auto direction = inverse.rotateVector(utility::math::Vector3F(
			{ ray.direction[0], ray.direction[1], ray.direction[2] }));
		if (!std::isfinite(direction[2]) || std::abs(direction[2]) < 0.000001f)
			return false;
		const float t	 = -origin[2] / direction[2];
		const auto local = origin + direction * t;
		if (!std::isfinite(t) || t < 0 || local[0] < 0 || local[0] > 560
			|| !std::isfinite(local[0]) || !std::isfinite(local[1])
			|| local[1] > 0 || local[1] < -56)
			return false;
		// Events may replace the complete value before this release is
		// presented. Never index the new buffer with a previously drawn span.
		_window		   = buffer().window(524, _measure, true);
		const float x  = local[0] - 16;
		float advance  = 0;
		std::size_t at = _window.begin;
		while (at < _window.end) {
			if (at == buffer().cursor())
				advance += _measure("|");
			auto end = at + 1;
			while (end < _window.end
				   && (static_cast<unsigned char>(buffer().text()[end]) & 0xc0)
					   == 0x80)
				++end;
			const float width = _measure(
				std::string_view(buffer().text()).substr(at, end - at));
			if (x < advance + width / 2)
				break;
			advance += width;
			at = end;
		}
		buffer().place(at);
		_input.active = _target;
		return true;
	}
}	 // namespace app::ui
