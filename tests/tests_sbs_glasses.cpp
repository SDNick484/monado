// Copyright 2026, Nick Andrade.
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  SBS glasses device tests.
 */

#include "catch_amalgamated.hpp"
#include "sbs_glasses/sbs_glasses_interface.h"
#include "xrt/xrt_device.h"
#include "os/os_time.h"
#include <cmath>

TEST_CASE("presets")
{
	struct sbs_glasses_config c = {};
	REQUIRE(sbs_glasses_preset("viture-pro-xr", &c));
	CHECK(c.width == 3840);
	CHECK(c.height == 1080);
	CHECK(c.refresh_hz == Catch::Approx(60.0f));
	CHECK(c.fov_diag_deg == Catch::Approx(43.0f));
	REQUIRE(sbs_glasses_preset("xreal-air-2-pro", &c));
	CHECK(c.fov_diag_deg == Catch::Approx(45.0f));
	CHECK_FALSE(sbs_glasses_preset("no-such-glasses", &c));
}

TEST_CASE("field of view from the diagonal")
{
	struct xrt_fov f = {};
	sbs_glasses_fov_from_diag(43.0f, 1920, 1080, &f);
	CHECK(std::tan(f.angle_right) == Catch::Approx(0.34332f).margin(1e-4));
	CHECK(std::tan(f.angle_up) == Catch::Approx(0.19312f).margin(1e-4));
	CHECK(f.angle_left == Catch::Approx(-f.angle_right));
	CHECK(f.angle_down == Catch::Approx(-f.angle_up));
	sbs_glasses_fov_from_diag(45.0f, 1920, 1080, &f);
	CHECK(std::tan(f.angle_right) == Catch::Approx(0.36102f).margin(1e-4));
	CHECK(std::tan(f.angle_up) == Catch::Approx(0.20307f).margin(1e-4));
}

TEST_CASE("bad settings fall back to the preset")
{
	struct sbs_glasses_config c = {};
	REQUIRE(sbs_glasses_preset("viture-pro-xr", &c));
	c.width = 0;
	c.fov_diag_deg = 200.0f;
	c.refresh_hz = 0.0f;
	CHECK(sbs_glasses_config_sanitize(&c) == 3);
	CHECK(c.width == 3840);
	CHECK(c.fov_diag_deg == Catch::Approx(43.0f));
	CHECK(c.refresh_hz == Catch::Approx(60.0f));
	c.width = 3841; // odd: cannot split into two eyes
	CHECK(sbs_glasses_config_sanitize(&c) == 1);
	CHECK(c.width == 3840);
}

TEST_CASE("device layout and fixed pose")
{
	struct sbs_glasses_config c = {};
	REQUIRE(sbs_glasses_preset("viture-pro-xr", &c));
	struct xrt_device *xdev = sbs_glasses_hmd_create(&c);
	REQUIRE(xdev != nullptr);
	REQUIRE(xdev->hmd != nullptr);
	CHECK(xdev->device_type == XRT_DEVICE_TYPE_HMD);
	CHECK(xdev->hmd->screens[0].w_pixels == 3840);
	CHECK(xdev->hmd->screens[0].h_pixels == 1080);
	CHECK(std::llabs(xdev->hmd->screens[0].nominal_frame_interval_ns - 16666666LL) < 1000);
	CHECK(xdev->hmd->views[0].viewport.x_pixels == 0);
	CHECK(xdev->hmd->views[1].viewport.x_pixels == 1920);
	for (int eye = 0; eye < 2; eye++) {
		CHECK(xdev->hmd->views[eye].viewport.y_pixels == 0);
		CHECK(xdev->hmd->views[eye].viewport.w_pixels == 1920);
		CHECK(xdev->hmd->views[eye].viewport.h_pixels == 1080);
		CHECK(xdev->hmd->views[eye].display.w_pixels == 1920);
		CHECK(xdev->hmd->views[eye].display.h_pixels == 1080);
		CHECK(std::tan(xdev->hmd->distortion.fov[eye].angle_right) == Catch::Approx(0.34332f).margin(1e-4));
	}
	CHECK(xdev->hmd->blend_mode_count == 1);
	CHECK(xdev->hmd->blend_modes[0] == XRT_BLEND_MODE_OPAQUE);
	CHECK(xdev->supported.orientation_tracking);
	CHECK_FALSE(xdev->supported.position_tracking);

	struct xrt_space_relation rel = {};
	REQUIRE(xrt_device_get_tracked_pose(xdev, XRT_INPUT_GENERIC_HEAD_POSE, os_monotonic_get_ns(), &rel) ==
	        XRT_SUCCESS);
	CHECK((rel.relation_flags & XRT_SPACE_RELATION_ORIENTATION_VALID_BIT) != 0);
	CHECK(rel.pose.orientation.w == Catch::Approx(1.0f));
	CHECK(rel.pose.position.x == 0.0f);
	CHECK(rel.pose.position.y == 0.0f);
	CHECK(rel.pose.position.z == 0.0f);
	CHECK(xrt_device_get_tracked_pose(xdev, XRT_INPUT_HT_UNOBSTRUCTED_LEFT, 0, &rel) != XRT_SUCCESS);
	xrt_device_destroy(&xdev);
}
