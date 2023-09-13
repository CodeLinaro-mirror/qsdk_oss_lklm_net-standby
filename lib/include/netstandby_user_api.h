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


#ifndef __NETSTANDBY_USER_API_H__
#define __NETSTANDBY_USER_API_H__

/** @addtogroup netstandby_nl_datatypes @{ */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/if.h>
#include <linux/in.h>
#include <linux/if_addr.h>
#include <linux/version.h>
#include <linux/if_vlan.h>
#include <linux/in.h>
#include <netstandby_nl_if.h>
#include <pthread.h>
#include <sys/time.h>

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

typedef void (*netstandby_cb_t)(enum netstandby_nl_system_state status);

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
	struct netstandby_nl_status_info netstandby_daemon_status;		/* Structure containing the status of all SS */
};

/**
 * Initializes rule message.
 *
 * @param[in] rule rule.
 * @param[in] type Command type.
 *
 * @return
 * None.
 */
void netstandby_init_rule(struct netstandby_nl_msg *nl_msg, enum netstandby_nl_msg_type type);

/*
 * Start the daemon and register the callback
 *
 * @param[in]  netstandby_cb_t callback
 *
 * @return
 * 0 - success error - failure
 */
int netstandby_start(netstandby_cb_t cb);

/*
 * Make the system to enter standby mode
 *
 * @param[in] rule rule
 *
 * @return
 * 0 - success error - failure
 */
int netstandby_enter(struct netstandby_rule *rule);

/*
 * Make the system to exit standby mode
 *
 * @return
 * 0 - success error - failure
 */
int netstandby_exit();

/*
 * Status of netstandby daemon status
 *
 * @return
 * netstandby_user_standby_status
 */
int netstandby_read_status(struct netstandby_nl_status_info *daemon_status_info);

/*
 * Stop the netstandby daemon
 *
 * @return
 * None
 */
int netstandby_stop(bool override_stop);

/** @} *//* end_addtogroup netstandby_nl_functions */

#endif /* __NETSTANDBY_USER_API_H__ */
