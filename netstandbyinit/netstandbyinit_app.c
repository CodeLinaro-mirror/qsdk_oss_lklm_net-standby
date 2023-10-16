/*
 * Copyright (c) 2023, Qualcomm Innovation Center, Inc. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/*
 * @file netstandbyinit handler
 */

#include "netstandbyinit_hlos.h"
#include "netstandbyinit_param.h"
#include "netstandbyinit_app.h"

static int netstandbyinit_app_start(struct netstandbyinit_param *param, struct netstandbyinit_param_in *match);
static int netstandbyinit_app_stop(struct netstandbyinit_param *param, struct netstandbyinit_param_in *match);

/*
 * netstandbyinit option param
 * Added for populating the table and will not be used by the user
 * TODO: Need to explore whether this can be removed
 */
static struct netstandbyinit_param stop_params[NETSTANDBYINIT_APP_STOP_MAX] = {
	NETSTANDBYINIT_PARAM_INIT(NETSTANDBYINIT_APP_STOP_FORCE, "override_stop="),
};

/*
 * netstandbyinit start params
 */
static struct netstandbyinit_param start_params[NETSTANDBYINIT_APP_START_MAX] = {
	NETSTANDBYINIT_PARAM_INIT(NETSTANDBYINIT_APP_START_EVENT_CB, "event_cb_mode="),
};

/*
 * NOTE: whenever this table is updated, the 'enum netstandbyinit_app_cmd' should also get updated
 */
struct netstandbyinit_param netstandbyinit_app_params[NETSTANDBYINIT_APP_CMD_MAX] = {
	NETSTANDBYINIT_PARAMLIST_INIT("cmd=start", start_params, netstandbyinit_app_start),
	NETSTANDBYINIT_PARAMLIST_INIT("cmd=stop", stop_params, netstandbyinit_app_stop),
};

/*
 * netstandbyinit_call_back
 *      Call back registered in the library
 */
void netstandbyinit_callback(enum netstandby_system_state status)
{
        netstandbyinit_log_info("System entered %d state\n", status);
}

/*
 * netstandbyinit_app_stop
 * 	Stop the netstandbyinit app
 */
static int netstandbyinit_app_stop(struct netstandbyinit_param *param, struct netstandbyinit_param_in *match)
{
	enum netstandby_cmd_status status;
	bool override_stop = false;
	int error;
	struct netstandbyinit_param *sub_params;

	error = netstandbyinit_param_iter_tbl(param, match);

	sub_params = &param->sub_params[NETSTANDBYINIT_APP_STOP_FORCE];

	if (sub_params->valid == true) {
		error = netstandbyinit_param_get_bool(sub_params->data, &override_stop);
		if (error < 0) {
			netstandbyinit_log_error("Failed to get the param\n");
			return 0;
		}
	}

	netstandbyinit_log_info("Override flag is %d\n", override_stop);
	status = netstandby_stop(override_stop);
	if (status != NETSTANDBY_CMD_STATUS_SUCCESS) {
		netstandbyinit_log_error("Stopping the daemon is failed\n");
	}

	return 0;
}

/*
 * netstandbyinit_app_start
 *	Init the netstandbyinit app
 */
static int netstandbyinit_app_start(struct netstandbyinit_param *param, struct netstandbyinit_param_in *match)
{
	struct netstandby_rule rule = {0};
	enum netstandby_cmd_status status;
	struct netstandbyinit_param *sub_params;
	bool event_callback = false;
	int error;

	error = netstandbyinit_param_iter_tbl(param, match);

	sub_params = &param->sub_params[NETSTANDBYINIT_APP_START_EVENT_CB];
	if (sub_params->valid == true) {
		error = netstandbyinit_param_get_bool(sub_params->data, &event_callback);
		if (error < 0) {
			netstandbyinit_log_error("Failed to get the param\n");
			return 0;
		}
	}

	netstandbyinit_log_info("Event callback is %d\n", event_callback);
	if (event_callback) {
		status = netstandby_start(&rule, &netstandbyinit_callback);
	} else {
		status = netstandby_start(&rule, NULL);
	}

	if (status != NETSTANDBY_CMD_STATUS_SUCCESS) {
		netstandbyinit_log_error("Starting the daemon failed\n");
	}

	return 0;
}
