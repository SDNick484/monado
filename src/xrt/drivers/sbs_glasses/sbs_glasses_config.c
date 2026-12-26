// Copyright 2026, Nick Andrade.
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  Presets, settings, and field of view math for side by side XR glasses.
 * @ingroup drv_sbs_glasses
 */

#include "math/m_mathinclude.h" // IWYU pragma: keep

#include "util/u_debug.h"
#include "util/u_logging.h"
#include "util/u_misc.h"

#include "sbs_glasses_interface.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define DEFAULT_PRESET "viture-pro-xr"

static const struct sbs_glasses_config presets[] = {
    {DEFAULT_PRESET, 3840, 1080, 60.0f, 43.0f},
    {"xreal-air-2-pro", 3840, 1080, 60.0f, 45.0f},
};

DEBUG_GET_ONCE_OPTION(device, "SBS_GLASSES_DEVICE", DEFAULT_PRESET)
DEBUG_GET_ONCE_OPTION(fov_diag_deg, "SBS_GLASSES_FOV_DIAG_DEG", NULL)
DEBUG_GET_ONCE_OPTION(width, "SBS_GLASSES_WIDTH", NULL)
DEBUG_GET_ONCE_OPTION(height, "SBS_GLASSES_HEIGHT", NULL)
DEBUG_GET_ONCE_OPTION(refresh_hz, "SBS_GLASSES_REFRESH_HZ", NULL)


/*
 *
 * Helper functions.
 *
 */

/*!
 * Anything that is not a whole number that fits returns zero, which no
 * validity rule accepts, so sanitize replaces it and warns.
 */
static uint32_t
parse_pixels(const char *str)
{
	char *end = NULL;
	long long value = strtoll(str, &end, 10);

	if (end == str || *end != '\0' || value < 0 || value > UINT32_MAX) {
		return 0;
	}

	return (uint32_t)value;
}

//! Same as @ref parse_pixels but for fractional values.
static float
parse_float(const char *str)
{
	char *end = NULL;
	float value = strtof(str, &end);

	if (end == str || *end != '\0') {
		return 0.0f;
	}

	return value;
}


/*
 *
 * Exported functions.
 *
 */

bool
sbs_glasses_preset(const char *name, struct sbs_glasses_config *out)
{
	for (size_t i = 0; i < ARRAY_SIZE(presets); i++) {
		if (strcmp(name, presets[i].device) == 0) {
			*out = presets[i];
			return true;
		}
	}

	return false;
}

int
sbs_glasses_config_sanitize(struct sbs_glasses_config *cfg)
{
	struct sbs_glasses_config fallback = presets[0];
	sbs_glasses_preset(cfg->device, &fallback);

	int replaced = 0;

	if (cfg->width < 2 || cfg->width % 2 != 0) {
		U_LOG_W("Invalid width %u, using %u", cfg->width, fallback.width);
		cfg->width = fallback.width;
		replaced++;
	}

	if (cfg->height < 1) {
		U_LOG_W("Invalid height %u, using %u", cfg->height, fallback.height);
		cfg->height = fallback.height;
		replaced++;
	}

	// Written so that NaN fails the check.
	if (!(cfg->refresh_hz >= 24.0f && cfg->refresh_hz <= 240.0f)) {
		U_LOG_W("Invalid refresh rate %f, using %f", cfg->refresh_hz, fallback.refresh_hz);
		cfg->refresh_hz = fallback.refresh_hz;
		replaced++;
	}

	if (!(cfg->fov_diag_deg >= 5.0f && cfg->fov_diag_deg <= 170.0f)) {
		U_LOG_W("Invalid diagonal field of view %f, using %f", cfg->fov_diag_deg, fallback.fov_diag_deg);
		cfg->fov_diag_deg = fallback.fov_diag_deg;
		replaced++;
	}

	return replaced;
}

void
sbs_glasses_config_from_env(struct sbs_glasses_config *out)
{
	const char *device = debug_get_option_device();
	if (!sbs_glasses_preset(device, out)) {
		U_LOG_W("Unknown device '%s', using '%s'", device, DEFAULT_PRESET);
		*out = presets[0];
	}

	const char *str = debug_get_option_fov_diag_deg();
	if (str != NULL) {
		out->fov_diag_deg = parse_float(str);
	}

	str = debug_get_option_width();
	if (str != NULL) {
		out->width = parse_pixels(str);
	}

	str = debug_get_option_height();
	if (str != NULL) {
		out->height = parse_pixels(str);
	}

	str = debug_get_option_refresh_hz();
	if (str != NULL) {
		out->refresh_hz = parse_float(str);
	}

	sbs_glasses_config_sanitize(out);
}

void
sbs_glasses_fov_from_diag(float diag_deg, uint32_t eye_w, uint32_t eye_h, struct xrt_fov *out)
{
	const double aspect = (double)eye_w / (double)eye_h;
	const double tan_diag = tan((double)diag_deg * (M_PI / 180.0) / 2.0);
	const double norm = sqrt(aspect * aspect + 1.0);

	const float horizontal = (float)atan(tan_diag * aspect / norm);
	const float vertical = (float)atan(tan_diag / norm);

	out->angle_left = -horizontal;
	out->angle_right = horizontal;
	out->angle_up = vertical;
	out->angle_down = -vertical;
}
