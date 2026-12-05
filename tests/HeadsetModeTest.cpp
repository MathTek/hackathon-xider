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

#include <iostream>
#include <stdexcept>
#include "building/HeadsetMode.hpp"
using namespace app::building;
void require(bool ok, const char *message)
{
	if (!ok)
		throw std::runtime_error(message);
}
int main()
{
	try {
		HeadsetMode mode;
		require(!mode.toggle() && !mode.requested,
				"desktop must not request unavailable AR");
		mode.observe(true, false);
		require(mode.toggle() && mode.requested == true && !mode.active,
				"AR activation must wait for actual host success");
		mode.resolve(ArRequestResult::Applied);
		require(mode.requested == true && !mode.active,
				"a queued acknowledgement must not fake actual activation");
		mode.resolve(ArRequestResult::Waiting);
		require(mode.requested == true,
				"a session not ready must keep the request pending");
		mode.toggle();
		require(!mode.requested && !mode.active,
				"toggling again must cancel a pending activation");
		mode.toggle();
		mode.observe(true, true);
		mode.resolve(ArRequestResult::Applied);
		require(mode.active && !mode.requested,
				"successful activation must reflect the host state");
		mode.toggle();
		require(mode.requested == false && mode.active,
				"disabling must also await actual host state");
		mode.resolve(ArRequestResult::Failed);
		require(mode.active && !mode.requested,
				"failed disable must not fake a disabled runtime");
		mode.toggle();
		mode.observe(true, false);
		mode.resolve(ArRequestResult::Applied);
		require(!mode.active && !mode.requested,
				"successful disable must restore VR state");
		mode.toggle();
		mode.resolve(ArRequestResult::Unavailable);
		require(!mode.available && !mode.active && !mode.requested,
				"capability loss must clear unavailable requests");
		std::cout << "all headset mode checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << "FAILED: " << error.what() << '\n';
		return 1;
	}
}
