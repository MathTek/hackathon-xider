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

#include "ui/TextInput.hpp"
#include <utility/event/keyboard_event.hpp>
#include <utility/event/mouse_button_event.hpp>
#include <utility/event/text_input_event.hpp>
namespace app::ui
{
	EditableText *TextInputState::current()
	{
		if (active == TextTarget::FilePath)
			return &path;
		if (active == TextTarget::Instruction)
			return &instruction;
		return nullptr;
	}
	bool captureTextInput(TextInputState &state,
						  const std::shared_ptr<utility::event::Event> &event,
						  const Clipboard &clipboard)
	{
		using Key  = utility::event::KeyboardEvent;
		using Code = Key::KeyCode;
		using Mod  = Key::KeyModifiers;
		if (const auto mouse =
				std::dynamic_pointer_cast<utility::event::MouseButtonEvent>(
					event);
			mouse
			&& mouse->getButton()
				== utility::event::MouseButtonEvent::Button::Left
			&& mouse->isButtonPressed()) {
			state.active	   = TextTarget::None;
			state.shortcutDown = false;
			return false;
		}
		auto *buffer = state.current();
		if (!buffer)
			return false;
		if (const auto text =
				std::dynamic_pointer_cast<utility::event::TextInputEvent>(
					event)) {
			if (!state.shortcutDown) {
				state.feedback = buffer->insert(text->getText())
					? ""
					: "Saisie refusée : texte invalide ou trop long";
			}
			return true;
		}
		const auto key = std::dynamic_pointer_cast<Key>(event);
		if (!key)
			return false;
		const bool command = key->isModifierSet(Mod::Gui)
			|| (key->isModifierSet(Mod::Ctrl) && !key->isModifierSet(Mod::Alt)
				&& !key->isModifierSet(Mod::AltGr));
		state.shortcutDown = command;
		if (!key->getIsDownEvent())
			return false;
		const bool extend = key->isModifierSet(Mod::Shift);
		const auto code	  = key->getKeycode();
		if (command) {
			if (code == Code::A) {
				buffer->selectAll();
				state.feedback.clear();
				return true;
			}
			if (code == Code::C || code == Code::X) {
				const auto selection = buffer->selected();
				if (selection.empty())
					return true;
				if (clipboard.write && !clipboard.write(selection)) {
					state.feedback = "Copie impossible ; le texte est conservé";
					return true;
				}
				state.clipboard = selection;
				if (code == Code::X)
					buffer->erase(true);
				state.feedback.clear();
				return true;
			}
			if (code == Code::V) {
				const auto value =
					clipboard.read ? clipboard.read() : state.clipboard;
				if (!value)
					state.feedback = "Presse-papiers texte indisponible";
				else
					state.feedback = buffer->insert(*value)
						? ""
						: "Collage refusé : texte invalide ou trop long";
				return true;
			}
		}
		switch (code) {
			case Code::Left:
				if (key->isModifierSet(Mod::Gui))
					buffer->edge(false, extend);
				else
					buffer->move(-1, extend);
				break;
			case Code::Right:
				if (key->isModifierSet(Mod::Gui))
					buffer->edge(true, extend);
				else
					buffer->move(1, extend);
				break;
			case Code::Home:
				buffer->edge(false, extend);
				break;
			case Code::End:
				buffer->edge(true, extend);
				break;
			case Code::Backspace:
				buffer->erase(true);
				break;
			case Code::Delete:
				buffer->erase(false);
				break;
			default:
				return false;
		}
		state.feedback.clear();
		return true;
	}
}	 // namespace app::ui
