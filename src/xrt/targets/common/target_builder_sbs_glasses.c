// Copyright 2026, Nick Andrade.
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  Side by side XR glasses builder.
 * @ingroup xrt_iface
 */

#include "xrt/xrt_config_drivers.h"
#include "xrt/xrt_prober.h"
#include "xrt/xrt_tracking.h"
#include "xrt/xrt_system.h"

#include "util/u_misc.h"
#include "util/u_debug.h"

#include "target_builder_helpers.h"
#include "target_builder_interface.h"

#include "sbs_glasses/sbs_glasses_interface.h"


#ifndef XRT_BUILD_DRIVER_SBS_GLASSES
#error "Must only be built with XRT_BUILD_DRIVER_SBS_GLASSES set"
#endif

DEBUG_GET_ONCE_BOOL_OPTION(sbs_glasses_enabled, "SBS_GLASSES_ENABLE", false)


/*
 *
 * Member functions.
 *
 */

static const char *driver_list[] = {
    "sbs_glasses",
};

static xrt_result_t
sbs_glasses_estimate_system(struct xrt_builder *xb,
                            cJSON *config,
                            struct xrt_prober *xp,
                            struct xrt_builder_estimate *estimate)
{
	// The glasses are only a screen, there is nothing to probe for.
	estimate->certain.head = true;
	estimate->priority = 50; // The user asked for this, beat any detected headset.

	return XRT_SUCCESS;
}

static xrt_result_t
sbs_glasses_open_system_impl(struct xrt_builder *xb,
                             cJSON *config,
                             struct xrt_prober *xp,
                             struct xrt_tracking_origin *origin,
                             struct xrt_system_devices *xsysd,
                             struct xrt_frame_context *xfctx,
                             struct t_builder_options *tbo)
{
	struct sbs_glasses_config cfg;
	sbs_glasses_config_from_env(&cfg);

	struct xrt_device *head = sbs_glasses_hmd_create(&cfg);
	if (head == NULL) {
		return XRT_ERROR_DEVICE_CREATION_FAILED;
	}

	//! @todo Create a shared tracking origin on the system devices struct instead.
	head->tracking_origin->type = XRT_TRACKING_TYPE_OTHER; // Just anything other then none.

	// Add to device list, which owns the device from here on.
	xsysd->static_xdevs[xsysd->static_xdev_count++] = head;

	// Assign to role(s).
	tbo->head = head;

	return XRT_SUCCESS;
}

static void
sbs_glasses_destroy(struct xrt_builder *xb)
{
	free(xb);
}


/*
 *
 * 'Exported' functions.
 *
 */

struct xrt_builder *
t_builder_sbs_glasses_create(void)
{
	struct t_builder *ub = U_TYPED_CALLOC(struct t_builder);

	// xrt_builder fields.
	ub->base.estimate_system = sbs_glasses_estimate_system;
	ub->base.open_system = t_builder_open_system_static_roles;
	ub->base.destroy = sbs_glasses_destroy;
	ub->base.identifier = "sbs_glasses";
	ub->base.name = "Side by side glasses (external pose)";
	ub->base.driver_identifiers = driver_list;
	ub->base.driver_identifier_count = ARRAY_SIZE(driver_list);
	ub->base.exclude_from_automatic_discovery = !debug_get_bool_option_sbs_glasses_enabled();

	// t_builder fields.
	ub->open_system_static_roles = sbs_glasses_open_system_impl;

	return &ub->base;
}
