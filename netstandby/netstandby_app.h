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

#ifndef __NETSTANDBY_APP_H
#define __NETSTANDBY_APP_H
#define NETSTANDBY_APP_HDR_VERSION 4

/*
 * netstandby option params
 */
enum netstandby_app_option_params {
	NETSTANDBY_APP_PARAM_OPTION = 0,
	NETSTANDBY_APP_PARAM_OPTION_MAX
};

/*
 * netstandby enter params
 */
enum netstandby_app_enter_params {
	NETSTANDBY_DEV_NAME = 0,	/* Dev name */
#if defined(MIAMI_PORT_ERP)
	NETSTANDBY_PORT_ID,	/* Port Id for manahatan */
#endif
	NETSTANDBY_ACL_RULE_ID,	/* ACL rule ID */
	NETSTANDBY_ACL_RULE_ADD_PROTOCOL,	/* Proctol */
	NETSTANDBY_ACL_RULE_ADD_SMAC,	/* Source mac */
	NETSTANDBY_ACL_RULE_ADD_DMAC,	/* Destination mac */
	NETSTANDBY_ACL_RULE_IS_V6,		/* Is IPV6 */
	NETSTANDBY_ACL_RULE_ADD_SIP,	/* Source IP */
	NETSTANDBY_ACL_RULE_ADD_DIP,	/* Destination IP */
	NETSTANDBY_ENTER_MAX
};

/*
 * netstandby app commands
 */
enum netstandby_app_cmd {
	NETSTANDBY_APP_ENTER = 0,	/* Enter the netstandby mode */
	NETSTANDBY_APP_EXIT,	/* Exit the netstandby mode */
	NETSTANDBY_APP_STATUS,	/* Status of netstandby app */
	NETSTANDBY_APP_CMD_MAX
};

#endif /* __NETSTANDBY_APP_H*/
