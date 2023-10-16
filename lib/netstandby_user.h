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

#define NETSTANDBY_NSS_ENTER_TIMEOUT_THRESHOLD 3000000 /* 3 sec */
#define NETSTANDBY_NSS_EXIT_TIMEOUT_THRESHOLD  1000000 /* 1 sec */
#define NETSTANDBY_WIFI_ENTER_TIMEOUT_THRESHOLD              120000000 /* 2 minutes */
#define NETSTANDBY_WIFI_EXIT_TIMEOUT_THRESHOLD              120000000 /* 2 minutes */
#define NETSTANDBY_PLATFORM_ENTER_TIMEOUT_THRESHOLD    5000000 /* 5 sec */
#define NETSTANDBY_PLATFORM_EXIT_TIMEOUT_THRESHOLD    5000000 /* 5 sec */
#define NETSTANDBY_RETRY_THRESHOLD      3

#define NETSTANDBY_NSS_ENTER_COMPLETE 0x1
#define NETSTANDBY_WIFI_ENTER_COMPLETE 0x2
#define NETSTANDBY_BSP_ENTER_COMPLETE 0x4
#define NETSTANDBY_ENTER_COMPLETE (NETSTANDBY_NSS_ENTER_COMPLETE | \
					NETSTANDBY_WIFI_ENTER_COMPLETE |  NETSTANDBY_BSP_ENTER_COMPLETE)

#define NETSTANDBY_NSS_EXIT_COMPLETE 0x1
#define NETSTANDBY_WIFI_EXIT_COMPLETE 0x2
#define NETSTANDBY_BSP_EXIT_COMPLETE 0x4
#define NETSTANDBY_EXIT_COMPLETE (NETSTANDBY_NSS_EXIT_COMPLETE | \
					NETSTANDBY_WIFI_EXIT_COMPLETE |  NETSTANDBY_BSP_EXIT_COMPLETE)
/*
 * netstandby_system_time_stamps
 */
struct netstandby_system_time_stamps {
	struct timeval enter_start;	/* Time structure to save the time stamp at the start of enter */
	struct timeval enter_done;	/* Time structure to save the time stamp after enter done */
	struct timeval exit_start;	/* Time structure to save the time stamp at the start of exit */
	struct timeval exit_done;	/* Time structure to save the time stamp after exit done */
};

/*
 * netstandby_all_subsystem_state
 */
struct netstandby_all_subsystem_states {
	struct netstandby_system_time_stamps wifi_system_ts;	/* Strcture to compute avg enter & exit time at wifi level */
	struct netstandby_system_time_stamps nss_system_ts;	/* Strcture to compute avg enter & exit time at NSS level */
	struct netstandby_system_time_stamps bsp_system_ts;	/* Strcture to compute avg enter & exit time at BSP level */
};

/*
 * User global context
 */
struct netstandby_daemon_state_machine {
	netstandby_cb_t call_back;	/* Call back registered by the user */
	pthread_mutex_t		lock;   /* Lock */
	uint8_t enter_flags;		/* Flags to track enter state at SS level */
	uint8_t exit_flags;		/* Flags to track exit state at SS level */
	struct netstandby_all_subsystem_states subsystem;	/* Tracks the time stamps at SS level */
	struct netstandby_system_time_stamps netstandby_daemon_ts;	/* Tracks the time stamp at daemon level */
	struct netstandby_nl_system_info netstandby_daemon_status;		/* Structure containing the status of all SS */
};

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
