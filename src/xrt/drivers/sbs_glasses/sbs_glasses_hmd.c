// Copyright 2026, Nick Andrade.
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  HMD device for side by side XR glasses, with a fixed head pose.
 * @ingroup drv_sbs_glasses
 */

#include "os/os_time.h"
#include "xrt/xrt_device.h"
#include "xrt/xrt_results.h"

#include "math/m_relation_history.h"

#include "util/u_device.h"
#include "util/u_distortion_mesh.h"
#include "util/u_logging.h"
#include "util/u_time.h"
#include "util/u_visibility_mask.h"

#include "sbs_glasses_interface.h"

#include <stdio.h>


/*!
 * A pair of side by side XR glasses.
 *
 * @implements xrt_device
 */
struct sbs_glasses_hmd
{
	struct xrt_device base;

	// has built-in mutex so thread safe
	struct m_relation_history *relation_hist;
};


/// Casting helper function
static inline struct sbs_glasses_hmd *
sbs_glasses_hmd(struct xrt_device *xdev)
{
	return (struct sbs_glasses_hmd *)xdev;
}

static void
sbs_glasses_hmd_destroy(struct xrt_device *xdev)
{
	struct sbs_glasses_hmd *hmd = sbs_glasses_hmd(xdev);

	m_relation_history_destroy(&hmd->relation_hist);

	u_device_free(&hmd->base);
}

static xrt_result_t
sbs_glasses_hmd_get_tracked_pose(struct xrt_device *xdev,
                                 enum xrt_input_name name,
                                 int64_t at_timestamp_ns,
                                 struct xrt_space_relation *out_relation)
{
	struct sbs_glasses_hmd *hmd = sbs_glasses_hmd(xdev);

	if (name != XRT_INPUT_GENERIC_HEAD_POSE) {
		U_LOG_XDEV_UNSUPPORTED_INPUT(&hmd->base, u_log_get_global_level(), name);
		return XRT_ERROR_POSE_NOT_SUPPORTED;
	}

	struct xrt_space_relation relation = XRT_SPACE_RELATION_ZERO;
	m_relation_history_get(hmd->relation_hist, at_timestamp_ns, &relation);

	*out_relation = relation;
	return XRT_SUCCESS;
}

static xrt_result_t
sbs_glasses_hmd_get_visibility_mask(struct xrt_device *xdev,
                                    enum xrt_visibility_mask_type type,
                                    uint32_t view_index,
                                    struct xrt_visibility_mask **out_mask)
{
	struct xrt_fov fov = xdev->hmd->distortion.fov[view_index];
	u_visibility_mask_get_default(type, &fov, out_mask);
	return XRT_SUCCESS;
}

struct xrt_device *
sbs_glasses_hmd_create(const struct sbs_glasses_config *cfg)
{
	// Never build zero sized views, whatever the caller hands us.
	struct sbs_glasses_config config = *cfg;
	sbs_glasses_config_sanitize(&config);

	enum u_device_alloc_flags flags =
	    (enum u_device_alloc_flags)(U_DEVICE_ALLOC_HMD | U_DEVICE_ALLOC_TRACKING_NONE);

	struct sbs_glasses_hmd *hmd = U_DEVICE_ALLOCATE(struct sbs_glasses_hmd, flags, 1, 0);

	hmd->base.update_inputs = u_device_noop_update_inputs;
	hmd->base.get_tracked_pose = sbs_glasses_hmd_get_tracked_pose;
	hmd->base.get_view_poses = u_device_get_view_poses;
	hmd->base.get_visibility_mask = sbs_glasses_hmd_get_visibility_mask;
	hmd->base.destroy = sbs_glasses_hmd_destroy;

	snprintf(hmd->base.str, XRT_DEVICE_NAME_LEN, "SBS Glasses (%s)", config.device);
	snprintf(hmd->base.serial, XRT_DEVICE_NAME_LEN, "sbs-glasses");

	hmd->base.name = XRT_DEVICE_GENERIC_HMD;
	hmd->base.device_type = XRT_DEVICE_TYPE_HMD;
	hmd->base.inputs[0].name = XRT_INPUT_GENERIC_HEAD_POSE;
	hmd->base.supported.orientation_tracking = true;
	hmd->base.supported.position_tracking = false;

	hmd->base.hmd->blend_modes[0] = XRT_BLEND_MODE_OPAQUE;
	hmd->base.hmd->blend_mode_count = 1;

	const uint32_t eye_w = config.width / 2;
	const uint32_t eye_h = config.height;

	hmd->base.hmd->screens[0].w_pixels = config.width;
	hmd->base.hmd->screens[0].h_pixels = config.height;
	hmd->base.hmd->screens[0].nominal_frame_interval_ns = time_s_to_ns(1.0 / config.refresh_hz);

	for (uint32_t eye = 0; eye < 2; eye++) {
		hmd->base.hmd->views[eye].display.w_pixels = eye_w;
		hmd->base.hmd->views[eye].display.h_pixels = eye_h;
		hmd->base.hmd->views[eye].viewport.x_pixels = eye * eye_w;
		hmd->base.hmd->views[eye].viewport.y_pixels = 0;
		hmd->base.hmd->views[eye].viewport.w_pixels = eye_w;
		hmd->base.hmd->views[eye].viewport.h_pixels = eye_h;
		hmd->base.hmd->views[eye].rot = u_device_rotation_ident;

		sbs_glasses_fov_from_diag(config.fov_diag_deg, eye_w, eye_h, &hmd->base.hmd->distortion.fov[eye]);
	}

	// No lens distortion, fills in xdev->compute_distortion().
	u_distortion_mesh_set_none(&hmd->base);

	// The head never moves: one identity orientation, position left at zero and not tracked.
	struct xrt_space_relation identity = XRT_SPACE_RELATION_ZERO;
	identity.relation_flags = (enum xrt_space_relation_flags)(XRT_SPACE_RELATION_ORIENTATION_TRACKED_BIT |
	                                                          XRT_SPACE_RELATION_ORIENTATION_VALID_BIT);
	m_relation_history_create(&hmd->relation_hist);
	m_relation_history_push(hmd->relation_hist, &identity, os_monotonic_get_ns());

	return &hmd->base;
}
