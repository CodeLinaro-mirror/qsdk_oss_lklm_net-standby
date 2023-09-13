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

#ifndef __NETSTANDBYINIT_APP_H
#define __NETSTANDBYINIT_APP_H
#define NETSTANDBYINIT_APP_HDR_VERSION 4

/*
 * netstandbyinit stop params
 */
enum netstandbyinit_app_stop_params {
	NETSTANDBYINIT_APP_STOP_FORCE = 0,	/* Override flag for stopping the daemon */
	NETSTANDBYINIT_APP_STOP_MAX
};

/*
 * netstandbyinit starts params
 */
enum netstandbyinit_app_start_params {
	NETSTANDBYINIT_APP_START_EVENT_CB = 0,	/* Callback config in damemon */
	NETSTANDBYINIT_APP_START_MAX
};

/*
 * netstandbyinit app command params
 */
enum netstandbyinit_app_cmd {
	NETSTANDBYINIT_APP_START = 0,	/* Start the netstandbyinit app */
	NETSTANDBYINIT_APP_STOP,	/* Stop the standny app */
	NETSTANDBYINIT_APP_CMD_MAX
};

#endif /* __NETSTANDBYINIT_APP_H*/
