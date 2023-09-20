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

#define NETSTANDBY_NSS_ENTER_COMPLETE 0x1
#define NETSTANDBY_WIFI_ENTER_COMPLETE 0x2
#define NETSTANDBY_BSP_ENTER_COMPLETE 0x4
#define NETSTANDBY_ENTER_COMPLETE (NETSTANDBY_NSS_ENTER_COMPLETE | \
					NETSTANDBY_WIFI_ENTER_COMPLETE |  NETSTANDBY_BSP_ENTER_COMPLETE)

#define NETSTANDBY_NSS_EXIT_COMPLETE 0x8
#define NETSTANDBY_WIFI_EXIT_COMPLETE 0x10
#define NETSTANDBY_BSP_EXIT_COMPLETE 0x20
#define NETSTANDBY_EXIT_COMPLETE (NETSTANDBY_NSS_EXIT_COMPLETE | \
					NETSTANDBY_WIFI_EXIT_COMPLETE |  NETSTANDBY_BSP_EXIT_COMPLETE)

/*
 * netstandby_system_state
 */
enum netstandby_system_state {
	NETSTANDBY_SYSTEM_ENTER_IN_PROGRESS = 5,
	NETSTANDBY_SYSTEM_ENTER_COMPLETE,
	NETSTANDBY_SYSTEM_EXIT_IN_PROGRESS,
	NETSTANDBY_SYSTEM_EXIT_COMPLETE,
	NETSTANDBY_SYSTEM_TRIGGER_IN_PROGRESS,
};

/*
 * netstandby_subsystem_state
 */
enum netstandby_subsystem_state {
	NETSTANDBY_SUBSYSTEM_ENTER_IN_PROGRESS = 5,
	NETSTANDBY_SUBSYSTEM_ENTER_COMPLETE,
	NETSTANDBY_SUBSYSTEM_EXIT_IN_PROGRESS,
	NETSTANDBY_SUBSYSTEM_EXIT_COMPLETE,
};

/*
 * netstandby_all_subsystem_state
 */
struct netstandby_all_subsystem_states {
	enum netstandby_subsystem_state wifi_state;
	enum netstandby_subsystem_state nss_state;
	enum netstandby_subsystem_state bsp_state;
};

typedef void (*netstandby_cb_t)(enum netstandby_system_state status);

/*
 * User global context
 */
struct netstandby_daemon_state_machine {
	netstandby_cb_t call_back;
	pthread_mutex_t		lock;   /* Lock */
	uint32_t flags;
	int num_entry;
	int num_exit;
	struct netstandby_all_subsystem_states subsystem_state;
	enum netstandby_system_state daemon_system_state;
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
int netstandby_read_status();

/*
 * Stop the netstandby daemon
 *
 * @return
 * None
 */
int netstandby_stop();

/** @} *//* end_addtogroup netstandby_nl_functions */

#endif /* __NETSTANDBY_USER_API_H__ */
