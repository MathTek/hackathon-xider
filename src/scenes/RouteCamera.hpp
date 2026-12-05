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
#include <functional>
#include <memory>
#include <string>
#include <guillaume/scene.hpp>
#include <guillaume/entities/view.hpp>
#include <guillaume/entities/text.hpp>
#include "building/CameraTour.hpp"

namespace app::scenes
{
	/** @brief Route focus requests and a camera-relative inspection toolbar. */
	class RouteCamera
	{
		public:
		/** @brief Keep the shared plan and attach a layout-independent overlay
		 * owner. */
		RouteCamera(guillaume::Scene &scene,
					const std::shared_ptr<guillaume::entities::View> &parent,
					const building::InterventionPlan &plan,
					std::function<void(const std::string &)> feedback,
					std::function<void()> onStart,
					std::function<void(std::uint64_t)> onSelect,
					std::function<void(std::size_t)> onComplete);
		/** @brief Restore the camera if its scene is destroyed during a tour.
		 */
		~RouteCamera();
		/** @brief Begin inspection from the first route point. */
		void start(void);
		/** @brief Consume clicks on the toolbar as it was actually drawn. */
		bool handlePointer(const building::Ray &ray);
		/** @brief Resolve the selected route anchor and follow the current
		 * camera. */
		void present(const utility::graphic::PoseF &worldModel,
					 const building::Vec3 &localCenter, float scale,
					 float diagonal,
					 const utility::graphic::OrientationF &pageOrientation);

		private:
		void buildHud(void);
		void clearHud(void);
		guillaume::Scene &_scene;	 ///< Component registry owner.
		const building::InterventionPlan
			&_plan;	   ///< Stable plan object, read-only.
		std::function<void(const std::string &)>
			_feedback;					   ///< Editor instruction.
		std::function<void()> _onStart;	   ///< Stop placement before following.
		std::function<void(std::uint64_t)>
			_onSelect;	  ///< Highlight referenced markers.
		std::shared_ptr<guillaume::entities::View>
			_owner;	   ///< No layout children.
		std::shared_ptr<guillaume::entities::View>
			_panel;	   ///< Floating background.
		std::shared_ptr<guillaume::entities::Text>
			_title;	   ///< Current step and name.
		std::array<std::shared_ptr<guillaume::entities::View>, 4>
			_tiles;	   ///< Previous/next/quit hit regions.
		std::array<std::shared_ptr<guillaume::entities::Text>, 4>
			_labels;	///< Visible control labels.
		std::array<std::shared_ptr<guillaume::entities::Text>, 5>
			_notes;	   ///< Separate UTF-8 lines; the renderer has no newline
					   ///< layout.
		std::function<void(std::size_t)>
			_onComplete;	///< Persist deliberate validation.
		building::CameraFrame
			_drawnFrame;		///< View used for the last submitted HUD.
		float _distance = 0;	///< Last HUD depth for hit testing.
		float _top		= 0;	///< Last HUD top edge in camera coordinates.
	};
}	 // namespace app::scenes
