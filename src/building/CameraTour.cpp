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

#include "building/CameraTour.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace app::building
{
	namespace
	{
		bool finite(const Vec3 &v)
		{
			return std::all_of(v.begin(), v.end(), [](float x) {
				return std::isfinite(x);
			});
		}
		std::optional<Vec3> unit(const Vec3 &v)
		{
			if (!finite(v))
				return {};
			const double length =
				std::hypot(double(v[0]), double(v[1]), double(v[2]));
			if (length == 0)
				return {};
			return Vec3 { float(v[0] / length), float(v[1] / length),
						  float(v[2] / length) };
		}
		Vec3 cross(const Vec3 &a, const Vec3 &b)
		{
			return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
					 a[0] * b[1] - a[1] * b[0] };
		}
		std::optional<CameraPose> normalized(CameraPose pose)
		{
			if (!finite(pose.position))
				return {};
			for (float q: pose.orientation)
				if (!std::isfinite(q))
					return {};
			const auto &q = pose.orientation;
			const double magnitude =
				std::hypot(std::hypot(double(q[0]), double(q[1])),
						   std::hypot(double(q[2]), double(q[3])));
			if (magnitude == 0)
				return {};
			for (auto &part: pose.orientation)
				part = float(part / magnitude);
			return pose;
		}
		bool lensValid(const CameraFrame &frame)
		{
			return std::isfinite(frame.verticalFov)
				&& std::isfinite(frame.horizontalFov) && frame.verticalFov > 0
				&& frame.verticalFov < std::numbers::pi_v<float>
				&& frame.horizontalFov > 0
				&& frame.horizontalFov < std::numbers::pi_v<float>
				&& std::isfinite(frame.nearPlane)
				&& std::isfinite(frame.farPlane) && frame.nearPlane > 0
				&& frame.farPlane > frame.nearPlane;
		}
		// Matrix columns are the camera's right, up and backward axes.
		std::array<float, 4> orientation(const Vec3 &x, const Vec3 &y,
										 const Vec3 &z)
		{
			std::array<float, 4> q;
			const float trace = x[0] + y[1] + z[2];
			if (trace > 0) {
				const float s = std::sqrt(trace + 1) * 2;
				q = { (y[2] - z[1]) / s, (z[0] - x[2]) / s, (x[1] - y[0]) / s,
					  s / 4 };
			} else if (x[0] > y[1] && x[0] > z[2]) {
				const float s = std::sqrt(1 + x[0] - y[1] - z[2]) * 2;
				q			  = { s / 4, (y[0] + x[1]) / s, (z[0] + x[2]) / s,
								  (y[2] - z[1]) / s };
			} else if (y[1] > z[2]) {
				const float s = std::sqrt(1 + y[1] - x[0] - z[2]) * 2;
				q			  = { (y[0] + x[1]) / s, s / 4, (z[1] + y[2]) / s,
								  (z[0] - x[2]) / s };
			} else {
				const float s = std::sqrt(1 + z[2] - x[0] - y[1]) * 2;
				q			  = { (z[0] + x[2]) / s, (z[1] + y[2]) / s, s / 4,
								  (x[1] - y[0]) / s };
			}
			return q;
		}
	}	 // namespace
	std::optional<float> cameraHudDistance(const CameraFrame &frame,
										   float width, float height)
	{
		if (!lensValid(frame) || !std::isfinite(width) || !std::isfinite(height)
			|| width <= 0 || height <= 0)
			return {};
		const float distance = std::max(
			{ frame.nearPlane * 4,
			  width / (2 * std::tan(frame.horizontalFov / 2) * 0.85f),
			  height / (2 * std::tan(frame.verticalFov / 2) * 0.25f) });
		if (!std::isfinite(distance)
			|| distance * 1.35f >= frame.farPlane * 0.9f)
			return {};
		return distance;
	}
	std::optional<CameraPose> focusCamera(const Vec3 &point, const Vec3 &normal,
										  const Vec3 &up, float modelDiagonal,
										  const CameraFrame &frame)
	{
		const auto z = unit(normal), upAxis = unit(up);
		const auto hud = cameraHudDistance(frame, 300, cameraTourHudHeight);
		if (!finite(point) || !z || !upAxis || !hud
			|| !std::isfinite(modelDiagonal) || modelDiagonal <= 0)
			return {};
		auto x = unit(cross(*upAxis, *z));
		if (!x) {
			const Vec3 fallback =
				std::abs((*z)[0]) < 0.8f ? Vec3 { 1, 0, 0 } : Vec3 { 0, 1, 0 };
			x = unit(cross(fallback, *z));
		}
		if (!x)
			return {};
		const auto y		 = cross(*z, *x);
		const float distance = std::max(modelDiagonal * 1.6f, *hud * 1.35f);
		if (!std::isfinite(distance) || distance >= frame.farPlane * 0.9f)
			return {};
		CameraPose pose;
		for (std::size_t axis = 0; axis < 3; ++axis)
			pose.position[axis] = point[axis] + (*z)[axis] * distance;
		pose.orientation = orientation(*x, y, *z);
		return normalized(pose);
	}
	void CameraTour::setSupported(bool supported)
	{
		if (!supported && _active)
			cancel();
		_supported = supported;
	}
	bool CameraTour::observe(const CameraFrame &frame)
	{
		const auto pose = normalized(frame.pose);
		if (!pose || !lensValid(frame))
			return false;
		if (_active && _hasFrame
			&& (frame.verticalFov != _frame.verticalFov
				|| frame.horizontalFov != _frame.horizontalFov
				|| frame.nearPlane != _frame.nearPlane
				|| frame.farPlane != _frame.farPlane)) {
			_needsFocus = true;
			_target.reset();
		}
		_frame		= frame;
		_frame.pose = *pose;
		_hasFrame	= true;
		return true;
	}
	bool CameraTour::start(std::size_t count)
	{
		if (!_supported || !_hasFrame || busy() || !count || count > 128)
			return false;
		_saved		= _frame.pose;
		_step		= 0;
		_count		= count;
		_active		= true;
		_needsFocus = true;
		return true;
	}
	bool CameraTour::move(int delta)
	{
		if (!_active || !_count)
			return false;
		const auto next = static_cast<std::size_t>(
			std::clamp<long long>(static_cast<long long>(_step) + delta, 0,
								  static_cast<long long>(_count - 1)));
		if (next == _step)
			return false;
		_step		= next;
		_needsFocus = true;
		_target.reset();
		return true;
	}
	bool CameraTour::focus(const CameraPose &pose)
	{
		const auto target = normalized(pose);
		if (!_active || !_hasFrame || !target)
			return false;
		_from		= _frame.pose;
		_target		= *target;
		_elapsed	= 0;
		_needsFocus = false;
		return true;
	}
	bool CameraTour::stop()
	{
		if (!_active || !_saved)
			return false;
		_active		= false;
		_returning	= true;
		_needsFocus = false;
		_from		= _frame.pose;
		_target		= _saved;
		_elapsed	= 0;
		return true;
	}
	void CameraTour::cancel()
	{
		if (!_saved)
			return;
		_active		= false;
		_returning	= true;
		_needsFocus = false;
		_snap		= true;
		_target		= _saved;
	}
	std::optional<CameraPose> CameraTour::advance(double deltaSeconds)
	{
		if (!_target || !_hasFrame)
			return {};
		if (std::isfinite(deltaSeconds))
			_elapsed += std::clamp(deltaSeconds, 0.0, 0.1);
		const double progress =
			_snap ? 1.0 : std::clamp(_elapsed / 0.55, 0.0, 1.0);
		const double eased = progress * progress * (3 - 2 * progress);
		CameraPose result;
		for (std::size_t i = 0; i < 3; ++i)
			result.position[i] = float(double(_from.position[i]) * (1 - eased)
									   + double(_target->position[i]) * eased);
		double sign = 0;
		for (std::size_t i = 0; i < 4; ++i)
			sign += double(_from.orientation[i]) * _target->orientation[i];
		for (std::size_t i = 0; i < 4; ++i)
			result.orientation[i] =
				float(double(_from.orientation[i]) * (1 - eased)
					  + double(_target->orientation[i]) * (sign < 0 ? -1 : 1)
						  * eased);
		result = *normalized(result);
		if (progress == 1)
			result = *_target;
		_frame.pose = result;
		if (progress == 1) {
			_target.reset();
			_snap = false;
			if (_returning) {
				_returning = false;
				_saved.reset();
				_count = 0;
				_step  = 0;
			}
		}
		return result;
	}
	bool CameraTour::supported() const
	{
		return _supported;
	}
	bool CameraTour::hasFrame() const
	{
		return _hasFrame;
	}
	bool CameraTour::active() const
	{
		return _active;
	}
	bool CameraTour::busy() const
	{
		return _active || _returning;
	}
	bool CameraTour::needsFocus() const
	{
		return _needsFocus;
	}
	std::size_t CameraTour::step() const
	{
		return _step;
	}
	std::size_t CameraTour::count() const
	{
		return _count;
	}
	const CameraFrame &CameraTour::frame() const
	{
		return _frame;
	}
}	 // namespace app::building
