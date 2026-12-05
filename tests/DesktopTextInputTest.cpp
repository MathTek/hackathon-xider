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
#include <utility/event/keyboard_event.hpp>
#include "../platforms/desktop/TextEditingPlatform.hpp"
using Key	 = utility::event::KeyboardEvent;
using Event	 = std::shared_ptr<utility::event::Event>;
using Events = std::vector<Event>;
struct FakeBackend {
};
struct FakePlatform {
	Events movement;
	Events callbacks;
	int polls				= 0;
	virtual ~FakePlatform() = default;
	virtual Events pollEvents(FakeBackend &)
	{
		++polls;
		Events events = movement;
		events.insert(events.end(), callbacks.begin(), callbacks.end());
		callbacks.clear();
		return events;
	}
	Events getPressedMovementKeys() const
	{
		return movement;
	}
};
Event key(Key::KeyModifiers modifiers)
{
	auto event = std::make_shared<Key>();
	event->setKeycode(Key::KeyCode::Left)
		.setIsDownEvent(true)
		.setModifiers(modifiers);
	return event;
}
void require(bool ok, const char *why)
{
	if (!ok)
		throw std::runtime_error(why);
}
int main()
{
	try {
		app::ui::TextInputState input;
		input.path.set("abcdef");
		input.active = app::ui::TextTarget::FilePath;
		app::desktop::TextEditingPlatform<FakePlatform, FakeBackend> platform(
			input);
		FakeBackend backend;
		platform.movement  = { key(Key::KeyModifiers::Unknown) };
		platform.callbacks = { key(Key::KeyModifiers::Shift) };
		auto dispatch	   = [&] {
			 for (auto &event: platform.pollEvents(backend))
				 app::ui::captureTextInput(input, event);
		};
		dispatch();
		require(input.path.cursor() == 5 && input.path.selected() == "f",
				"only native Shift+Left must extend selection");
		dispatch();
		require(input.path.cursor() == 5 && input.path.selected() == "f",
				"held camera keys must not collapse text selection");
		platform.callbacks = { key(Key::KeyModifiers::Shift) };
		dispatch();
		require(input.path.cursor() == 4 && input.path.selected() == "ef",
				"native key repeat must extend selection once");
		auto localized = std::make_shared<Key>();
		localized->setKeycode(Key::KeyCode::Q)
			.setModifiers(Key::KeyModifiers::LeftGUI)
			.setIsDownEvent(true);
		app::desktop::localizeEditingShortcut(*localized, "a");
		app::ui::captureTextInput(input, localized);
		require(input.path.selected() == "abcdef",
				"Cmd+A on a French keyboard must select the complete draft");
		localized->setKeycode(Key::KeyCode::A);
		app::desktop::localizeEditingShortcut(*localized, "q");
		require(localized->getKeycode() == Key::KeyCode::Q,
				"a printed Q must not trigger the physical A shortcut");
		localized->setKeycode(Key::KeyCode::A)
			.setModifiers(Key::KeyModifiers::Unknown);
		app::desktop::localizeEditingShortcut(*localized, "q");
		require(localized->getKeycode() == Key::KeyCode::A,
				"plain keys must keep the original engine mapping");
		localized->setModifiers(static_cast<Key::KeyModifiers>(
			static_cast<unsigned>(Key::KeyModifiers::LeftCtrl)
			| static_cast<unsigned>(Key::KeyModifiers::LeftAlt)));
		app::desktop::localizeEditingShortcut(*localized, "v");
		require(localized->getKeycode() == Key::KeyCode::A,
				"AltGr text must not be reinterpreted as a clipboard shortcut");

		input.active	   = app::ui::TextTarget::None;
		const auto native  = key(Key::KeyModifiers::Unknown);
		platform.callbacks = { native };
		auto events		   = platform.pollEvents(backend);
		require(
			events.size() == 2 && events.back() == native
				&& platform.polls == 4,
			"outside editing, movement and native events must be preserved");
		std::cout << "all desktop text input checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
