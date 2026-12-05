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

#include <iostream>
#include <stdexcept>
#include "ui/EditableText.hpp"
#include "ui/TextInput.hpp"
#include <utility/event/keyboard_event.hpp>
#include <utility/event/text_input_event.hpp>
using namespace app::ui;
void require(bool ok, const char *why)
{
	if (!ok)
		throw std::runtime_error(why);
}
int main()
{
	try {
		EditableText value;
		require(value.set("0123456789"), "initial value rejected");
		const MeasureGlyph mono = [](std::string_view) {
			return 10.0f;
		};
		auto view = value.window(50, mono);
		require(view.display == "6789|" && view.before && !view.after,
				"the end of long text must fit without shortening its value");
		value.edge(false);
		view = value.window(50, mono);
		require(view.display == "|0123" && !view.before && view.after,
				"Home must reveal the hidden beginning");
		require(value.text() == "0123456789",
				"scrolling modified the canonical value");
		value.set("accès.obj");
		value.edge(false);
		value.move(1);
		value.insert("é");
		require(value.text() == "aéccès.obj" && value.cursor() == 3,
				"insertion must use the UTF-8 cursor rather than append");
		value.place(2);
		require(value.cursor() == 1,
				"a cursor must not split an accented code point");
		value.move(1, true);
		value.move(1, true);
		require(value.selected() == "éc",
				"selection must preserve complete UTF-8");
		value.insert("X");
		require(value.text() == "aXcès.obj",
				"replacement corrupted hidden text");
		value.set("é🙂a");
		value.place(6);
		value.erase(true);
		require(value.text() == "éa" && value.cursor() == 2,
				"Backspace must remove one complete multibyte character");
		value.erase(false);
		require(value.text() == "é", "Delete must act at the cursor");
		const auto previous = value.text();
		require(!value.insert(std::string(1, '\xff'))
					&& !value.insert("line\nnext")
					&& !value.insert(std::string(maximumEditableBytes, 'W'))
					&& value.text() == previous,
				"invalid edits must leave prior text intact");
		value.selectAll();
		value.insert("nouveau.xiderplan");
		require(value.text() == "nouveau.xiderplan",
				"Select all must include hidden text");
		const auto lines = wrappedLines(std::string(120, 'W'), 50, 3, mono);
		require(lines.size() == 3 && lines[0] == "WWWWW" && lines[1] == "WWWWW"
					&& lines[2] == "WWWW…",
				"feedback must truncate visibly inside its budget");
		const auto utf8 = wrappedLines("é🙂abc", 20, 3, mono);
		require(utf8 == std::vector<std::string> { "é🙂", "ab", "c" },
				"wrapped preview must preserve UTF-8 boundaries");
		value.set(std::string(1000, 'W'));
		const auto missing = value.window(50, [](std::string_view) {
			return 0.0f;
		});
		require(
			missing.display.size() <= 257 && missing.before
				&& value.text().size() == 1000,
			"missing glyph metrics must not create an unbounded renderable");
		TextInputState input;
		input.path.set("/très/long/plan.xiderplan");
		input.active = TextTarget::FilePath;
		using Key	 = utility::event::KeyboardEvent;
		auto key	 = [&](Key::KeyCode code,
					   Key::KeyModifiers modifiers =
						   Key::KeyModifiers::Unknown) {
			auto event = std::make_shared<Key>();
			event->setKeycode(code).setModifiers(modifiers).setIsDownEvent(
				true);
			return captureTextInput(input, event);
		};
		auto commit = [&](const std::string &text) {
			auto event = std::make_shared<utility::event::TextInputEvent>();
			event->setText(text);
			return captureTextInput(input, event);
		};
		require(key(Key::KeyCode::Home) && commit("é"),
				"focused input must be consumed");
		require(input.path.text() == "é/très/long/plan.xiderplan",
				"events must insert at the canonical cursor");
		key(Key::KeyCode::A, Key::KeyModifiers::LeftGUI);
		std::string clipboardText;
		Clipboard clipboard { [&]() -> std::optional<std::string> {
								 return clipboardText;
							 },
							  [&](const std::string &text) {
								  clipboardText = text;
								  return true;
							  } };
		auto copy = std::make_shared<Key>();
		copy->setKeycode(Key::KeyCode::C)
			.setIsDownEvent(true)
			.setModifiers(Key::KeyModifiers::LeftGUI);
		require(captureTextInput(input, copy, clipboard)
					&& clipboardText == "é/très/long/plan.xiderplan",
				"copy must include the hidden prefix");
		input.active = TextTarget::Instruction;
		auto paste	 = std::make_shared<Key>();
		paste->setKeycode(Key::KeyCode::V)
			.setIsDownEvent(true)
			.setModifiers(Key::KeyModifiers::LeftCtrl);
		require(captureTextInput(input, paste, clipboard)
					&& input.instruction.text() == clipboardText,
				"paste must use the active target");
		input.instruction.selectAll();
		auto cut = std::make_shared<Key>();
		cut->setKeycode(Key::KeyCode::X)
			.setIsDownEvent(true)
			.setModifiers(Key::KeyModifiers::LeftGUI);
		Clipboard failing { clipboard.read, [](const std::string &) {
							   return false;
						   } };
		require(captureTextInput(input, cut, failing)
					&& input.instruction.text() == clipboardText
					&& input.instruction.selected() == clipboardText,
				"a failed clipboard write must preserve the cut selection");
		input.instruction.edge(true);
		auto altGr = std::make_shared<Key>();
		altGr->setKeycode(Key::KeyCode::E)
			.setIsDownEvent(true)
			.setModifiers(static_cast<Key::KeyModifiers>(
				static_cast<unsigned>(Key::KeyModifiers::LeftCtrl)
				| static_cast<unsigned>(Key::KeyModifiers::RightAlt)));
		captureTextInput(input, altGr);
		commit("€");
		require(input.instruction.text() == clipboardText + "€",
				"AltGr text must not be swallowed as a shortcut");
		input.active = TextTarget::None;
		require(!commit("x") && input.path.text() == clipboardText,
				"inactive scene must not capture or mutate text");
		std::cout << "all bounded text checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
