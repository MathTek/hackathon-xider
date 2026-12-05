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
#include <guillaume/scene.hpp>
#include <guillaume/entities/view.hpp>
#include <guillaume/entities/text.hpp>
#include "building/Annotations.hpp"

namespace app::scenes
{
	/** @brief Blue ordered route geometry owned by the shared building
	 * viewport. */
	class RouteVisuals
	{
		public:
		/** @brief Register a layout-independent route layer in the model
		 * viewport. */
		RouteVisuals(
			guillaume::Scene &scene,
			const std::shared_ptr<guillaume::entities::View> &viewport);
		/** @brief Rebuild the bounded collection of route points and strokes.
		 */
		void rebuild(const building::InterventionPlan &plan);
		/** @brief Follow the model transform without changing stored route
		 * coordinates. */
		void present(const building::InterventionPlan &plan,
					 const utility::graphic::PoseF &worldModel,
					 const building::Vec3 &localCenter, float scale,
					 const utility::graphic::OrientationF &pageOrientation);

		private:
		struct Node {
			std::shared_ptr<guillaume::ecs::Entity>
				dot;	///< Visible surface step.
			std::shared_ptr<guillaume::entities::Text>
				label;	  ///< P1, P2, ...
		};
		guillaume::Scene &_scene;	 ///< Component registry owner.
		std::shared_ptr<guillaume::entities::View>
			_owner;					 ///< No layout children.
		std::vector<Node> _nodes;	 ///< Ordered blue markers.
		std::vector<std::array<std::shared_ptr<guillaume::ecs::Entity>, 3>>
			_legs;	  ///< Stroke and direction chevron per segment.
	};
}	 // namespace app::scenes
