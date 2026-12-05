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

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <guillaume/scene.hpp>
#include <guillaume/entities/text.hpp>
#include <guillaume/entities/text_field.hpp>
#include <guillaume/entities/view.hpp>
#include <guillaume/entities/button.hpp>
#include <utility/graphic/model.hpp>

#include "building/Annotations.hpp"

namespace app::scenes
{
	class RouteVisuals;
	class RouteCamera;
	/** @brief Surface annotation tools and saved plan for the building viewer.
	 */
	class BuildingAnnotations
	{
		public:
		/** @brief Attach annotation tools to an existing scene and model
		 * viewport. */
		BuildingAnnotations(
			guillaume::Scene &scene, guillaume::LocalStorage &storage,
			std::shared_ptr<guillaume::entities::View> viewport);
		/** @brief Release the registered route visuals with this controller. */
		~BuildingAnnotations();
		/** @brief Build the toolbox; the caller includes it in the root layout.
		 */
		std::shared_ptr<guillaume::entities::View>
			buildPanel(const std::shared_ptr<guillaume::entities::View> &parent,
					   std::function<void()> openFiles = {});
		/** @brief Block a model switch if a save failed and edits would be
		 * lost. */
		bool canSwitchModel(void);
		/** @brief Snapshot the current plan for the portable file scene. */
		bool prepareFileExchange(void);
		/** @brief Keep the inspected geometry fixed until camera restoration.
		 */
		bool canChangeView(void);
		/** @brief Load the plan keyed by this model's actual geometry. */
		bool setModel(const utility::graphic::Model &model);
		/** @brief Position markers and process queued surface clicks for this
		 * view. */
		void present(const utility::graphic::PoseF &worldModel, float scale,
					 const utility::graphic::OrientationF &pageOrientation);

		private:
		enum class Mode { Select, Access, Risk, Route };
		struct Visual {
			std::uint64_t id;
			std::shared_ptr<guillaume::ecs::Entity> ring;
			std::shared_ptr<guillaume::ecs::Entity> dot;
			std::shared_ptr<guillaume::entities::Text> label;
		};

		void setMode(Mode mode);
		void select(std::uint64_t id);
		void stepSelection(int step);
		void rename(void);
		void resize(float factor);
		void erase(void);
		void save(void);
		void refresh(void);
		void rebuildMarkers(void);
		void addSelectedToRoute(void);
		void undoRoute(void);
		void clearRoute(void);
		void routeChanged(void);
		void pick(const building::Ray &worldRay,
				  const utility::graphic::PoseF &worldModel, float scale);
		building::Annotation *selected(void);

		guillaume::Scene
			&_scene;	///< Scene that owns the widgets and markers.
		guillaume::LocalStorage &_storage;	  ///< Shared plan persistence.
		std::shared_ptr<guillaume::entities::View>
			_viewport;	  ///< Pickable model area.
		std::shared_ptr<guillaume::entities::View>
			_markerOwner;	 ///< Marker ownership, without layout.
		std::shared_ptr<guillaume::entities::Text>
			_hint;	  ///< Tool instruction.
		std::shared_ptr<guillaume::entities::Text>
			_selection;	   ///< Selected item count.
		std::shared_ptr<guillaume::entities::Text>
			_radius;	///< Selected risk radius.
		std::shared_ptr<guillaume::entities::Text>
			_saveStatus;	///< Persistence result.
		std::shared_ptr<guillaume::entities::TextField>
			_name;	  ///< Name applied explicitly by the user.
		std::unique_ptr<RouteVisuals>
			_routeVisuals;	  ///< Ordered path geometry.
		std::unique_ptr<RouteCamera>
			_routeCamera;	 ///< Guided camera and toolbar.
		std::shared_ptr<guillaume::entities::Button>
			_routeAction;	 ///< Finish or follow.
		std::shared_ptr<guillaume::entities::Text>
			_routeReadout;	  ///< Route length in steps.
		std::vector<building::Triangle>
			_triangles;	   ///< Cached original surfaces.
		std::vector<Visual>
			_visuals;	 ///< Rendered entities keyed by annotation ID.
		building::InterventionPlan
			_plan;						   ///< The current editable model plan.
		building::Vec3 _localCenter {};	   ///< MeshRender bounding-box center.
		std::string _key;				   ///< Geometry-specific storage key.
		std::string
			_message;	 ///< Placement instruction or recoverable error.
		float _diagonal			= 1.0f;
		std::uint64_t _selected = 0;	///< Stable selected ID, or zero.
		Mode _mode				= Mode::Select;
		bool _dirty				= false;
		bool _readOnly			= false;
	};
}	 // namespace app::scenes
