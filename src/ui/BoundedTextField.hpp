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

#pragma once
#include <memory>
#include <guillaume/entities/text_field.hpp>
#include <guillaume/entities/text.hpp>
#include <guillaume/entities/view.hpp>
#include <guillaume/scene.hpp>
#include "building/Annotations.hpp"
#include "ui/TextInput.hpp"
namespace app::ui
{
	/// Make a cached glyph measurer matching the pinned renderer's font
	/// metrics.
	MeasureGlyph glyphMeasurer(
		const std::shared_ptr<utility::RessourceProvider> &resources,
		guillaume::theme::TypeRole role);
	/** @brief Separate text entities for bounded status and preview lines. */
	class WrappedText
	{
		public:
		/// Build a fixed-width column; its text never changes its width.
		WrappedText(
			guillaume::Scene &scene,
			const std::shared_ptr<guillaume::entities::View> &parent,
			float width, std::size_t maximumLines,
			const std::shared_ptr<utility::RessourceProvider> &resources);
		/// Set display text, with an explicit ellipsis for overflow.
		void set(std::string_view value);
		/// Root container to include in a parent's layout.
		std::shared_ptr<guillaume::entities::View> view() const
		{
			return _view;
		}

		private:
		std::shared_ptr<guillaume::entities::View>
			_view;	  ///< Bounded column.
		std::vector<std::shared_ptr<guillaume::entities::Text>>
			_lines;				  ///< Rendered lines.
		MeasureGlyph _measure;	  ///< BodySmall metrics.
		float _width;			  ///< Content budget in dp.
	};
	/** @brief Focusable guillaume field showing a bounded canonical-text
	 * window. */
	class BoundedTextField
	{
		public:
		/// Build a 560dp field backed by a plain context buffer.
		BoundedTextField(
			guillaume::Scene &scene,
			const std::shared_ptr<guillaume::entities::View> &parent,
			TextInputState &input, TextTarget target, const std::string &label,
			const std::shared_ptr<utility::RessourceProvider> &resources);
		/// Recompute the visible slice and editing hints.
		void present();
		/// Place the cursor from a release on the visible field.
		bool pick(const building::Ray &ray);
		/// Enable or disable editing, releasing stale ownership immediately.
		void setEnabled(bool enabled);
		/// Root container to include in a parent's layout.
		std::shared_ptr<guillaume::entities::View> view() const
		{
			return _view;
		}

		private:
		EditableText &buffer();
		guillaume::Scene &_scene;	 ///< Component registry owner.
		TextInputState &_input;		 ///< Context-owned canonical state.
		TextTarget _target;			 ///< Buffer this field represents.
		std::shared_ptr<guillaume::entities::View>
			_view;	  ///< Fixed-width column.
		std::shared_ptr<guillaume::entities::TextField>
			_field;	   ///< Bounded display/focus.
		std::shared_ptr<guillaume::entities::Text>
			_hint;				  ///< Selection/hidden-text hint.
		MeasureGlyph _measure;	  ///< BodyLarge metrics.
		TextWindow _window;		  ///< Slice used for the last displayed frame.
		bool _enabled =
			true;	 ///< Reject stale pointer ownership while disabled.
	};
}	 // namespace app::ui
