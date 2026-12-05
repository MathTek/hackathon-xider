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
#include <functional>
#include <string>
#include <string_view>
#include <vector>
namespace app::ui
{
	/// Maximum draft size; oversize edits leave the prior text intact.
	inline constexpr std::size_t maximumEditableBytes = 32768;
	/// Advance of a UTF-8 glyph, measured with the displayed font.
	using MeasureGlyph = std::function<float(std::string_view)>;
	/** @brief A display-only window into canonical text. */
	struct TextWindow {
		std::size_t begin = 0;	  ///< First visible byte boundary.
		std::size_t end	  = 0;	  ///< Last visible byte boundary.
		std::string display;	  ///< Slice plus optional visual caret.
		bool before = false;	  ///< A prefix is outside the visible window.
		bool after	= false;	  ///< A suffix is outside the visible window.
	};
	/** @brief UTF-8 single-line editing independent of the rendered substring.
	 */
	class EditableText
	{
		public:
		/// Replace the value and move to its end; reject malformed/oversize
		/// text.
		bool set(std::string value);
		/// Insert at the cursor, replacing a selection atomically.
		bool insert(std::string_view value);
		/// Move by one code point, optionally extending the selection.
		void move(int direction, bool extend = false);
		/// Move to the first or last byte boundary.
		void edge(bool end, bool extend = false);
		/// Place the cursor at/before a byte offset on a code point boundary.
		void place(std::size_t offset, bool extend = false);
		/// Delete a selection, or the preceding/following code point.
		void erase(bool backward);
		/// Select the entire canonical value.
		void selectAll();
		/// Full value for persistence and clipboard operations.
		const std::string &text() const
		{
			return _text;
		}
		/// Current byte cursor, always on a valid boundary.
		std::size_t cursor() const
		{
			return _cursor;
		}
		/// Selected canonical substring.
		std::string selected() const;
		/// Measured view around the cursor; never modifies canonical text.
		TextWindow window(float width, const MeasureGlyph &measure,
						  bool caret = true) const;

		private:
		std::string _text;			///< Canonical single-line UTF-8.
		std::size_t _cursor = 0;	///< Byte boundary at the active end.
		std::size_t _anchor = 0;	///< Byte boundary at the selection anchor.
	};
	/// Render bounded separate lines; ellipsis is display-only when truncated.
	std::vector<std::string> wrappedLines(std::string_view value, float width,
										  std::size_t maximumLines,
										  const MeasureGlyph &measure);
}	 // namespace app::ui
