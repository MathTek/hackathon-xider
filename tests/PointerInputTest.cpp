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
#include <memory>

#include <utility/event/hand_trigger_event.hpp>
#include <utility/event/hand_button_event.hpp>
#include <utility/event/mouse_button_event.hpp>
#include "building/PointerInput.hpp"

int main(void)
{
	using utility::event::MouseButtonEvent;
	app::building::PointerInput input;
	utility::graphic::ViewF view;
	view.setPerspective(1.0f, 1.0f);
	view.setViewportSize(utility::math::Vector2F({ 100.0f, 100.0f }));
	auto event = std::make_shared<MouseButtonEvent>();
	event->setButton(MouseButtonEvent::Button::Left)
		.setPosition(utility::math::Vector2F({ 50.0f, 50.0f }));
	event->setPressed(true);
	app::building::capturePointer(input, event, view);
	event->setPressed(false);
	app::building::capturePointer(input, event, view);
	if (!input.releases.empty())
		return 1;
	input.enabled = true;
	event->setPressed(true);
	app::building::capturePointer(input, event, view);
	event->setPressed(false);
	app::building::capturePointer(input, event, view);
	if (input.releases.size() != 1 || input.releases[0].direction[2] >= 0.0f)
		return 2;
	input.releases.clear();
	// A release without a prior press, or a right-button drag, is not a
	// placement.
	app::building::capturePointer(input, event, view);
	event->setButton(MouseButtonEvent::Button::Right).setPressed(true);
	app::building::capturePointer(input, event, view);
	event->setPressed(false);
	app::building::capturePointer(input, event, view);
	if (!input.releases.empty())
		return 3;
	// Dragging beyond the click tolerance must not accidentally place a marker.
	event->setButton(MouseButtonEvent::Button::Left).setPressed(true);
	app::building::capturePointer(input, event, view);
	event->setPosition(utility::math::Vector2F({ 80.0f, 80.0f }))
		.setPressed(false);
	app::building::capturePointer(input, event, view);
	if (!input.releases.empty())
		return 4;
	auto trigger = std::make_shared<utility::event::HandTriggerEvent>();
	trigger->setHandType(utility::event::HandEvent::HandType::Left);
	trigger->setValue(1.0f);
	app::building::capturePointer(input, trigger, view);
	trigger->setValue(0.0f);
	app::building::capturePointer(input, trigger, view);
	app::building::capturePointer(input, trigger, view);
	if (input.releases.size() != 1)
		return 5;
	input.releases.clear();
	// The pinned Quest backend emits A button events, rather than triggers.
	auto button = std::make_shared<utility::event::HandButtonEvent>();
	// The backend leaves the hand type Unknown on its button events.
	button->setButton(utility::event::HandButtonEvent::Button::A)
		.setButtonPressed(true);
	app::building::capturePointer(input, button, view);
	button->setButtonPressed(false);
	app::building::capturePointer(input, button, view);
	app::building::capturePointer(input, button, view);
	if (input.releases.size() != 1)
		return 6;
	std::cout << "all pointer relay checks passed\n";
}
