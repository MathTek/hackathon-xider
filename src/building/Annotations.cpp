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

/** @file @brief Surface picking and validated, bounded intervention plans. */

#include "Annotations.hpp"

#include <algorithm>
#include <bit>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace app::building
{
	namespace
	{
		using DVec3								 = std::array<double, 3>;
		constexpr std::size_t maximumAnnotations = 128;
		constexpr std::size_t maximumRoutePoints = 128;
		constexpr std::size_t maximumLabelBytes	 = 120;

		bool finite(const Vec3 &value)
		{
			return std::all_of(value.begin(), value.end(), [](float component) {
				return std::isfinite(component);
			});
		}

		DVec3 subtract(const Vec3 &left, const Vec3 &right)
		{
			return { double(left[0]) - right[0], double(left[1]) - right[1],
					 double(left[2]) - right[2] };
		}

		DVec3 cross(const DVec3 &left, const DVec3 &right)
		{
			return { left[1] * right[2] - left[2] * right[1],
					 left[2] * right[0] - left[0] * right[2],
					 left[0] * right[1] - left[1] * right[0] };
		}

		double dot(const DVec3 &left, const DVec3 &right)
		{
			return left[0] * right[0] + left[1] * right[1] + left[2] * right[2];
		}

		double length(const DVec3 &value)
		{
			return std::hypot(value[0], value[1], value[2]);
		}

		std::optional<Vec3> normalized(const Vec3 &value)
		{
			if (!finite(value)) {
				return {};
			}
			const double magnitude = length({ value[0], value[1], value[2] });
			if (magnitude == 0) {
				return {};
			}
			return Vec3 { float(value[0] / magnitude),
						  float(value[1] / magnitude),
						  float(value[2] / magnitude) };
		}

		bool whitespace(unsigned char value)
		{
			return value == ' ' || (value >= '\t' && value <= '\r');
		}

		bool unicodeWhitespace(std::uint32_t value)
		{
			return value == 0x20 || value == 0xa0 || value == 0x1680
				|| (value >= 0x2000 && value <= 0x200a) || value == 0x2028
				|| value == 0x2029 || value == 0x202f || value == 0x205f
				|| value == 0x3000;
		}

		bool validName(std::string_view name)
		{
			if (name.empty() || name.size() > maximumLabelBytes) {
				return false;
			}
			bool nonblank = false;
			for (std::size_t index = 0; index < name.size();) {
				const auto first = static_cast<unsigned char>(name[index++]);
				std::uint32_t codepoint = first;
				unsigned continuation	= 0;
				if (first >= 0xc2 && first <= 0xdf) {
					codepoint	 = first & 0x1f;
					continuation = 1;
				} else if (first >= 0xe0 && first <= 0xef) {
					codepoint	 = first & 0x0f;
					continuation = 2;
				} else if (first >= 0xf0 && first <= 0xf4) {
					codepoint	 = first & 0x07;
					continuation = 3;
				} else if (first >= 0x80) {
					return false;
				}
				if (index + continuation > name.size()) {
					return false;
				}
				for (unsigned part = 0; part < continuation; ++part) {
					const auto byte = static_cast<unsigned char>(name[index++]);
					if ((byte & 0xc0) != 0x80) {
						return false;
					}
					codepoint = (codepoint << 6) | (byte & 0x3f);
				}
				if ((continuation == 1 && codepoint < 0x80)
					|| (continuation == 2 && codepoint < 0x800)
					|| (continuation == 3 && codepoint < 0x10000)
					|| (codepoint >= 0xd800 && codepoint <= 0xdfff)
					|| codepoint > 0x10ffff || codepoint < 0x20
					|| (codepoint >= 0x7f && codepoint <= 0x9f)
					|| codepoint == 0x2028 || codepoint == 0x2029) {
					return false;
				}
				nonblank = nonblank || !unicodeWhitespace(codepoint);
			}
			return nonblank;
		}

		bool validAnnotation(const Annotation &annotation)
		{
			if (annotation.id == 0 || !finite(annotation.point)
				|| !finite(annotation.normal) || !validName(annotation.name)
				|| !std::isfinite(annotation.radius)) {
				return false;
			}
			const auto &normal = annotation.normal;
			if (std::abs(length({ normal[0], normal[1], normal[2] }) - 1)
				> 1e-5) {
				return false;
			}
			return (annotation.kind == AnnotationKind::Access
					&& annotation.radius == 0)
				|| (annotation.kind == AnnotationKind::Risk
					&& annotation.radius > 0);
		}

		const Annotation *findAnnotation(const InterventionPlan &plan,
										 std::uint64_t id)
		{
			const auto found =
				std::find_if(plan.annotations.begin(), plan.annotations.end(),
							 [id](const auto &annotation) {
								 return annotation.id == id;
							 });
			return found == plan.annotations.end() ? nullptr : &*found;
		}

		bool validPlan(const InterventionPlan &plan)
		{
			if (plan.nextId == 0 || plan.annotations.size() > maximumAnnotations
				|| plan.route.size() > maximumRoutePoints)
				return false;
			for (std::size_t index = 0; index < plan.annotations.size();
				 ++index) {
				const auto &annotation = plan.annotations[index];
				if (!validAnnotation(annotation)
					|| annotation.id >= plan.nextId)
					return false;
				for (std::size_t earlier = 0; earlier < index; ++earlier)
					if (plan.annotations[earlier].id == annotation.id)
						return false;
			}
			for (std::size_t index = 0; index < plan.route.size(); ++index) {
				const auto &step = plan.route[index];
				if (!step.instruction.empty() && !validName(step.instruction))
					return false;
				if (step.annotationId) {
					const auto marker = findAnnotation(plan, step.annotationId);
					if (!marker
						|| (index == 0
							&& marker->kind != AnnotationKind::Access)
						|| (index > 0
							&& plan.route[index - 1].annotationId
								== step.annotationId))
						return false;
				} else if (index == 0 || !finite(step.point)
						   || !finite(step.normal)
						   || std::abs(length({ step.normal[0], step.normal[1],
												step.normal[2] })
									   - 1)
							   > 1e-5)
					return false;
			}
			return true;
		}

		[[noreturn]] void malformed()
		{
			throw std::invalid_argument("Invalid intervention plan");
		}

		/** @brief Read bounded tokens without locale-dependent numeric
		 * conversions. */
		class PlanReader
		{
			public:
			explicit PlanReader(std::string_view input)
				: _input(input)
			{
			}

			std::string_view token()
			{
				skipWhitespace();
				const auto start = _position;
				while (_position < _input.size()
					   && !whitespace(
						   static_cast<unsigned char>(_input[_position]))) {
					++_position;
				}
				if (start == _position || _position - start > 64) {
					malformed();
				}
				return _input.substr(start, _position - start);
			}

			std::uint64_t unsignedValue()
			{
				const auto value	 = token();
				std::uint64_t number = 0;
				const auto result	 = std::from_chars(
					   value.data(), value.data() + value.size(), number);
				if (result.ec != std::errc {}
					|| result.ptr != value.data() + value.size()) {
					malformed();
				}
				return number;
			}

			float floatValue()
			{
				const auto value = token();
				// NDK 27's libc++ has no floating from_chars. Parse with the
				// classic locale into double so float subnormals round-trip.
				std::istringstream input { std::string(value) };
				input.imbue(std::locale::classic());
				double parsed = 0;
				input >> parsed;
				if (!input || input.peek() != std::char_traits<char>::eof()
					|| !std::isfinite(parsed) || value.front() == '+')
					malformed();
				const double maximum = std::numeric_limits<float>::max();
				// max_digits10 may print FLT_MAX slightly above its exact
				// double value; accept only the half-ULP rounding interval.
				if (std::abs(parsed) > maximum) {
					const double halfUlp = std::ldexp(
						maximum, -std::numeric_limits<float>::digits - 1);
					if (std::abs(parsed) - maximum >= halfUlp)
						malformed();
					return parsed < 0 ? -std::numeric_limits<float>::max()
									  : std::numeric_limits<float>::max();
				}
				const float result = static_cast<float>(parsed);
				if (result == 0 && parsed != 0)
					malformed();
				return result;
			}

			std::string label(bool allowEmpty = false)
			{
				skipWhitespace();
				if (_position == _input.size() || _input[_position++] != '"') {
					malformed();
				}
				std::string value;
				while (_position < _input.size()) {
					char next = _input[_position++];
					if (next == '"') {
						if ((_position != _input.size()
							 && !whitespace(
								 static_cast<unsigned char>(_input[_position])))
							|| (!(allowEmpty && value.empty())
								&& !validName(value))) {
							malformed();
						}
						return value;
					}
					if (next == '\\') {
						if (_position == _input.size()) {
							malformed();
						}
						next = _input[_position++];
						if (next != '\\' && next != '"') {
							malformed();
						}
					}
					if (value.size() == maximumLabelBytes) {
						malformed();
					}
					value.push_back(next);
				}
				malformed();
			}

			bool finished()
			{
				skipWhitespace();
				return _position == _input.size();
			}

			private:
			void skipWhitespace()
			{
				while (_position < _input.size()
					   && whitespace(
						   static_cast<unsigned char>(_input[_position]))) {
					++_position;
				}
			}

			std::string_view _input;
			std::size_t _position = 0;
		};
	}	 // namespace

	std::optional<SurfaceHit>
		intersectTriangles(const Ray &ray, std::span<const Triangle> triangles)
	{
		if (!finite(ray.origin) || !finite(ray.direction)) {
			return {};
		}
		DVec3 direction { ray.direction[0], ray.direction[1],
						  ray.direction[2] };
		const double magnitude = length(direction);
		if (magnitude == 0) {
			return {};
		}
		for (auto &component: direction) {
			component /= magnitude;
		}
		// Shear into a ray-aligned plane: double-precision edge functions
		// accept either winding and avoid fixed epsilons that lose tiny
		// triangles.
		std::size_t kz = 0;
		for (std::size_t axis = 1; axis < 3; ++axis) {
			if (std::abs(direction[axis]) > std::abs(direction[kz])) {
				kz = axis;
			}
		}
		std::size_t kx = (kz + 1) % 3;
		std::size_t ky = (kx + 1) % 3;
		if (direction[kz] < 0) {
			std::swap(kx, ky);
		}
		const double sx = direction[kx] / direction[kz];
		const double sy = direction[ky] / direction[kz];
		double closest	= std::numeric_limits<double>::infinity();
		std::optional<SurfaceHit> nearest;
		for (const auto &triangle: triangles) {
			if (!finite(triangle.a) || !finite(triangle.b)
				|| !finite(triangle.c)) {
				continue;
			}
			const auto a	= subtract(triangle.a, ray.origin);
			const auto b	= subtract(triangle.b, ray.origin);
			const auto c	= subtract(triangle.c, ray.origin);
			const double ax = a[kx] - sx * a[kz];
			const double ay = a[ky] - sy * a[kz];
			const double bx = b[kx] - sx * b[kz];
			const double by = b[ky] - sy * b[kz];
			const double cx = c[kx] - sx * c[kz];
			const double cy = c[ky] - sy * c[kz];
			const double wa = bx * cy - by * cx;
			const double wb = cx * ay - cy * ax;
			const double wc = ax * by - ay * bx;
			if ((wa < 0 || wb < 0 || wc < 0) && (wa > 0 || wb > 0 || wc > 0)) {
				continue;
			}
			const double determinant = wa + wb + wc;
			if (determinant == 0) {
				continue;
			}
			const double distance = (wa * a[kz] + wb * b[kz] + wc * c[kz])
				/ (determinant * direction[kz]);
			if (distance <= 0 || !std::isfinite(distance) || distance >= closest
				|| distance > std::numeric_limits<float>::max()) {
				continue;
			}
			auto normal				  = cross(subtract(triangle.b, triangle.a),
											  subtract(triangle.c, triangle.a));
			const double normalLength = length(normal);
			if (normalLength == 0) {
				continue;
			}
			const double orientation = dot(normal, direction) > 0 ? -1 : 1;
			SurfaceHit hit {};
			for (std::size_t axis = 0; axis < 3; ++axis) {
				hit.point[axis] =
					float((wa * triangle.a[axis] + wb * triangle.b[axis]
						   + wc * triangle.c[axis])
						  / determinant);
				hit.normal[axis] =
					float(orientation * normal[axis] / normalLength);
			}
			hit.distance = float(distance);
			if (finite(hit.point) && finite(hit.normal)) {
				nearest = hit;
				closest = distance;
			}
		}
		return nearest;
	}

	std::string modelFingerprint(std::span<const Triangle> triangles)
	{
		if (triangles.empty()) {
			return {};
		}
		std::uint64_t hash = 14695981039346656037ull;
		const auto addByte = [&hash](unsigned char value) {
			hash = (hash ^ value) * 1099511628211ull;
		};
		const auto count = static_cast<std::uint64_t>(triangles.size());
		for (unsigned shift = 0; shift < 64; shift += 8) {
			addByte(static_cast<unsigned char>(count >> shift));
		}
		for (const auto &triangle: triangles) {
			for (const auto &vertex: { triangle.a, triangle.b, triangle.c }) {
				if (!finite(vertex)) {
					return {};
				}
				for (float coordinate: vertex) {
					// Canonical zero and explicit byte order keep keys stable
					// across hosts.
					const auto bits = std::bit_cast<std::uint32_t>(
						coordinate == 0 ? 0.0f : coordinate);
					for (unsigned shift = 0; shift < 32; shift += 8) {
						addByte(static_cast<unsigned char>(bits >> shift));
					}
				}
			}
		}
		std::ostringstream output;
		output.imbue(std::locale::classic());
		output << "geometry-v1-" << std::hex << std::setw(16)
			   << std::setfill('0') << hash;
		return output.str();
	}

	std::uint64_t addAnnotation(InterventionPlan &plan, AnnotationKind kind,
								const SurfaceHit &hit, float radius,
								const std::string &name)
	{
		const auto normal = normalized(hit.normal);
		if (!validPlan(plan) || plan.annotations.size() == maximumAnnotations
			|| plan.nextId == std::numeric_limits<std::uint64_t>::max()
			|| !normal || !finite(hit.point) || !std::isfinite(hit.distance)
			|| hit.distance < 0) {
			return 0;
		}
		Annotation annotation { plan.nextId,
								kind,
								hit.point,
								*normal,
								kind == AnnotationKind::Access ? 0.0f : radius,
								name };
		if (!validAnnotation(annotation)) {
			return 0;
		}
		plan.annotations.push_back(std::move(annotation));
		return plan.nextId++;
	}

	bool renameAnnotation(InterventionPlan &plan, std::uint64_t id,
						  const std::string &name)
	{
		if (!validPlan(plan) || !validName(name)) {
			return false;
		}
		for (auto &annotation: plan.annotations) {
			if (annotation.id == id) {
				annotation.name = name;
				return true;
			}
		}
		return false;
	}

	bool resizeRisk(InterventionPlan &plan, std::uint64_t id, float radius,
					float modelDiagonal)
	{
		if (!validPlan(plan) || !std::isfinite(radius) || radius <= 0
			|| !std::isfinite(modelDiagonal) || modelDiagonal <= 0) {
			return false;
		}
		const double minimum = double(modelDiagonal) * 0.01;
		const double maximum = double(modelDiagonal) * 0.25;
		float lower			 = float(minimum);
		float upper			 = float(maximum);
		if (lower < minimum) {
			lower =
				std::nextafter(lower, std::numeric_limits<float>::infinity());
		}
		if (upper > maximum) {
			upper = std::nextafter(upper, 0.0f);
		}
		if (lower <= 0 || upper < lower) {
			return false;
		}
		const float bounded = std::clamp(radius, lower, upper);
		for (auto &annotation: plan.annotations) {
			if (annotation.id == id
				&& annotation.kind == AnnotationKind::Risk) {
				annotation.radius = bounded;
				return true;
			}
		}
		return false;
	}

	bool eraseAnnotation(InterventionPlan &plan, std::uint64_t id)
	{
		const auto found =
			std::find_if(plan.annotations.begin(), plan.annotations.end(),
						 [id](const Annotation &annotation) {
							 return annotation.id == id;
						 });
		if (found == plan.annotations.end()) {
			return false;
		}
		if (std::any_of(plan.route.begin(), plan.route.end(),
						[id](const auto &step) {
							return step.annotationId == id;
						}))
			plan.route.clear();
		plan.annotations.erase(found);
		return true;
	}

	bool appendRouteAnnotation(InterventionPlan &plan, std::uint64_t id)
	{
		if (!validPlan(plan) || plan.route.size() >= maximumRoutePoints)
			return false;
		const auto marker = findAnnotation(plan, id);
		if (!marker
			|| (plan.route.empty() && marker->kind != AnnotationKind::Access)
			|| (!plan.route.empty() && plan.route.back().annotationId == id))
			return false;
		plan.route.push_back({ id, {}, { 0, 0, 1 } });
		return true;
	}

	bool appendRouteSurface(InterventionPlan &plan, const SurfaceHit &hit)
	{
		const auto normal = normalized(hit.normal);
		if (!validPlan(plan) || plan.route.empty()
			|| plan.route.size() >= maximumRoutePoints || !normal
			|| !finite(hit.point) || !std::isfinite(hit.distance)
			|| hit.distance < 0)
			return false;
		plan.route.push_back({ 0, hit.point, *normal });
		return true;
	}

	bool undoRoute(InterventionPlan &plan)
	{
		if (!validPlan(plan) || plan.route.empty())
			return false;
		plan.route.pop_back();
		return true;
	}

	bool clearRoute(InterventionPlan &plan)
	{
		if (!validPlan(plan) || plan.route.empty())
			return false;
		plan.route.clear();
		return true;
	}

	std::optional<SurfaceHit> resolveRoutePoint(const InterventionPlan &plan,
												std::size_t index)
	{
		if (index >= plan.route.size())
			return {};
		const auto &step = plan.route[index];
		if (step.annotationId) {
			const auto marker = findAnnotation(plan, step.annotationId);
			if (!marker || !validAnnotation(*marker))
				return {};
			return SurfaceHit { marker->point, marker->normal, 0 };
		}
		const auto normal = normalized(step.normal);
		if (!normal || !finite(step.point))
			return {};
		return SurfaceHit { step.point, *normal, 0 };
	}

	bool setRouteInstruction(InterventionPlan &plan, std::size_t index,
							 const std::string &instruction)
	{
		if (!validPlan(plan) || index >= plan.route.size()
			|| (!instruction.empty() && !validName(instruction)))
			return false;
		plan.route[index].instruction = instruction;
		return true;
	}
	bool setRouteCompleted(InterventionPlan &plan, std::size_t index,
						   bool completed)
	{
		if (!validPlan(plan) || index >= plan.route.size())
			return false;
		plan.route[index].completed = completed;
		return true;
	}

	std::string serializePlan(const InterventionPlan &plan)
	{
		if (!validPlan(plan)) {
			malformed();
		}
		std::ostringstream output;
		output.imbue(std::locale::classic());
		output << std::setprecision(std::numeric_limits<float>::max_digits10)
			   << "INTERVENTION_PLAN 3 " << plan.nextId << ' '
			   << plan.annotations.size() << '\n';
		for (const auto &annotation: plan.annotations) {
			output << annotation.id << ' ' << static_cast<int>(annotation.kind);
			for (float component: annotation.point) {
				output << ' ' << component;
			}
			for (float component: annotation.normal) {
				output << ' ' << component;
			}
			output << ' ' << annotation.radius << ' '
				   << std::quoted(annotation.name) << '\n';
		}
		output << "ROUTE " << plan.route.size() << '\n';
		for (const auto &step: plan.route) {
			if (step.annotationId)
				output << "A " << step.annotationId;
			else {
				output << "S";
				for (float coordinate: step.point)
					output << ' ' << coordinate;
				for (float coordinate: step.normal)
					output << ' ' << coordinate;
			}
			output << ' ' << (step.completed ? 1 : 0) << ' '
				   << std::quoted(step.instruction) << '\n';
		}
		const auto result = output.str();
		if (result.size() > maximumPlanBytes)
			malformed();
		return result;
	}

	InterventionPlan parsePlan(std::string_view data)
	{
		if (data.empty() || data.size() > maximumPlanBytes) {
			malformed();
		}
		PlanReader reader(data);
		if (reader.token() != "INTERVENTION_PLAN")
			malformed();
		const auto version = reader.unsignedValue();
		if (version != 1 && version != 2 && version != 3) {
			malformed();
		}
		InterventionPlan plan;
		plan.nextId		 = reader.unsignedValue();
		const auto count = reader.unsignedValue();
		if (count > maximumAnnotations || plan.nextId == 0) {
			malformed();
		}
		plan.annotations.reserve(static_cast<std::size_t>(count));
		for (std::uint64_t index = 0; index < count; ++index) {
			Annotation annotation {};
			annotation.id	= reader.unsignedValue();
			const auto kind = reader.unsignedValue();
			if (kind > 1) {
				malformed();
			}
			annotation.kind = static_cast<AnnotationKind>(kind);
			for (auto &component: annotation.point) {
				component = reader.floatValue();
			}
			for (auto &component: annotation.normal) {
				component = reader.floatValue();
			}
			annotation.radius = reader.floatValue();
			annotation.name	  = reader.label();
			plan.annotations.push_back(std::move(annotation));
		}
		if (version >= 2) {
			if (reader.token() != "ROUTE")
				malformed();
			const auto steps = reader.unsignedValue();
			if (steps > maximumRoutePoints)
				malformed();
			plan.route.reserve(static_cast<std::size_t>(steps));
			for (std::uint64_t index = 0; index < steps; ++index) {
				RoutePoint step;
				const auto type = reader.token();
				if (type == "A") {
					step.annotationId = reader.unsignedValue();
					if (!step.annotationId)
						malformed();
				} else if (type == "S") {
					for (auto &coordinate: step.point)
						coordinate = reader.floatValue();
					for (auto &coordinate: step.normal)
						coordinate = reader.floatValue();
				} else
					malformed();
				if (version >= 3) {
					const auto completed = reader.unsignedValue();
					if (completed > 1)
						malformed();
					step.completed	 = completed != 0;
					step.instruction = reader.label(true);
				}
				plan.route.push_back(step);
			}
		}
		if (!reader.finished() || !validPlan(plan)) {
			malformed();
		}
		return plan;
	}
}	 // namespace app::building
