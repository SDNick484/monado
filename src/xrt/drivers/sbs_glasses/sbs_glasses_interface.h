// Copyright 2026, Nick Andrade.
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  Interface to the side by side XR glasses driver.
 * @ingroup drv_sbs_glasses
 */

#pragma once

#include "xrt/xrt_defines.h"

#ifdef __cplusplus
extern "C" {
#endif

struct xrt_device;

/*!
 * @defgroup drv_sbs_glasses Side by side XR glasses driver
 * @ingroup drv
 *
 * @brief Driver for XR glasses that show a side by side picture without lens
 * distortion. The head pose is fixed.
 */

/*!
 * Configuration of a pair of glasses.
 *
 * @ingroup drv_sbs_glasses
 */
struct sbs_glasses_config
{
	char device[32]; // preset name as given
	uint32_t width;  // whole screen, pixels
	uint32_t height;
	float refresh_hz;
	float fov_diag_deg; // per eye, diagonal
};

// Fills out from a preset name. Returns false and leaves out untouched for an unknown name.
bool
sbs_glasses_preset(const char *name, struct sbs_glasses_config *out);

// Preset from SBS_GLASSES_DEVICE (default "viture-pro-xr"), then SBS_GLASSES_FOV_DIAG_DEG,
// SBS_GLASSES_WIDTH, SBS_GLASSES_HEIGHT, and SBS_GLASSES_REFRESH_HZ where set and valid.
void
sbs_glasses_config_from_env(struct sbs_glasses_config *out);

// Applies the same validity rules to a config built by hand. Returns how many fields were replaced.
int
sbs_glasses_config_sanitize(struct sbs_glasses_config *cfg);

// Symmetric field of view for one eye of eye_w by eye_h pixels.
void
sbs_glasses_fov_from_diag(float diag_deg, uint32_t eye_w, uint32_t eye_h, struct xrt_fov *out);

/*!
 * Create the HMD device. Invalid fields in @p cfg are replaced as by
 * @ref sbs_glasses_config_sanitize, the caller's struct is not changed.
 *
 * @ingroup drv_sbs_glasses
 */
struct xrt_device *
sbs_glasses_hmd_create(const struct sbs_glasses_config *cfg);

/*!
 * @dir drivers/sbs_glasses
 *
 * @brief @ref drv_sbs_glasses files.
 */

#ifdef __cplusplus
}
#endif
