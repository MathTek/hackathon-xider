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
#include <cstddef>
#include <optional>
#include "building/Annotations.hpp"

namespace app::building
{
	/// Height of the guided toolbar, including a complete short instruction.
	inline constexpr float cameraTourHudHeight = 162;

	/** @brief A world-space camera pose, without an engine or scripting
	 * binding. */
	struct CameraPose {
		Vec3 position {};	 ///< World-space eye position.
		std::array<float, 4> orientation {
			0, 0, 0, 1
		};	  ///< Unit quaternion in XYZW order.
	};
	/** @brief The host's current view and projection limits. */
	struct CameraFrame {
		CameraPose pose;					  ///< Latest rendered pose.
		float verticalFov	= 1.57079633f;	  ///< Vertical angle in radians.
		float horizontalFov = 2.024394f;	  ///< Horizontal angle in radians.
		float nearPlane		= 1;			  ///< Near clipping distance.
		float farPlane		= 4000;			  ///< Far clipping distance.
	};
	/** @brief Place the floating toolbar inside the projection's lower quarter.
	 */
	std::optional<float> cameraHudDistance(const CameraFrame &frame,
										   float width, float height);
	/** @brief Frame a surface point from its normal with a stable viewing up
	 * axis. */
	std::optional<CameraPose> focusCamera(const Vec3 &point, const Vec3 &normal,
										  const Vec3 &up, float modelDiagonal,
										  const CameraFrame &frame);
	/** @brief Transient step navigation and smooth desktop camera restoration.
	 */
	class CameraTour
	{
		public:
		/** @brief Declare whether the host supports programmatic inspection
		 * views. */
		void setSupported(bool supported);
		/** @brief Accept finite host camera/lens data; invalid input leaves it
		 * intact. */
		bool observe(const CameraFrame &frame);
		/** @brief Start a nonempty route at P1 and preserve the original pose.
		 */
		bool start(std::size_t count);
		/** @brief Change the target step within bounds; preserve the original
		 * pose. */
		bool move(int delta);
		/** @brief Queue the selected step's finite world-space focus pose. */
		bool focus(const CameraPose &pose);
		/** @brief Smoothly restore the saved pose and release the guided view.
		 */
		bool stop(void);
		/** @brief Request immediate restoration after scene teardown. */
		void cancel(void);
		/** @brief Advance at most 100 ms; return a pose only while applying
		 * motion. */
		std::optional<CameraPose> advance(double deltaSeconds);
		/** @brief Whether the active host offers camera guidance. */
		bool supported(void) const;
		/** @brief Whether a valid host view has been observed. */
		bool hasFrame(void) const;
		/** @brief Whether the route is being inspected. */
		bool active(void) const;
		/** @brief Whether guided motion or restoration owns the camera. */
		bool busy(void) const;
		/** @brief Whether the selected step needs a new world-space target. */
		bool needsFocus(void) const;
		/** @brief Zero-based current route point. */
		std::size_t step(void) const;
		/** @brief Current route length. */
		std::size_t count(void) const;
		/** @brief Last observed or applied camera frame. */
		const CameraFrame &frame(void) const;

		private:
		bool _supported	  = false;	  ///< Host capability.
		bool _hasFrame	  = false;	  ///< Projection data is valid.
		bool _active	  = false;	  ///< Following a route.
		bool _returning	  = false;	  ///< Restoring the original pose.
		bool _needsFocus  = false;	  ///< Route index or lens changed.
		bool _snap		  = false;	  ///< Teardown restores on the next update.
		std::size_t _step = 0;		  ///< Selected route point.
		std::size_t _count = 0;		  ///< Bounded route length.
		CameraFrame _frame;			  ///< Latest view/lens data.
		CameraPose _from;			  ///< Beginning of the current eased move.
		std::optional<CameraPose> _saved;	 ///< Pose before starting the tour.
		std::optional<CameraPose>
			_target;			///< Requested focus or return pose.
		double _elapsed = 0;	///< Seconds spent on the current move.
	};
}	 // namespace app::building
