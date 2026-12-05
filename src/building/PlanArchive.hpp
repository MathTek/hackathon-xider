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
#include <string>
#include <string_view>
#include "building/Annotations.hpp"
namespace app::building
{
	/// Bounded payload plus the small versioned geometry envelope.
	inline constexpr std::size_t maximumPlanArchiveBytes =
		maximumPlanBytes + 1024;

	/** @brief Package one plan with its exact model geometry identity. */
	std::string makePlanArchive(std::string_view geometry,
								const InterventionPlan &plan);
	/** @brief Validate a bounded portable document before replacing any local
	 * plan. */
	InterventionPlan parsePlanArchive(std::string_view document,
									  std::string_view geometry,
									  float modelDiagonal);
	/** @brief Read at most 129 KiB from a regular plan file. */
	std::string readPlanArchive(const std::filesystem::path &path);
	/** @brief Write through staging and preserve an existing file unless
	 * replacement is explicit. */
	void writePlanArchive(const std::filesystem::path &path,
						  std::string_view document, bool replace = false);
}	 // namespace app::building
