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
#include <utility>
#include <vector>
#include <cstddef>
#include <string_view>
#include <utility/event/keyboard_event.hpp>
#include "ui/TextInput.hpp"

namespace app::desktop
{
	/// Match standard editing shortcuts to the printed letter of a native key.
	inline void localizeEditingShortcut(utility::event::KeyboardEvent &event,
										std::string_view keyName)
	{
		using Key			= utility::event::KeyboardEvent;
		using Mod			= Key::KeyModifiers;
		const bool shortcut = event.isModifierSet(Mod::Gui)
			|| (event.isModifierSet(Mod::Ctrl) && !event.isModifierSet(Mod::Alt)
				&& !event.isModifierSet(Mod::AltGr));
		if (!shortcut || keyName.size() != 1)
			return;
		const char letter = keyName[0];
		if (letter >= 'a' && letter <= 'z')
			event.setKeycode(static_cast<Key::KeyCode>('A' + letter - 'a'));
		else if (letter >= 'A' && letter <= 'Z')
			event.setKeycode(static_cast<Key::KeyCode>(letter));
	}

	/// Preserve native text key repeats while the pinned platform also polls
	/// camera keys.
	template<class Base, class Backend> class TextEditingPlatform: public Base
	{
		public:
		template<class... Args>
		explicit TextEditingPlatform(ui::TextInputState &input, Args &&...args)
			: Base(std::forward<Args>(args)...)
			, _input(input)
		{
		}

		/// Return native callbacks only while a text editor owns keyboard
		/// input.
		std::vector<std::shared_ptr<utility::event::Event>>
			pollEvents(Backend &backend) override
		{
			auto events = Base::pollEvents(backend);
			if (_input.active != ui::TextTarget::None) {
				// Pinned evan prepends one event per held camera key before
				// native callbacks. GLFW key state stays unchanged until the
				// next poll; preserve callback repeats and modifiers rather
				// than treating that prefix as text navigation.
				const auto count = this->getPressedMovementKeys().size();
				if (count <= events.size())
					events.erase(events.begin(),
								 events.begin()
									 + static_cast<std::ptrdiff_t>(count));
			}
			return events;
		}

		private:
		ui::TextInputState &_input;
	};
}	 // namespace app::desktop
