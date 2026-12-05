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

#include "building/PointerInput.hpp"

#include <cmath>
#include <stdexcept>

#include <utility/event/hand_trigger_event.hpp>
#include <utility/event/hand_button_event.hpp>
#include <utility/event/mouse_button_event.hpp>

namespace app::building
{
	namespace
	{
		void append(PointerInput &input, const utility::graphic::RayF &ray)
		{
			if (input.releases.size() >= 16)
				return;
			const auto origin	 = ray.getOrigin();
			const auto direction = ray.getDirection();
			input.releases.push_back(
				{ { origin[0], origin[1], origin[2] },
				  { direction[0], direction[1], direction[2] } });
		}
	}	 // namespace

	void capturePointer(PointerInput &input,
						const std::shared_ptr<utility::event::Event> &event,
						const utility::graphic::ViewF &view)
	{
		if (!input.enabled || !event)
			return;
		if (const auto mouse =
				std::dynamic_pointer_cast<utility::event::MouseButtonEvent>(
					event)) {
			using Button = utility::event::MouseButtonEvent::Button;
			if (mouse->getButton() == Button::Right) {
				input.rightPressed = mouse->isButtonPressed();
				return;
			}
			if (mouse->getButton() != Button::Left)
				return;
			const auto position = mouse->getPosition();
			if (mouse->isButtonPressed()) {
				input.leftPressed	= true;
				input.pressPosition = { position[0], position[1] };
				return;
			}
			const bool clicked = input.leftPressed && !input.rightPressed
				&& std::hypot(position[0] - input.pressPosition[0],
							  position[1] - input.pressPosition[1])
					<= 8.0f;
			input.leftPressed = false;
			if (clicked) {
				try {
					append(input, view.viewPointToRay(position));
				} catch (const std::out_of_range
							 &) { /* Pointer outside the viewport. */
				}
			}
		} else if (const auto button = std::dynamic_pointer_cast<
					   utility::event::HandButtonEvent>(event)) {
			// Pinned evan leaves HandType Unknown; A identifies the right hand.
			// Report: https://github.com/etib-corp/evan/issues/213
			if (button->getButton()
				!= utility::event::HandButtonEvent::Button::A)
				return;
			const bool clicked =
				input.handButtonPressed && !button->isButtonPressed();
			input.handButtonPressed = button->isButtonPressed();
			if (clicked)
				append(input, button->getAim().toForwardRay());
		} else if (const auto trigger = std::dynamic_pointer_cast<
					   utility::event::HandTriggerEvent>(event)) {
			if (trigger->getHandType()
				== utility::event::HandEvent::HandType::Unknown)
				return;
			const std::size_t hand = trigger->getHandType()
					== utility::event::HandEvent::HandType::Right
				? 1
				: 0;
			const float value	   = trigger->getValue();
			if (value >= 0.6f)
				input.triggerPressed[hand] = true;
			else if (value <= 0.2f && input.triggerPressed[hand]) {
				input.triggerPressed[hand] = false;
				const auto aim			   = trigger->getAim();
				append(
					input,
					utility::graphic::RayF(aim.getPosition(),
										   aim.getOrientation().getForward()));
			}
		}
	}
}	 // namespace app::building
