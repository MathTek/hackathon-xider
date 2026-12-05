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

#include "building/ViewState.hpp"

namespace
{
	int failures = 0;

	void expect(bool condition, const char *message)
	{
		if (!condition) {
			std::cerr << "FAILED: " << message << '\n';
			++failures;
		}
	}
}	 // namespace

int main(void)
{
	app::building::ViewState view;
	const float initial		  = view.fitSize(4.0f, 2.0f, 1.0f);
	const float depthDominant = view.fitSize(1.0f, 1.0f, 20.0f);
	expect(initial > 70.0f && initial < 100.0f,
		   "overview fits the complete bounding sphere");
	expect(depthDominant < 10.0f, "a deep building is fitted using depth too");

	for (int index = 0; index < 100; ++index) {
		view.turn(15.0f);
		view.tilt(15.0f);
		view.zoomBy(1.25f);
	}
	expect(view.yawDegrees >= -180.0f && view.yawDegrees < 180.0f,
		   "rotation wraps after repeated turns");
	expect(view.pitchDegrees == 60.0f, "tilt stops before flipping the model");
	expect(view.zoom == 1.5f, "zoom has a safe upper bound");
	for (int index = 0; index < 100; ++index) {
		view.tilt(-15.0f);
		view.zoomBy(0.8f);
	}
	expect(view.pitchDegrees == -60.0f, "negative tilt is bounded");
	expect(view.zoom == 0.5f, "zoom cannot shrink the model to nothing");
	for (int index = 0; index < 100; ++index)
		view.moveBy(10.0f, -10.0f, 10.0f);
	expect(view.offsetX == 1000.0f && view.offsetY == -1000.0f
			   && view.offsetZ == 1000.0f,
		   "moving repeatedly can pass the previous viewer limits");
	view.recenter();
	expect(view.offsetX == 0.0f && view.offsetY == 0.0f && view.offsetZ == 0.0f
			   && view.zoom == 0.5f,
		   "recentering preserves the chosen magnification");
	view.moveBy(10.0f, 10.0f, -10.0f);
	view.reset();
	expect(std::abs(view.fitSize(4.0f, 2.0f, 1.0f) - initial) < 0.001f
			   && view.yawDegrees == -30.0f && view.pitchDegrees == 20.0f
			   && view.offsetX == 0.0f && view.offsetY == 0.0f
			   && view.offsetZ == 0.0f,
		   "reset restores the overview orientation, size and position");

	// MeshRender adds a rotated depth offset. Keep the entire bounding sphere
	// ahead of the page even when the building is turned to its back face.
	const float scale  = initial / 4.0f;
	const float radius = std::hypot(4.0f, 2.0f, 1.0f) * scale / 2.0f;
	for (const float forwardZ: { -1.0f, 1.0f }) {
		const auto offset = view.meshOffset(
			4.0f, 2.0f, 1.0f, { 0.0f, 0.0f, forwardZ }, { 0.0f, 0.0f, -1.0f });
		const float renderedCenter =
			offset[2] - forwardZ * (scale / 2.0f + 1.0f);
		expect(
			renderedCenter - radius > 0.0f,
			"front and back views stay completely in front of the opaque page");
		expect(
			std::abs(offset[0] + 2.0f * scale) < 0.001f
				&& std::abs(offset[1] - scale) < 0.001f,
			"manual placement centres the current mesh bounds in the viewport");
	}

	for (const float invalid:
		 { 0.0f, -1.0f, std::numeric_limits<float>::quiet_NaN(),
		   std::numeric_limits<float>::infinity() }) {
		bool rejected = false;
		try {
			(void)view.fitSize(invalid, invalid, invalid);
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		expect(rejected, "invalid model dimensions are rejected");
	}
	if (failures != 0) {
		return 1;
	}
	std::cout << "all building view checks passed\n";
	return 0;
}
