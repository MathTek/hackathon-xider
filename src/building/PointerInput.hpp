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

#include <array>
#include <memory>
#include <vector>

#include <utility/event/event.hpp>
#include <utility/graphic/view.hpp>

#include "building/Annotations.hpp"

namespace app::building
{
	/** @brief Transient pointer data shared by a host and the annotation scene.
	 */
	struct PointerInput {
		bool enabled =
			false;	  ///< Queue clicks only while the scene is active.
		bool leftPressed = false;	 ///< Tracks a complete mouse click.
		bool rightPressed =
			false;	  ///< Camera dragging must not create markers.
		bool handButtonPressed =
			false;	  ///< Complete right-controller A click.
		std::array<bool, 2>
			triggerPressed {};	  ///< Controller trigger hysteresis.
		std::array<float, 2> pressPosition {};	  ///< Excludes mouse drags.
		std::vector<Ray>
			releases;	 ///< World-space selection rays, consumed next frame.
	};

	/**
	 * @brief Copy a click/trigger release into plain ray data without consuming
	 * the event.
	 * @param input The active scene's input queue.
	 * @param event The host event, still delivered to guillaume afterward.
	 * @param view The view used to render the clicked image.
	 */
	void capturePointer(PointerInput &input,
						const std::shared_ptr<utility::event::Event> &event,
						const utility::graphic::ViewF &view);
}	 // namespace app::building
