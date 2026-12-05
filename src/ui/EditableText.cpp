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

#include "ui/EditableText.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace app::ui
{
	namespace
	{
		std::size_t next(std::string_view text, std::size_t at)
		{
			if (at == text.size())
				return at;
			++at;
			while (at < text.size()
				   && (static_cast<unsigned char>(text[at]) & 0xc0) == 0x80)
				++at;
			return at;
		}
		std::size_t previous(std::string_view text, std::size_t at)
		{
			if (!at)
				return 0;
			--at;
			while (at && (static_cast<unsigned char>(text[at]) & 0xc0) == 0x80)
				--at;
			return at;
		}
		std::size_t validLength(std::string_view value, std::size_t at)
		{
			const auto first = static_cast<unsigned char>(value[at]);
			if (first < 0x80)
				return first >= 0x20 && first != 0x7f ? 1 : 0;
			const std::size_t length = first >= 0xc2 && first <= 0xdf ? 2
				: first >= 0xe0 && first <= 0xef					  ? 3
				: first >= 0xf0 && first <= 0xf4					  ? 4
																	  : 0;
			if (!length || at + length > value.size())
				return 0;
			std::uint32_t cp = first
				& (length == 2		 ? 0x1fu
					   : length == 3 ? 0x0fu
									 : 0x07u);
			for (std::size_t i = 1; i < length; ++i) {
				const auto byte = static_cast<unsigned char>(value[at + i]);
				if ((byte & 0xc0) != 0x80)
					return 0;
				cp = (cp << 6) | (byte & 0x3fu);
			}
			if ((length == 2 && cp < 0x80) || (length == 3 && cp < 0x800)
				|| (length == 4 && cp < 0x10000) || cp > 0x10ffff
				|| (cp >= 0xd800 && cp <= 0xdfff) || (cp >= 0x80 && cp <= 0x9f)
				|| cp == 0x2028 || cp == 0x2029)
				return 0;
			return length;
		}
		bool valid(std::string_view value)
		{
			if (value.size() > maximumEditableBytes)
				return false;
			for (std::size_t at = 0; at < value.size();) {
				const auto length = validLength(value, at);
				if (!length)
					return false;
				at += length;
			}
			return true;
		}
		float measuredAdvance(std::string_view glyph,
							  const MeasureGlyph &measure)
		{
			const float width = measure(glyph);
			return std::isfinite(width) ? std::max(0.0f, width) : 0;
		}
	}	 // namespace
	bool EditableText::set(std::string value)
	{
		if (!valid(value))
			return false;
		_text	= std::move(value);
		_cursor = _anchor = _text.size();
		return true;
	}
	bool EditableText::insert(std::string_view value)
	{
		if (value.empty())
			return true;
		const auto first = std::min(_cursor, _anchor),
				   last	 = std::max(_cursor, _anchor);
		if (!valid(value)
			|| _text.size() - (last - first) + value.size()
				> maximumEditableBytes)
			return false;
		_text.replace(first, last - first, value);
		_cursor = _anchor = first + value.size();
		return true;
	}
	void EditableText::place(std::size_t offset, bool extend)
	{
		offset = std::min(offset, _text.size());
		while (offset && offset < _text.size()
			   && (static_cast<unsigned char>(_text[offset]) & 0xc0) == 0x80)
			--offset;
		_cursor = offset;
		if (!extend)
			_anchor = _cursor;
	}
	void EditableText::move(int direction, bool extend)
	{
		if (!direction)
			return;
		if (_cursor != _anchor && !extend) {
			place(direction < 0 ? std::min(_cursor, _anchor)
								: std::max(_cursor, _anchor));
			return;
		}
		place(direction < 0 ? previous(_text, _cursor) : next(_text, _cursor),
			  extend);
	}
	void EditableText::edge(bool end, bool extend)
	{
		place(end ? _text.size() : 0, extend);
	}
	void EditableText::erase(bool backward)
	{
		auto first = std::min(_cursor, _anchor),
			 last  = std::max(_cursor, _anchor);
		if (first == last) {
			if (backward)
				first = previous(_text, first);
			else
				last = next(_text, last);
		}
		_text.erase(first, last - first);
		_cursor = _anchor = first;
	}
	void EditableText::selectAll()
	{
		_anchor = 0;
		_cursor = _text.size();
	}
	std::string EditableText::selected() const
	{
		return _text.substr(std::min(_cursor, _anchor),
							std::max(_cursor, _anchor)
								- std::min(_cursor, _anchor));
	}
	TextWindow EditableText::window(float width, const MeasureGlyph &measure,
									bool caret) const
	{
		TextWindow result;
		result.begin = result.end = _cursor;
		const float cursorWidth	  = caret ? measuredAdvance("|", measure) : 0;
		if (!std::isfinite(width) || width < cursorWidth) {
			result.before = _cursor > 0;
			result.after  = _cursor < _text.size();
			return result;
		}
		const float budget	   = width - cursorWidth;
		const float leftBudget = _cursor == _text.size() ? budget : budget / 2;
		float used			   = 0;
		std::size_t glyphs	   = 0;
		const std::size_t leftLimit = _cursor == _text.size() ? 256 : 128;
		while (result.begin && glyphs < leftLimit) {
			const auto at	 = previous(_text, result.begin);
			const float size = measuredAdvance(
				std::string_view(_text).substr(at, result.begin - at), measure);
			if (used + size > leftBudget)
				break;
			used += size;
			++glyphs;
			result.begin = at;
		}
		while (result.end < _text.size() && glyphs < 256) {
			const auto end	 = next(_text, result.end);
			const float size = measuredAdvance(
				std::string_view(_text).substr(result.end, end - result.end),
				measure);
			if (used + size > budget)
				break;
			used += size;
			++glyphs;
			result.end = end;
		}
		while (result.begin && glyphs < 256) {
			const auto at	 = previous(_text, result.begin);
			const float size = measuredAdvance(
				std::string_view(_text).substr(at, result.begin - at), measure);
			if (used + size > budget)
				break;
			used += size;
			++glyphs;
			result.begin = at;
		}
		result.display = _text.substr(result.begin, _cursor - result.begin);
		if (caret)
			result.display += '|';
		result.display += _text.substr(_cursor, result.end - _cursor);
		result.before = result.begin > 0;
		result.after  = result.end < _text.size();
		return result;
	}
	std::vector<std::string> wrappedLines(std::string_view value, float width,
										  std::size_t maximumLines,
										  const MeasureGlyph &measure)
	{
		std::vector<std::string> result;
		if (!maximumLines || !std::isfinite(width) || width <= 0)
			return result;
		std::string clean;
		for (std::size_t at = 0; at < value.size();) {
			const auto length = validLength(value, at);
			if (length) {
				clean.append(value.substr(at, length));
				at += length;
			} else {
				clean += ' ';
				++at;
			}
		}
		std::size_t at = 0;
		while (at < clean.size() && result.size() < maximumLines) {
			const auto begin   = at;
			float used		   = 0;
			std::size_t space  = std::string::npos;
			std::size_t glyphs = 0;
			while (at < clean.size() && glyphs < 256) {
				const auto end	 = next(clean, at);
				const float size = measuredAdvance(
					std::string_view(clean).substr(at, end - at), measure);
				if (used + size > width)
					break;
				if (clean[at] == ' ')
					space = at;
				used += size;
				++glyphs;
				at = end;
			}
			if (at == begin) {
				at = next(clean, at);
				result.emplace_back("…");
				continue;
			}
			if (at < clean.size() && result.size() + 1 < maximumLines
				&& space != std::string::npos && space > begin)
				at = space + 1;
			std::string line = clean.substr(begin, at - begin);
			if (at < clean.size() && result.size() + 1 == maximumLines) {
				float room		= width - measuredAdvance("…", measure);
				float size		= 0;
				std::size_t end = 0;
				while (end < line.size()) {
					const auto following = next(line, end);
					const auto glyph =
						std::string_view(line).substr(end, following - end);
					if (size + measuredAdvance(glyph, measure) > room)
						break;
					size += measuredAdvance(glyph, measure);
					end = following;
				}
				line.resize(end);
				line += "…";
			}
			result.push_back(std::move(line));
		}
		return result;
	}
}	 // namespace app::ui
