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
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace app::building
{
	/// Maximum serialized payload, including escaped labels and instructions.
	inline constexpr std::size_t maximumPlanBytes = 128 * 1024;

	/// A model-space point, direction or unit normal.
	using Vec3 = std::array<float, 3>;

	/** @brief A ray used to pick the nearest building surface. */
	struct Ray {
		Vec3 origin;
		Vec3 direction;
	};

	/** @brief A triangle in original model coordinates. */
	struct Triangle {
		Vec3 a;
		Vec3 b;
		Vec3 c;
	};

	/** @brief The closest surface hit, with its normal facing the ray origin.
	 */
	struct SurfaceHit {
		Vec3 point;
		Vec3 normal;
		float distance;
	};

	/// The two intervention annotations supported by the viewer.
	enum class AnnotationKind { Access, Risk };

	/** @brief A labelled annotation anchored in original model coordinates. */
	struct Annotation {
		std::uint64_t id;
		AnnotationKind kind;
		Vec3 point;
		Vec3 normal;
		float radius;	 ///< Risk radius in model units; zero for an access.
		std::string name;
	};

	/** @brief A route step: a stable annotation reference, or a surface
	 * waypoint. */
	struct RoutePoint {
		std::uint64_t annotationId =
			0;			  ///< Nonzero references an access or risk.
		Vec3 point {};	  ///< Original coordinates, used only for a free
						  ///< waypoint.
		Vec3 normal { 0, 0,
					  1 };	  ///< Unit surface normal for a free waypoint.
		std::string instruction {};	   ///< Optional short step instruction.
		bool completed =
			false;	  ///< Explicit user completion, per ordered step.
	};

	/** @brief A plan belonging to one geometry fingerprint. */
	struct InterventionPlan {
		std::uint64_t nextId = 1;
		std::vector<Annotation> annotations;
		std::vector<RoutePoint>
			route;	  ///< Ordered manual route, at most 128 steps.
	};

	/** @brief Pick the closest forward triangle; return no hit for a
	 * miss/invalid ray. */
	std::optional<SurfaceHit>
		intersectTriangles(const Ray &ray, std::span<const Triangle> triangles);

	/** @brief Fingerprint finite geometry deterministically, independently of
	 * textures. */
	std::string modelFingerprint(std::span<const Triangle> triangles);

	/** @brief Add a validated annotation, up to 128 per plan; return its stable
	 * ID. */
	std::uint64_t addAnnotation(InterventionPlan &plan, AnnotationKind kind,
								const SurfaceHit &hit, float radius,
								const std::string &name);

	/** @brief Rename an annotation with a nonblank label of at most 120 bytes.
	 */
	bool renameAnnotation(InterventionPlan &plan, std::uint64_t id,
						  const std::string &name);

	/** @brief Resize a risk to 1-25 percent of the model diagonal. */
	bool resizeRisk(InterventionPlan &plan, std::uint64_t id, float radius,
					float modelDiagonal);

	/** @brief Remove one annotation; stable IDs of other annotations are
	 * retained. */
	bool eraseAnnotation(InterventionPlan &plan, std::uint64_t id);

	/** @brief Append an existing marker; an empty route must start at an
	 * access. */
	bool appendRouteAnnotation(InterventionPlan &plan, std::uint64_t id);

	/** @brief Append a free surface waypoint after the starting access. */
	bool appendRouteSurface(InterventionPlan &plan, const SurfaceHit &hit);

	/** @brief Remove only the final route step; return false for an empty
	 * route. */
	bool undoRoute(InterventionPlan &plan);

	/** @brief Remove the route without changing any access or risk annotations.
	 */
	bool clearRoute(InterventionPlan &plan);

	/** @brief Resolve a route step to its current original-model surface
	 * anchor. */
	std::optional<SurfaceHit> resolveRoutePoint(const InterventionPlan &plan,
												std::size_t index);

	/** @brief Change a step instruction, bounded to 120 valid UTF-8 bytes. */
	bool setRouteInstruction(InterventionPlan &plan, std::size_t index,
							 const std::string &instruction);
	/** @brief Set completion without changing route order or geometry. */
	bool setRouteCompleted(InterventionPlan &plan, std::size_t index,
						   bool completed);

	/** @brief Serialize a versioned plan with round-trip-safe coordinates and
	 * labels. */
	std::string serializePlan(const InterventionPlan &plan);

	/** @brief Parse a complete bounded plan; reject malformed data without
	 * partial results. */
	InterventionPlan parsePlan(std::string_view data);
}	 // namespace app::building
