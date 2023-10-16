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

/** @addtogroup netstandby_msg_datatypes @{ */
#include <netstandby_msg_if.h>
#include <sys/time.h>

/*
 *netstandby_cmd_status
 */
enum netstandby_cmd_status {
	NETSTANDBY_CMD_STATUS_SUCCESS = 0,		/**< Command success */
	NETSTANDBY_CMD_STATUS_DAEMON_ALREADY_STARTED,	/**< Deamon is already running */
	NETSTANDBY_CMD_STATUS_OVERRIDE_STOP_FAIL,	/**< Override deamon stop fail */
	NETSTANDBY_CMD_STATUS_PID_INVALID,		/**< Process ID invalid */
	NETSTANDBY_CMD_STATUS_SOCKET_FAIL,		/**< Socket open failed */
	NETSTANDBY_CMD_STATUS_FORK_FAIL,		/**< Fork of child process failed */
	NETSTANDBY_CMD_STATUS_SOCK_OPEN_FAIL,		/**< Socket open command failed */
	NETSTANDBY_CMD_STATUS_SOCK_SEND_FAIL,		/**< Socket send command failed */
	NETSTANDBY_CMD_STATUS_CHILD_SSID_FAIL,          /**< Child SSID set failed */
	NETSTANDBY_CMD_STATUS_MAX,			/**< Maximum status */
};

/*
 *netstandby_system_state
 */
enum netstandby_system_state {
	NETSTANDBY_SYSTEM_INIT_STATE = 0,		/**< netstandby system init state */
	NETSTANDBY_SYSTEM_ENTER_IN_PROGRESS,            /**< netstandby system enter in progress */
	NETSTANDBY_SYSTEM_ENTER_COMPLETE,               /**< netstandby system in enter complete state */
	NETSTANDBY_SYSTEM_EXIT_IN_PROGRESS,             /**< netstandby system exit in progress */
	NETSTANDBY_SYSTEM_TRIGGER_IN_PROGRESS,          /**< netstandby system handling trigger from SS */
	NETSTANDBY_SYSTEM_EXIT_COMPLETE,                /**< netstandby system in exit complete state */
	NETSTANDBY_SYSTEM_MAX,
};

/*
<<<<<<< HEAD   (a0f01f [net-standby] Introduced tiny state machine in kernel)
 * netstandby_avg_time
=======
 * netstandby_status_info
>>>>>>> CHANGE (c5e337 [qca-net-standby] Re-align data structures.)
 */
struct netstandby_status_info {
	int num_enter;                          /**< Number of times system entered netstandby mode */
	int num_exit;                           /**< Number of times system exited netstandby mode */
	int num_exit_retry;                     /**< Number of times exit retried for SS */
	unsigned long avg_enter_time;           /**< Average enter time */
	unsigned long avg_exit_time;            /**< Average exit time */
	enum netstandby_system_state state;     /**< State of the daemon */
};

/*
 * netstandby_subsystem_info
 */
struct netstandby_subsystem_info {
	struct netstandby_status_info wifi_system;   /**< Stats structure for wifi SS */
	struct netstandby_status_info nss_system;    /**< Stats structure for NSS SS */
	struct netstandby_status_info bsp_system;    /**< Stats structure for BSP SS */
};

/*
 * netstandby_status
 */
struct netstandby_system_info {
	struct netstandby_status_info system_info;        /**< Status at system level */
	struct netstandby_subsystem_info subsystem_info;      /**< Status at sub system level */
	pid_t status_process_pid;       /** < Internal usage */
};

typedef void (*netstandby_cb_t)(enum netstandby_system_state status);

/*
 * Start the daemon and register the callback
 *
 * @param[in]  netstandby_cb_t callback
 *
 * @return
 * 0 - success error - failure
 */
enum netstandby_cmd_status netstandby_start(struct netstandby_rule *rule, netstandby_cb_t cb);

/*
 * Make the system to enter standby mode
 *
 * @param[in] rule rule
 *
 * @return
 * 0 - success error - failure
 */

enum netstandby_cmd_status netstandby_enter(struct netstandby_rule *rule);

/*
 * Make the system to exit standby mode
 *
 * @return
 * 0 - success error - failure
 */
enum netstandby_cmd_status netstandby_exit(struct netstandby_rule *rule);

/*
 * Status of netstandby daemon status
 *
 * @return
 * netstandby_user_standby_status
 */
enum netstandby_cmd_status netstandby_read_status(struct netstandby_system_info *daemon_status_info);

/*
 * Stop the netstandby daemon
 *
 * @return
 * None
 */
enum netstandby_cmd_status netstandby_stop(bool override_stop);

/** @} *//* end_addtogroup netstandby_msg_functions */

#endif /* __NETSTANDBY_USER_API_H__ */
