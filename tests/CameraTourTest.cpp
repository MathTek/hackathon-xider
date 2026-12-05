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

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include "building/CameraTour.hpp"
namespace
{
	using namespace app::building;
	void require(bool ok, const char *message)
	{
		if (!ok)
			throw std::runtime_error(message);
	}
	bool close(float a, float b)
	{
		return std::abs(a - b) < 0.0001f;
	}
	void finish(CameraTour &tour)
	{
		for (int i = 0; i < 8; ++i)
			(void)tour.advance(0.1);
	}
	void lifecycle()
	{
		CameraTour tour;
		CameraFrame initial;
		initial.pose.position = { 3, 4, 50 };
		require(!tour.start(3),
				"a host must explicitly support camera guidance");
		tour.setSupported(true);
		require(!tour.start(3),
				"a camera frame must exist before a tour starts");
		require(tour.observe(initial),
				"the host must be able to publish its current view");
		require(!tour.start(0), "an empty route must not take over the camera");
		require(tour.start(3) && tour.active() && tour.needsFocus()
					&& tour.step() == 0,
				"a valid route must start at its first step");
		require(
			!tour.start(2),
			"restarting an active tour must not overwrite the original view");
		CameraPose first { { 10, 20, 30 }, { 0, 0, 0, 1 } };
		require(tour.focus(first) && !tour.needsFocus(),
				"the selected step must accept a focus request");
		const auto halfway = tour.advance(0.1);
		require(halfway && halfway->position[0] > 3
					&& halfway->position[0] < 10,
				"focus motion must interpolate without jumping");
		finish(tour);
		require(tour.frame().pose.position == first.position,
				"the focus endpoint must be exact");
		require(tour.active() && !tour.needsFocus(),
				"arrival must wait for an explicit next-step action");
		require(!tour.move(-1) && tour.step() == 0,
				"previous must stop at the first step");
		require(tour.move(1) && tour.step() == 1 && tour.needsFocus(),
				"next must select the next ordered route point");
		require(tour.move(100) && tour.step() == 2 && !tour.move(1),
				"step selection must remain bounded at the end");
		require(tour.focus({ { 100, 0, 0 }, { 0, 1, 0, 0 } }),
				"a new step can request another orientation");
		(void)tour.advance(0.1);
		require(
			tour.stop() && !tour.active() && tour.busy(),
			"quitting must restore the original pose before releasing input");
		require(!tour.start(2) && !tour.stop(),
				"the return transition must not be restarted");
		finish(tour);
		require(
			!tour.busy() && tour.frame().pose.position == initial.pose.position
				&& tour.frame().pose.orientation == initial.pose.orientation,
			"quitting must restore the original position and orientation");
		require(tour.start(1), "a saved draft with one point may be inspected");
		tour.focus({ { 50, 20, 10 }, { 0, 0, 0, 1 } });
		(void)tour.advance(0.1);
		tour.cancel();
		const auto restored = tour.advance(0);
		require(
			restored && restored->position == initial.pose.position
				&& !tour.busy(),
			"scene teardown must restore immediately on the next host update");
	}
	void validation()
	{
		CameraTour tour;
		tour.setSupported(true);
		CameraFrame frame;
		tour.observe(frame);
		const float bad			 = std::numeric_limits<float>::quiet_NaN();
		CameraFrame invalid		 = frame;
		invalid.pose.position[0] = bad;
		require(!tour.observe(invalid),
				"nonfinite camera values must not replace the current frame");
		invalid					 = frame;
		invalid.pose.orientation = { 0, 0, 0, 0 };
		require(!tour.observe(invalid),
				"zero camera quaternions must be rejected");
		invalid				= frame;
		invalid.verticalFov = 0;
		require(!tour.observe(invalid), "invalid lenses must be rejected");
		require(tour.start(2),
				"validation failures must leave the prior camera usable");
		require(!tour.focus({ { bad, 0, 0 }, { 0, 0, 0, 1 } })
					&& tour.needsFocus(),
				"invalid focus requests must not consume the selected step");
		tour.focus({ { 10, 0, 0 }, { 0, 0, 0, -1 } });
		(void)tour.advance(0.1);
		const auto &q = tour.frame().pose.orientation;
		require(
			close(std::hypot(std::hypot(q[0], q[1]), std::hypot(q[2], q[3])),
				  1),
			"interpolated camera orientations must stay normalized");
		frame = tour.frame();
		frame.horizontalFov *= 0.9f;
		tour.observe(frame);
		require(tour.needsFocus(),
				"resizing the view must allow the step to be reframed");
	}
	void geometry()
	{
		CameraFrame frame;
		for (const Vec3 normal: { Vec3 { 0, 0, 1 }, Vec3 { 0, 0, -1 },
								  Vec3 { 0, 1, 0 }, Vec3 { 1, 2, 3 } }) {
			const auto pose =
				focusCamera({ 10, 20, 30 }, normal, { 0, 1, 0 }, 100, frame);
			require(pose.has_value(),
					"ordinary wall/floor normals must produce a finite "
					"inspection pose");
			const auto &q = pose->orientation;
			const Vec3 forward { -2 * (q[0] * q[2] + q[3] * q[1]),
								 -2 * (q[1] * q[2] - q[3] * q[0]),
								 -(1 - 2 * (q[0] * q[0] + q[1] * q[1])) };
			const float magnitude = std::hypot(normal[0], normal[1], normal[2]);
			require(close(forward[0], -normal[0] / magnitude)
						&& close(forward[1], -normal[1] / magnitude)
						&& close(forward[2], -normal[2] / magnitude),
					"the camera must look back at the chosen surface point");
			const float eyeDistance =
				std::hypot(pose->position[0] - 10, pose->position[1] - 20,
						   pose->position[2] - 30);
			const auto hud = cameraHudDistance(frame, 300, 80);
			require(hud && eyeDistance > *hud && eyeDistance < frame.farPlane,
					"the model must remain beyond the toolbar and inside "
					"clipping bounds");
		}
		require(!focusCamera({ 0, 0, 0 }, { 0, 0, 0 }, { 0, 1, 0 }, 100, frame),
				"zero surface normals cannot guide the camera");
		require(!focusCamera({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 0, frame),
				"invalid model bounds cannot guide the camera");
		frame.horizontalFov = 0.000001f;
		require(
			!cameraHudDistance(frame, 300, 80),
			"a toolbar that cannot fit before the far plane must be rejected");
	}
}	 // namespace
int main()
{
	try {
		lifecycle();
		validation();
		geometry();
		std::cout << "all camera tour checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
