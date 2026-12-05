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
#include <filesystem>
#include <optional>
#include <guillaume/entities/button.hpp>
#include "building/Annotations.hpp"
#include <guillaume/scene.hpp>
#include <guillaume/entities/view.hpp>
#include <guillaume/entities/text.hpp>
#include <guillaume/entities/text_field.hpp>
#include <guillaume/entities/dialog.hpp>
#include "ui/BoundedTextField.hpp"
namespace app::scenes
{
	/** @brief Export and validate a replacement plan before returning to its
	 * model. */
	class InterventionPlanScene: public guillaume::Scene
	{
		public:
		using guillaume::Scene::Scene;
		/** @brief Clear scene-owned widgets and input state. */
		~InterventionPlanScene() override;
		/** @brief Build the file workflow for the viewer's plan snapshot. */
		void onEnter() override;
		/** @brief Release widgets without discarding a confirmed pending
		 * import. */
		void onExit() override;

		private:
		void exportPlan(bool replace);
		void importPlan();
		void confirm();
		bool captureInstruction();
		void showStep();
		void moveStep(int delta);
		void completeStep();
		void returnToViewer();
		void present();
		void buildBody();
		void buildFiles();
		void buildInstructions();
		enum class Tab { Files, Instructions };
		Tab _tab = Tab::Files;	  ///< Visible panel.
		std::optional<Tab>
			_requestedTab;	  ///< Deferred until outside UI callbacks.
		std::shared_ptr<guillaume::entities::Text>
			_title;	   ///< Current panel title.
		std::shared_ptr<guillaume::entities::View>
			_body;	  ///< Fixed-height content.
		std::shared_ptr<guillaume::entities::Button>
			_fileTab;	 ///< File tab action.
		std::shared_ptr<guillaume::entities::Button>
			_instructionTab;	///< Note tab action.
		std::unique_ptr<ui::WrappedText>
			_preview;	 ///< Full bounded note preview.

		building::InterventionPlan
			_draft;				  ///< Editable copy before returning.
		std::size_t _step = 0;	  ///< Bounded selected route step.
		bool _changed = false;	  ///< Applied edits need persistence on return.
		bool _hasPlan = false;	  ///< Snapshot was parsed successfully.
		std::unique_ptr<ui::BoundedTextField>
			_instruction;	 ///< Step instruction.
		std::unique_ptr<ui::WrappedText>
			_stepStatus;	///< Step and completion.
		std::shared_ptr<guillaume::entities::Button>
			_complete;	  ///< Explicit step validation.

		std::shared_ptr<guillaume::entities::View> _page;	 ///< Root column.
		std::unique_ptr<ui::BoundedTextField> _path;	///< User-chosen file.
		std::unique_ptr<ui::WrappedText> _status;		///< Local result.
		std::shared_ptr<guillaume::entities::Dialog>
			_confirmation;		   ///< Explicit replacement.
		std::string _candidate;	   ///< Validated preview, no writes yet.
		std::filesystem::path
			_exportPath;	///< Freeze the confirmed export target.
	};
}	 // namespace app::scenes
