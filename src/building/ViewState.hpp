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

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace app::building
{
	/**
	 * @brief Overview controls, independent of the model's file units.
	 */
	struct ViewState {
		float yawDegrees =
			-30.0f;	   ///< Rotation around the building's up axis.
		float pitchDegrees = 20.0f;	   ///< Tilt relative to the viewer.
		float zoom = 1.0f;	  ///< Overview magnification, between 0.5 and 1.5.
		float offsetX = 0.0f;	 ///< Horizontal offset in viewer units.
		float offsetY = 0.0f;	 ///< Vertical offset in viewer units.
		float offsetZ = 0.0f;	 ///< Depth offset in viewer units.

		/** @brief Move the overview relative to the viewer without a range
		 * limit. */
		void moveBy(float x, float y, float z)
		{
			offsetX += x;
			offsetY += y;
			offsetZ += z;
		}

		/** @brief Return the model to the centre without changing its size. */
		void recenter(void)
		{
			offsetX = offsetY = offsetZ = 0.0f;
		}

		/** @brief Turn the model without accumulating unbounded angles. */
		void turn(float degrees)
		{
			yawDegrees =
				std::fmod(yawDegrees + degrees + 540.0f, 360.0f) - 180.0f;
		}

		/** @brief Tilt the model while keeping it upright. */
		void tilt(float degrees)
		{
			pitchDegrees = std::clamp(pitchDegrees + degrees, -60.0f, 60.0f);
		}

		/** @brief Magnify the overview within a usable range. */
		void zoomBy(float factor)
		{
			zoom = std::clamp(zoom * factor, 0.5f, 1.5f);
		}

		/** @brief Restore the initial perspective, magnification and position.
		 */
		void reset(void)
		{
			*this = ViewState {};
		}

		/**
		 * @brief Fit all three dimensions inside the overview, including after
		 * rotation.
		 * @param width Model width in file units.
		 * @param height Model height in file units.
		 * @param depth Model depth in file units.
		 * @return XY fit size for guillaume's Mesh; this is not a real-world
		 * scale.
		 * @throws std::invalid_argument When dimensions are unusable.
		 */
		float fitSize(float width, float height, float depth) const
		{
			const float diagonal  = std::hypot(width, height, depth);
			const float longestXY = std::max(width, height);
			if (!std::isfinite(diagonal) || !std::isfinite(width)
				|| !std::isfinite(height) || !std::isfinite(depth)
				|| width < 0.0f || height < 0.0f || depth < 0.0f
				|| diagonal <= 0.0f || longestXY <= 0.0f) {
				throw std::invalid_argument("The model has invalid dimensions");
			}
			return 100.0f * zoom * (longestXY / diagonal);
		}

		/**
		 * @brief Anchor the mesh around a fixed viewport centre, ahead of the
		 * page.
		 * @param width Model width in file units.
		 * @param height Model height in file units.
		 * @param depth Model depth in file units.
		 * @param forward Forward axis after rotating the mesh.
		 * @param pageForward Forward axis of the page facing the user.
		 * @return Offset from viewport centre to the mesh's top-left anchor.
		 * @note Compensates the rotated depth offset applied by pinned
		 * MeshRender.
		 */
		std::array<float, 3>
			meshOffset(float width, float height, float depth,
					   const std::array<float, 3> &forward,
					   const std::array<float, 3> &pageForward) const
		{
			const float scale =
				fitSize(width, height, depth) / std::max(width, height);
			const float radius =
				std::hypot(width, height, depth) * scale / 2.0f;
			const float depthOffset = depth * scale / 2.0f + 1.0f;
			std::array<float, 3> offset { -width * scale / 2.0f,
										  height * scale / 2.0f, 0.0f };
			for (std::size_t axis = 0; axis < 3; ++axis) {
				offset[axis] += forward[axis] * depthOffset
					- pageForward[axis] * (radius + 1.0f);
			}
			return offset;
		}
	};
}	 // namespace app::building
