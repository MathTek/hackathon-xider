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
#include <optional>
#include <string>
namespace app::building
{
	/** @brief Host-neutral result of a passthrough request. */
	enum class ArRequestResult { Applied, Waiting, Unavailable, Failed };
	/** @brief Actual headset capability/state and an explicit pending user
	 * request. */
	struct HeadsetMode {
		bool available = false;	   ///< Runtime reported passthrough support.
		bool active = false;	///< Runtime currently has passthrough enabled.
		std::optional<bool>
			requested;	  ///< Desired state; absent means no request.
		std::string status =
			"AR indisponible sur cet appareil";	   ///< User-facing result.
		/** @brief Reflect actual capability/state without assuming request
		 * success. */
		void observe(bool supported, bool enabled)
		{
			const bool changed =
				available != supported || active != (supported && enabled);
			available = supported;
			active	  = supported && enabled;
			if (!available) {
				requested.reset();
				status = "AR indisponible sur cet appareil";
			} else if (changed && !requested)
				status = active ? "Passthrough AR actif" : "Mode VR";
		}
		/** @brief Toggle passthrough, or cancel an outstanding enable request.
		 */
		bool toggle()
		{
			if (!available) {
				status = "AR indisponible sur cet appareil";
				return false;
			}
			const bool target = !requested.value_or(active);
			if (target == active) {
				requested.reset();
				status = active ? "Passthrough AR actif" : "Mode VR";
			} else {
				requested = target;
				status	  = target ? "Activation AR demandée"
								   : "Retour au mode VR demandé";
			}
			return true;
		}
		/** @brief Keep NotReady pending; report success or failure without
		 * blocking. */
		void resolve(ArRequestResult result)
		{
			if (result == ArRequestResult::Waiting
				|| (result == ArRequestResult::Applied && requested
					&& active != *requested)) {
				status = "En attente de la session du casque";
				return;
			}
			requested.reset();
			if (result == ArRequestResult::Unavailable) {
				available = false;
				active	  = false;
				status	  = "AR indisponible sur cet appareil";
			} else if (result == ArRequestResult::Failed)
				status = "Changement de mode AR impossible : réessaie";
			else
				status = active ? "Passthrough AR actif" : "Mode VR";
		}
	};
}	 // namespace app::building
