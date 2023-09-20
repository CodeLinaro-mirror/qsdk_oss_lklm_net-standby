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

#ifndef __NETSTANDBY_NL_USER_H__
#define __NETSTANDBY_NL_USER_H__

#define DAEMON_MAX      12
char netstandby_daemon_name[DAEMON_MAX] = "net_standby";

typedef void (*netstandby_nl_user_resp_cb_t)(void *user_ctx, struct netstandby_nl_msg *nl_msg, void *resp_ctx);

/**
 * Event callback for Network Standby.
 *
 * @param[in] user_ctx User context (provided at socket open).
 * @param[in] rule ACL rule.
 *
 * @return
 * None.
 */

/**
 * Network standby powersave response.
 */
struct netstandby_nl_user_resp {
	void *data;		/**< Response context. */
	netstandby_nl_user_resp_cb_t cb;	/**< Response callback. */
};

/**
 * Network standby powersave context.
 */
struct netstandby_nl_user_ctx {
	struct netstandby_nl_sock_ctx sock;	/**< NSS socket context. */
};

/** @} *//* end_addtogroup netstandby_nl_user_datatypes */
/** @addtogroup netstandby_nl_user_functions @{ */

#endif /* __NETSTANDBY_NL_USER_H__ */
