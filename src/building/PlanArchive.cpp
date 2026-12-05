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

#include "building/PlanArchive.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <stdexcept>
namespace app::building
{
	namespace
	{
		constexpr std::size_t maximumBytes = 66 * 1024;
		constexpr std::string_view header  = "XIDER_INTERVENTION_FILE 1\n";
		bool validGeometry(std::string_view geometry)
		{
			constexpr std::string_view prefix = "geometry-v1-";
			return geometry.starts_with(prefix)
				&& geometry.size() == prefix.size() + 16
				&& std::all_of(geometry.begin() + prefix.size(), geometry.end(),
							   [](char c) {
								   return (c >= '0' && c <= '9')
									   || (c >= 'a' && c <= 'f');
							   });
		}
		std::pair<std::string_view, InterventionPlan>
			unpack(std::string_view document)
		{
			if (document.size() > maximumBytes || !document.starts_with(header))
				throw std::invalid_argument(
					"Fichier de plan invalide ou version non prise en charge");
			document.remove_prefix(header.size());
			const auto end = document.find('\n');
			if (end == std::string_view::npos
				|| !validGeometry(document.substr(0, end)))
				throw std::invalid_argument("Identité du bâtiment invalide");
			return { document.substr(0, end),
					 parsePlan(document.substr(end + 1)) };
		}
	}	 // namespace
	std::string makePlanArchive(std::string_view geometry,
								const InterventionPlan &plan)
	{
		if (!validGeometry(geometry))
			throw std::invalid_argument("Identité du bâtiment invalide");
		const auto result = std::string(header) + std::string(geometry) + "\n"
			+ serializePlan(plan);
		(void)unpack(result);
		return result;
	}
	InterventionPlan parsePlanArchive(std::string_view document,
									  std::string_view geometry, float diagonal)
	{
		auto [stored, plan] = unpack(document);
		if (!validGeometry(geometry) || stored != geometry)
			throw std::invalid_argument(
				"Ce plan appartient à un autre bâtiment");
		if (!std::isfinite(diagonal) || diagonal <= 0)
			throw std::invalid_argument("Dimensions du bâtiment invalides");
		for (const auto &marker: plan.annotations)
			if (marker.kind == AnnotationKind::Risk
				&& (marker.radius < diagonal * 0.01f
					|| marker.radius > diagonal * 0.25f))
				throw std::invalid_argument(
					"Rayon de risque incompatible avec le bâtiment");
		return plan;
	}
	std::string readPlanArchive(const std::filesystem::path &path)
	{
		if (!std::filesystem::is_regular_file(path))
			throw std::runtime_error("Choisis un fichier de plan existant");
		std::ifstream input(path, std::ios::binary | std::ios::ate);
		const auto size = input.tellg();
		if (!input || size <= 0
			|| size > static_cast<std::streamoff>(maximumBytes))
			throw std::runtime_error(
				"Fichier de plan vide, illisible ou trop volumineux");
		std::string data(static_cast<std::size_t>(size), '\0');
		input.seekg(0);
		input.read(data.data(), static_cast<std::streamsize>(data.size()));
		if (!input || input.peek() != std::char_traits<char>::eof())
			throw std::runtime_error("Lecture du plan incomplète");
		(void)unpack(data);
		return data;
	}
	void writePlanArchive(const std::filesystem::path &path,
						  std::string_view document, bool replace)
	{
		(void)unpack(document);
		if (path.empty() || path.filename().empty())
			throw std::invalid_argument("Choisis un nom de fichier");
		const auto parent = path.has_parent_path() ? path.parent_path()
												   : std::filesystem::path(".");
		std::filesystem::create_directories(parent);
		if (std::filesystem::is_symlink(path)
			|| (std::filesystem::exists(path)
				&& !std::filesystem::is_regular_file(path)))
			throw std::runtime_error(
				"La destination doit être un fichier ordinaire");
		if (std::filesystem::exists(path) && !replace)
			throw std::runtime_error(
				"Ce fichier existe déjà : confirme son remplacement");
		std::filesystem::path stage;
		const auto stamp =
			std::chrono::steady_clock::now().time_since_epoch().count();
		for (int attempt = 0; attempt < 64; ++attempt) {
			const auto candidate = parent
				/ (".xider-plan-" + std::to_string(stamp) + "-"
				   + std::to_string(attempt));
			if (std::filesystem::create_directory(candidate)) {
				stage = candidate;
				break;
			}
		}
		if (stage.empty())
			throw std::runtime_error(
				"Impossible de préparer le fichier de plan");
		bool backup = false;
		try {
			{
				std::ofstream output(stage / "new",
									 std::ios::binary | std::ios::trunc);
				output.write(document.data(),
							 static_cast<std::streamsize>(document.size()));
				output.flush();
				if (!output)
					throw std::runtime_error("Écriture du plan impossible");
				output.close();
				if (!output)
					throw std::runtime_error("Fermeture du fichier impossible");
			}
			if (std::filesystem::exists(path)) {
				if (!replace || !std::filesystem::is_regular_file(path)
					|| std::filesystem::is_symlink(path))
					throw std::runtime_error(
						"La destination a changé : réessaie l'export");
				std::filesystem::rename(path, stage / "previous");
				backup = true;
			}
			std::filesystem::rename(stage / "new", path);
		} catch (...) {
			std::error_code error;
			if (backup) {
				std::filesystem::rename(stage / "previous", path, error);
				if (error)
					throw std::runtime_error("Restauration impossible ; copie "
											 "précédente conservée dans "
											 + stage.string());
			}
			std::filesystem::remove_all(stage, error);
			throw;
		}
		std::error_code ignored;
		std::filesystem::remove_all(stage, ignored);
	}
}	 // namespace app::building
