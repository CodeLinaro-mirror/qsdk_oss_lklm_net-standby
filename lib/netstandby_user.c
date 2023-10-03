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
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <assert.h>
#include <fcntl.h>
#include <getopt.h>
#include <limits.h>
#include <linux/socket.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <linux/if_ether.h>
#include <signal.h>
#include <linux/netstandby.h>

/* Generic Netlink header */
#include <netlink/genl/ctrl.h>
#include <netlink/genl/family.h>
#include <netlink/genl/genl.h>

#include <netstandby_nl_if.h>
#include "include/netstandby_user_api.h"
#include "netstandby_nl_sock.h"
#include "netstandby_user.h"
#include <sys/msg.h>
#include <sys/ipc.h>
#include <sys/prctl.h>
#include <syslog.h>

static struct netstandby_daemon_state_machine netstandby_daemon;
static struct netstandby_nl_user_ctx netstandby_user_ctx;
static void netstandby_nl_resp(void *user_ctx, struct netstandby_nl_msg *msg, void *resp_ctx) __attribute__((unused));

/*
 * get_pid_of_app()
 *	Get the PID of the process
 */
int get_pid_of_app(char *app_name)
{
	int pid;
	char command[100];
	snprintf(command, sizeof(command), "pidof %s", app_name);

	FILE* fp = popen(command, "r");
	if (fp == NULL) {
		netstandby_nl_sock_log_warn("Error executing pidof for %s\n", app_name);
		return -1;
	}

	if (fscanf(fp, "%d", &pid) != 1) {
		netstandby_nl_sock_log_warn("Process not found: %s\n", app_name);
		return -1;
	} else {
		netstandby_nl_sock_log_info("PID of %s: %d \n", app_name, pid);
	}

	pclose(fp);
	return pid;
}

/*
 * netstandby_event_send
 *     Sending the event app
 */
enum netstandby_cmd_status netstandby_event_send(struct netstandby_nl_msg_info *msg_info, pid_t pid)
{
	int sock_fd;
	struct sockaddr_nl src_addr, dest_addr;
	struct nlmsghdr *nlh;
	struct iovec iov;
	struct msghdr msg;
	struct netstandby_nl_msg_info *msg_info_temp;

	if (pid == -1) {
		netstandby_nl_sock_log_warn("Error in pid\n");
		return NETSTANDBY_CMD_STATUS_PID_INVALID;
	}

	sock_fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_USER);
	if (sock_fd < 0) {
		netstandby_nl_sock_log_warn("Error opening nl_socket");
		return NETSTANDBY_CMD_STATUS_SOCKET_FAIL;
	}

	memset(&src_addr, 0, sizeof(src_addr));
	src_addr.nl_family = AF_NETLINK;
	src_addr.nl_pid = getpid();

	bind(sock_fd, (struct sockaddr *)&src_addr, sizeof(src_addr));

	memset(&dest_addr, 0, sizeof(dest_addr));
	dest_addr.nl_family = AF_NETLINK;
	dest_addr.nl_pid = pid;
	dest_addr.nl_groups = 0;

	nlh = (struct nlmsghdr *)malloc(NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info)));
	memset(nlh, 0, NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info)));
	nlh->nlmsg_len = NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info));
	nlh->nlmsg_pid = getpid();
	nlh->nlmsg_flags = 0;

    	msg_info_temp = (struct netstandby_nl_msg_info *)NLMSG_DATA(nlh);
	memcpy(msg_info_temp, msg_info, sizeof(struct netstandby_nl_msg_info));

	iov.iov_base = (void *)nlh;
	iov.iov_len = nlh->nlmsg_len;

	memset(&msg, 0, sizeof(msg));
	msg.msg_name = (void *)&dest_addr;
	msg.msg_namelen = sizeof(dest_addr);
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;

	sendmsg(sock_fd, &msg, 0);
	netstandby_nl_sock_log_info("Message sent to PID %d\n", pid);
	close(sock_fd);
	free(nlh);
	return NETSTANDBY_CMD_STATUS_SUCCESS;
}

/*
 * netstandby_nl_resp()
 *	Netlink response
 */
static void netstandby_nl_resp(void *user_ctx, struct netstandby_nl_msg *msg, void *resp_ctx)
{
	enum netstandby_ret ret = 0;

	if (!msg) {
		return;
	}

	uint8_t cmd = netstandby_nl_cmn_get_cmd_type(&msg->cm);
	switch (cmd) {
	case NETSTANDBY_NL_INIT_MSG:
		ret = msg->ret;
		if (ret != NETSTANDBY_RET_SUCCESS) {
			netstandby_nl_sock_log_warn("network standby init cfailed with error: %d\n", ret);
			return;
		}

		netstandby_nl_sock_log_info("standby init successfull\n");
		break;
	case NETSTANDBY_NL_ENTER_MSG:
		ret = msg->ret;
		if (ret != NETSTANDBY_RET_SUCCESS) {
			netstandby_nl_sock_log_warn("network standby enter failed with error: %d\n", ret);
			return;
		}

		netstandby_nl_sock_log_info("standby enter request successfull\n");
		break;
	case NETSTANDBY_NL_EXIT_MSG:
		ret = msg->ret;
		if (ret != NETSTANDBY_RET_SUCCESS) {
			netstandby_nl_sock_log_warn("network standby exit failed with error: %d\n", ret);
			return;
		}

		netstandby_nl_sock_log_info("standby exit command request successfull\n");
		break;
	case NETSTANDBY_NL_STATUS_MSG:
		ret = msg->ret;
		if (ret != NETSTANDBY_RET_SUCCESS) {
			netstandby_nl_sock_log_warn("network standby get status failed with error: %d\n", ret);
			return;
		}

		netstandby_nl_sock_log_info("standby get status is success\n");
		break;
	case NETSTANDBY_NL_STOP_MSG:
		ret = msg->ret;
		if (ret != NETSTANDBY_RET_SUCCESS) {
			netstandby_nl_sock_log_warn("netstandby stop failed with error: %d\n", ret);
			return;
		}

		netstandby_nl_sock_log_info("standby stop request successfull\n");
		break;
	default:
		netstandby_nl_sock_log_warn("unsupported message cmd type(%d)\n", cmd);
	}
}

/*
 * netstandby_nl_user_sock_cb()
 */
int netstandby_nl_user_sock_cb(struct nl_msg *msg, void *arg)
{
	pid_t pid = getpid();

	struct netstandby_nl_user_ctx *ctx = (struct netstandby_nl_user_ctx *)arg;
	struct netstandby_nl_sock_ctx *sock = &ctx->sock;

	struct netstandby_nl_msg *rule_msg = netstandby_nl_sock_get_data(msg);
	if (!rule_msg) {
		netstandby_nl_sock_log_warn("%d:failed to get Network standby header\n", pid);
		return NL_SKIP;
	}

	uint8_t cmd = netstandby_nl_cmn_get_cmd_type(&rule_msg->cm);

	switch (cmd) {
	case NETSTANDBY_NL_INIT_MSG:
	case NETSTANDBY_NL_ENTER_MSG:
	case NETSTANDBY_NL_EXIT_MSG:
	case NETSTANDBY_NL_STATUS_MSG:
	case NETSTANDBY_NL_STOP_MSG:
	{
		void *cb_data = netstandby_nl_cmn_get_cb_data(&rule_msg->cm, sock->family_id);
		if (!cb_data) {
			return NL_SKIP;
		}

		/*
		 * Note: The callback user can modify the CB content so it
		 * needs to locally save the response data for further use
		 * after the callback is completed
		 */
		struct netstandby_nl_user_resp resp;
		memcpy(&resp, cb_data, sizeof(struct netstandby_nl_user_resp));

		/*
		 * clear the ownership of the CB so that callback user can
		 * use it if needed
		 */
		netstandby_nl_cmn_clr_cb_owner(&rule_msg->cm);

		if (!resp.cb) {
			netstandby_nl_sock_log_info("%d:no network standby callback for cmd(%d)\n", pid, cmd);
			return NL_SKIP;
		}

		resp.cb(sock->user_ctx, rule_msg, resp.data);

		return NL_OK;
	}

	default:
		netstandby_nl_sock_log_warn("%d:unsupported message cmd type(%d)\n", pid, cmd);
		return NL_SKIP;
	}
}

/*
 * netstandby_nl_user_sock_open()
 *	this opens the NSS ACL NL nl_socket for usage
 */
int netstandby_nl_user_sock_open(struct netstandby_nl_user_ctx *ctx, void *user_ctx)
{
	pid_t pid = getpid();
	int error;
	if (!ctx) {
		netstandby_nl_sock_log_warn("%d: invalid parameters passed\n", pid);
		return -EINVAL;
	}

	memset(ctx, 0, sizeof(*ctx));

	netstandby_nl_sock_set_family(&ctx->sock, NETSTANDBY_NL_FAMILY);
	netstandby_nl_sock_set_user_ctx(&ctx->sock, user_ctx);

	/*
	 * try opening the nl_socket with Linux
	 */
	error = netstandby_nl_sock_open(&ctx->sock, netstandby_nl_user_sock_cb);
	if (error) {
		netstandby_nl_sock_log_warn("%d:unable to open Network standby nl_socket, error(%d)\n", pid, error);
		goto fail;
	}

	return 0;
fail:
	memset(ctx, 0, sizeof(*ctx));
	return error;
}

/*
 * netstandby_nl_user_sock_close()
 *	close the network standby NL nl_socket
 */
void netstandby_nl_user_sock_close(struct netstandby_nl_user_ctx *ctx)
{
	netstandby_nl_sock_close(&ctx->sock);
}

/*
 * netstandby_nl_user_sock_send()
 *	register callback and send the ACL message synchronously through the nl_socket
 */
int netstandby_nl_user_sock_send(struct netstandby_nl_user_ctx *ctx, struct netstandby_nl_msg *msg, netstandby_nl_user_resp_cb_t cb)
{
	int32_t family_id = ctx->sock.family_id;
	struct netstandby_nl_user_resp *resp;
	pid_t pid = getpid();
	bool has_resp = false;
	int error;

	if (!msg) {
		netstandby_nl_sock_log_warn("%d:invalid Network standby rule\n", pid);
		return -ENOMEM;
	}

	if (cb) {
		netstandby_nl_cmn_set_cb_owner(&msg->cm, family_id);

		resp = netstandby_nl_cmn_get_cb_data(&msg->cm, family_id);
		assert(resp);

		resp->data = NULL;
		resp->cb = cb;
		has_resp = true;
	}

	error = netstandby_nl_sock_send(&ctx->sock, &msg->cm, msg, has_resp);
	if (error) {
		netstandby_nl_sock_log_warn("%d:failed to send Network standby rule, error(%d)\n", pid, error);
		return error;
	}

	return 0;
}

/*
 * netstandby_init_rule()
 *      Init the rule message
 */
void netstandby_init_rule(struct netstandby_nl_msg *msg_rule, enum netstandby_nl_msg_type type)
{
	if (type >= NETSTANDBY_NL_MAX_MSG) {
		netstandby_nl_sock_log_warn("Incorrect rule type\n");
		return;
	}

	netstandby_nl_rule_init(msg_rule, type);
}


/*
 * netstandby_exit_internal()
 */
int netstandby_exit_internal(struct netstandby_rule *rule, enum netstandby_subsystem_type type){
	struct netstandby_nl_msg rule_msg = {0};
	int error;

	netstandby_init_rule(&rule_msg, NETSTANDBY_NL_EXIT_MSG);
	memcpy(&rule_msg.rule, rule, sizeof(struct netstandby_rule));
	error = netstandby_nl_user_sock_open(&netstandby_user_ctx, NULL);
	if (error < 0) {
		netstandby_nl_sock_log_warn("Failed to open Network standby nl_socket; error(%d)\n", error);
		return error;
	}

	rule_msg.type = type;

	/*
	 * send message
	 */
	error = netstandby_nl_user_sock_send(&netstandby_user_ctx, &rule_msg, netstandby_nl_resp);
	if (error < 0) {
		netstandby_nl_sock_log_warn("Unable to send message\n");
		netstandby_nl_user_sock_close(&netstandby_user_ctx);
		return error;
	}

	/*
	 * close the nl_socket
	 */
	netstandby_nl_user_sock_close(&netstandby_user_ctx);
	return error;
}

/*
 * netstandby_exit()
 * 	Exit the system from standby mode
 */
enum netstandby_cmd_status netstandby_exit(){
	struct netstandby_nl_msg_info msg_info = {0};
	pid_t pid;

	msg_info.event_type = NETSTANDBY_NL_CLI_EVENT_EXIT;
	pid = get_pid_of_app(netstandby_daemon_name);
	return netstandby_event_send(&msg_info, pid);
}

/*
 * netstandby_enter_internal()
 */
int netstandby_enter_internal(struct netstandby_rule *rule, enum netstandby_subsystem_type type){
	struct netstandby_nl_msg rule_msg = {0};
	int error = 0;

	netstandby_init_rule(&rule_msg, NETSTANDBY_NL_ENTER_MSG);
	memcpy(&rule_msg.rule, rule, sizeof(struct netstandby_rule));

	error = netstandby_nl_user_sock_open(&netstandby_user_ctx, NULL);
	if (error < 0) {
		netstandby_nl_sock_log_warn("Failed to open Network standby nl_socket; error(%d)\n", error);
		return error;
	}

	rule_msg.type = type;

	/*
	 * send message
	 */
	error = netstandby_nl_user_sock_send(&netstandby_user_ctx, &rule_msg, netstandby_nl_resp);
	if (error < 0) {
		netstandby_nl_sock_log_warn("Unable to send message\n");
		netstandby_nl_user_sock_close(&netstandby_user_ctx);
		return error;
	}

	netstandby_nl_user_sock_close(&netstandby_user_ctx);

	return error;
}

/*
 * netstandby_enter()
 * 	Enter the system to standby mode
 */
enum netstandby_cmd_status netstandby_enter(struct netstandby_rule *rule){
	struct netstandby_nl_msg_info msg_info = {0};
	pid_t pid;

	msg_info.event_type = NETSTANDBY_NL_CLI_EVENT_ENTER;
	memcpy(&msg_info.ns_msg.rule, rule, sizeof(struct netstandby_rule));

	pid = get_pid_of_app(netstandby_daemon_name);
	return netstandby_event_send(&msg_info, pid);
}

/*
 * is_received_event_valid
 * 	Check whether the event is valid or not
 */

bool is_received_event_valid(struct netstandby_daemon_state_machine *netstandby_daemon,
			     struct netstandby_nl_msg_info *ns_msg_info) {

	if ((ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_ENTER) &&
	   ((netstandby_daemon->netstandby_daemon_status.netstandby_system.state
	     == NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE) ||
	    (netstandby_daemon->netstandby_daemon_status.netstandby_system.state
	     == NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS) ||
	    (netstandby_daemon->netstandby_daemon_status.netstandby_system.state
	     == NETSTANDBY_NL_SYSTEM_TRIGGER_IN_PROGRESS))) {
		return false;
	}

	if ((ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_EXIT) &&
	   ((netstandby_daemon->netstandby_daemon_status.netstandby_system.state
	     == NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE) ||
	    (netstandby_daemon->netstandby_daemon_status.netstandby_system.state
	     == NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS) ||
	    (netstandby_daemon->netstandby_daemon_status.netstandby_system.state
	     == NETSTANDBY_NL_SYSTEM_TRIGGER_IN_PROGRESS))) {
		return false;
	}

	if (ns_msg_info->event_type == NETSTANDBY_NL_KERNEL_EVENT) {
		int32_t received_event = ns_msg_info->ns_msg.param.event_type;
		if ((received_event == NETSTANDBY_NOTIF_TRIGGER) &&
		   ((netstandby_daemon->netstandby_daemon_status.netstandby_system.state ==
		     NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE) ||
		   (netstandby_daemon->netstandby_daemon_status.netstandby_system.state ==
		    NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS) ||
		   (netstandby_daemon->netstandby_daemon_status.netstandby_system.state ==
		    NETSTANDBY_NL_SYSTEM_TRIGGER_IN_PROGRESS) ||
		   (netstandby_daemon->netstandby_daemon_status.netstandby_system.state ==
                   NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS))) {
			return false;
		}
	}

	return true;
}

unsigned long netstandby_compute_time_diff(struct timeval *end, struct timeval *start) {
	return ((end->tv_sec * 1000000) + end->tv_usec) - ((start->tv_sec * 1000000) + start->tv_usec);
}

/*
 * netstandby_update_daemon_subsystem_state
 * 	Update the sub system state
 */
void netstandby_update_daemon_subsystem_state(struct netstandby_daemon_state_machine *netstandby_daemon,
					      enum netstandby_subsystem_type subsystem_type,
					      enum netstandby_nl_system_state system_state) {
	unsigned long time_diff;

	if (subsystem_type == NETSTANDBY_SUBSYSTEM_TYPE_NSS) {
		netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.state = system_state;
		if (system_state == NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE) {
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.num_enter++;
			time_diff = netstandby_compute_time_diff(&netstandby_daemon->subsystem.nss_system_ts.enter_done,
								 &netstandby_daemon->subsystem.nss_system_ts.enter_start);
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.avg_enter_time =
			(netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.avg_enter_time
			 + time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.num_enter;
		} else if (system_state == NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE) {
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.num_exit++;
			time_diff = netstandby_compute_time_diff(&netstandby_daemon->subsystem.nss_system_ts.exit_done,
								 &netstandby_daemon->subsystem.nss_system_ts.exit_start);
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.avg_exit_time =
			(netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.avg_exit_time
			+ time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.nss_system.num_exit;
		}
	} else if (subsystem_type == NETSTANDBY_SUBSYSTEM_TYPE_WIFI) {
		netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.state = system_state;
		if (system_state == NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE) {
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.num_enter++;
			time_diff = netstandby_compute_time_diff(&netstandby_daemon->subsystem.wifi_system_ts.enter_done,
								 &netstandby_daemon->subsystem.wifi_system_ts.enter_start);
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.avg_enter_time =
			(netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.avg_enter_time
			+ time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.num_enter;
		} else if (system_state == NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE) {
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.num_exit++;
			time_diff = netstandby_compute_time_diff(&netstandby_daemon->subsystem.wifi_system_ts.exit_done,
								 &netstandby_daemon->subsystem.wifi_system_ts.exit_start);
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.avg_exit_time =
			(netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.avg_exit_time
			+ time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.wifi_system.num_exit;
		}
	} else {
		netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.state = system_state;
		if (system_state == NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE) {
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.num_enter++;
			time_diff = netstandby_compute_time_diff(&netstandby_daemon->subsystem.bsp_system_ts.enter_done,
								 &netstandby_daemon->subsystem.bsp_system_ts.enter_start);
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.avg_enter_time =
			(netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.avg_enter_time
			 + time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.num_enter;
		} else if (system_state == NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE) {
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.num_exit++;
			time_diff = netstandby_compute_time_diff(&netstandby_daemon->subsystem.bsp_system_ts.exit_done,
								 &netstandby_daemon->subsystem.bsp_system_ts.exit_start);
			netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.avg_exit_time =
			(netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.avg_exit_time
			 + time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_subsystem.bsp_system.num_exit;
		}
	}
}

/*
 * netstandby_update_daemon_state
 * 	Update the daemon state
 */
void netstandby_update_daemon_system_state(struct netstandby_daemon_state_machine *netstandby_daemon,
					   enum netstandby_nl_system_state system_state) {
	unsigned long time_diff;

	netstandby_daemon->netstandby_daemon_status.netstandby_system.state = system_state;
	if (system_state == NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE) {
		netstandby_daemon->netstandby_daemon_status.netstandby_system.num_enter++;
		time_diff = netstandby_compute_time_diff(&netstandby_daemon->netstandby_daemon_ts.enter_done,
							 &netstandby_daemon->netstandby_daemon_ts.enter_start);
		netstandby_daemon->netstandby_daemon_status.netstandby_system.avg_enter_time =
			(netstandby_daemon->netstandby_daemon_status.netstandby_system.avg_enter_time + time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_system.num_enter;
	} else if (system_state == NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE) {
		netstandby_daemon->netstandby_daemon_status.netstandby_system.num_exit++;
		time_diff = netstandby_compute_time_diff(&netstandby_daemon->netstandby_daemon_ts.exit_done,
							 &netstandby_daemon->netstandby_daemon_ts.exit_start);
                netstandby_daemon->netstandby_daemon_status.netstandby_system.avg_exit_time =
                        (netstandby_daemon->netstandby_daemon_status.netstandby_system.avg_exit_time + time_diff)/netstandby_daemon->netstandby_daemon_status.netstandby_system.num_exit;
	}
}

/*
 * netstandby_daemon_start()
 *	Start netstandby daemon
 */
void netstandby_daemon_start() {
	int fd;
	struct nlmsghdr *nlh = NULL;
	struct sockaddr_nl nladdr;
	struct iovec iov;
	fd_set rfds;
	struct timeval tv, error_time;
	unsigned long time_diff;
	struct msghdr msg;
	struct netstandby_rule last_rule = {0};
	struct netstandby_nl_msg nl_msg = {{0}};
	bool exit_ss = false;

	openlog("netstandby_daemon", LOG_CONS, LOG_DAEMON);

	pthread_mutex_init(&netstandby_daemon.lock, NULL);

	fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_USER);
	if (fd < 0) {
		netstandby_nl_sock_log_warn("nl_socket failed for custom netlink user(%d)\n", NETLINK_USER);
		return;
	}

	struct sockaddr_nl src_addr;
	memset(&src_addr, 0, sizeof(src_addr));
	src_addr.nl_family = AF_NETLINK;
	src_addr.nl_pid = getpid();

	bind(fd, (struct sockaddr *)&src_addr, sizeof(src_addr));

	nlh = (struct nlmsghdr *)malloc(NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info)));
	memset(nlh, 0, NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info)));
	nlh->nlmsg_len = NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info));
	nlh->nlmsg_pid = getpid();
	nlh->nlmsg_flags = 0;
	iov.iov_base = (void *)nlh;
	iov.iov_len = nlh->nlmsg_len;
	memset(&msg, 0, sizeof(msg));
	msg.msg_name = (void *)&nladdr;
	msg.msg_namelen = sizeof(nladdr);
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;

	setbuf(stdout, NULL);

	while (1) {
		pthread_mutex_lock(&netstandby_daemon.lock);

		if (netstandby_daemon.netstandby_daemon_status.netstandby_system.state ==
				NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS) {
			if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.state ==
			    NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS) {
				gettimeofday(&error_time, NULL);
				time_diff = netstandby_compute_time_diff(&error_time,
						&netstandby_daemon.subsystem.nss_system_ts.enter_start);
				if (time_diff > NETSTANDBY_NSS_ENTER_TIMEOUT_THRESHOLD) {
					exit_ss = true;
				}
			} else if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.state ==
				   NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS) {
				gettimeofday(&error_time, NULL);
				time_diff = netstandby_compute_time_diff(&error_time,
						&netstandby_daemon.subsystem.wifi_system_ts.enter_start);
				if (time_diff > NETSTANDBY_WIFI_ENTER_TIMEOUT_THRESHOLD) {
					exit_ss = true;
				}
			} else if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.bsp_system.state ==
				   NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS) {
				gettimeofday(&error_time, NULL);
				time_diff = netstandby_compute_time_diff(&error_time,
						&netstandby_daemon.subsystem.bsp_system_ts.enter_start);
				if (time_diff > NETSTANDBY_PLATFORM_ENTER_TIMEOUT_THRESHOLD) {
					exit_ss = true;
				}
			}

			if (exit_ss) {
				if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.state ==
				    NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE) {
					gettimeofday(&netstandby_daemon.subsystem.wifi_system_ts.exit_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
										 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
					netstandby_exit_internal(&last_rule, NETSTANDBY_SUBSYSTEM_TYPE_NSS);
				}

				if ((netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.state ==
				    NETSTANDBY_NL_SYSTEM_INIT_STATE) ||
				   (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.state ==
                                    NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS)) {
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
                                                                                 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
                                                                                 NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
				}

				if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.state
				    == NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE) {
					gettimeofday(&netstandby_daemon.subsystem.wifi_system_ts.exit_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
					netstandby_exit_internal(&last_rule, NETSTANDBY_SUBSYSTEM_TYPE_WIFI);
				}

				if ((netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.state ==
				    NETSTANDBY_NL_SYSTEM_INIT_STATE) ||
				    (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.state ==
                                    NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS)) {
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										 NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
				}

				if ((netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.bsp_system.state ==
				     NETSTANDBY_NL_SYSTEM_INIT_STATE) ||
				     (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.bsp_system.state ==
				     NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS)) {
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
										 NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
				}

				netstandby_update_daemon_system_state(&netstandby_daemon,
								      NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
				exit_ss = false;
			}
		} else if (netstandby_daemon.netstandby_daemon_status.netstandby_system.state ==
			   NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS) {
			if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.state ==
			    NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS) {
				gettimeofday(&error_time, NULL);
				time_diff = netstandby_compute_time_diff(&error_time,
						&netstandby_daemon.subsystem.nss_system_ts.exit_start);
				if ((time_diff > NETSTANDBY_NSS_EXIT_TIMEOUT_THRESHOLD) &&
				    (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.num_exit_retry
				     < NETSTANDBY_RETRY_THRESHOLD)) {
					gettimeofday(&netstandby_daemon.subsystem.nss_system_ts.exit_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
										 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
					netstandby_exit_internal(&last_rule, NETSTANDBY_SUBSYSTEM_TYPE_NSS);
					netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.num_exit_retry++;
				}
			} else if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.state ==
				   NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS) {
				gettimeofday(&error_time, NULL);
				time_diff = netstandby_compute_time_diff(&error_time,
					    &netstandby_daemon.subsystem.wifi_system_ts.exit_start);
				if ((time_diff > NETSTANDBY_WIFI_EXIT_TIMEOUT_THRESHOLD) &&
				    (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.num_exit_retry
				     < NETSTANDBY_RETRY_THRESHOLD)) {
					gettimeofday(&netstandby_daemon.subsystem.wifi_system_ts.exit_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
					netstandby_exit_internal(&last_rule, NETSTANDBY_SUBSYSTEM_TYPE_WIFI);
					netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.num_exit_retry++;
				}
			} else if (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.bsp_system.state ==
				   NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS) {
				gettimeofday(&error_time, NULL);
				time_diff = netstandby_compute_time_diff(&error_time,
						&netstandby_daemon.subsystem.bsp_system_ts.exit_start);
				if ((time_diff > NETSTANDBY_PLATFORM_EXIT_TIMEOUT_THRESHOLD) &&
				    (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.bsp_system.num_exit_retry
				     < NETSTANDBY_RETRY_THRESHOLD)) {
					gettimeofday(&netstandby_daemon.subsystem.bsp_system_ts.exit_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
										 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
					system("./etc/pm/power.d/netstandby.sh exit");
					sleep(2); /* Sleep is added to complete the USB script */
					netstandby_exit_internal(&last_rule, NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM);
					netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.bsp_system.num_exit_retry++;
				}
			}
			if ((netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.nss_system.num_exit_retry >= NETSTANDBY_RETRY_THRESHOLD) ||
			    (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.bsp_system.num_exit_retry >= NETSTANDBY_RETRY_THRESHOLD) ||
			    (netstandby_daemon.netstandby_daemon_status.netstandby_subsystem.wifi_system.num_exit_retry >= NETSTANDBY_RETRY_THRESHOLD)) {
					system("reboot -f");
			}
		}

		FD_ZERO(&rfds);
		FD_SET(fd, &rfds);
		tv.tv_sec = 5;
		tv.tv_usec = 0;
		select(fd+1, &rfds, NULL, NULL, &tv);

		if (!FD_ISSET(fd, &rfds)) {
			pthread_mutex_unlock(&netstandby_daemon.lock);
			continue;
		}

		if ((recvmsg(fd, &msg, 0)) > 0) {
			struct netstandby_nl_msg_info *ns_msg_info = (struct netstandby_nl_msg_info *)NLMSG_DATA(nlh);
			if (!is_received_event_valid(&netstandby_daemon, ns_msg_info)) {
				syslog(LOG_NOTICE,"Invalid case state %d \n", netstandby_daemon.netstandby_daemon_status.netstandby_system.state);
				pthread_mutex_unlock(&netstandby_daemon.lock);
				continue;
			}

			if (ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_ENTER) {
				gettimeofday(&netstandby_daemon.netstandby_daemon_ts.enter_start, NULL);
				gettimeofday(&netstandby_daemon.subsystem.nss_system_ts.enter_start, NULL);
				netstandby_update_daemon_subsystem_state(&netstandby_daemon,
									 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
									 NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS);
				netstandby_update_daemon_system_state(&netstandby_daemon,
								      NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS);
				memcpy(&last_rule, &ns_msg_info->ns_msg.rule, sizeof(struct netstandby_rule));
				netstandby_enter_internal(&ns_msg_info->ns_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_NSS);
				syslog(LOG_NOTICE,"CLI enter event enter start sec %lu usec %lu CB %p\n", netstandby_daemon.netstandby_daemon_ts.enter_start.tv_sec, netstandby_daemon.netstandby_daemon_ts.enter_start.tv_usec, netstandby_daemon.call_back);
				pthread_mutex_unlock(&netstandby_daemon.lock);
				continue;
			} else if (ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_EXIT) {
				gettimeofday(&netstandby_daemon.netstandby_daemon_ts.exit_start, NULL);
				gettimeofday(&netstandby_daemon.subsystem.bsp_system_ts.exit_start, NULL);
				netstandby_update_daemon_subsystem_state(&netstandby_daemon,
									 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
									 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
				netstandby_update_daemon_system_state(&netstandby_daemon,
									 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
				system("./etc/pm/power.d/netstandby.sh exit");
				sleep(2); /* Sleep is added to complete the USB script */
				memcpy(&last_rule, &ns_msg_info->ns_msg.rule, sizeof(struct netstandby_rule));
				netstandby_exit_internal(&ns_msg_info->ns_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM);
				syslog(LOG_NOTICE,"CLI enter exit BSP start sec %lu usec %lu sys exit sec %lu usec %lu\n",netstandby_daemon.subsystem.bsp_system_ts.exit_start.tv_sec, netstandby_daemon.subsystem.bsp_system_ts.exit_start.tv_usec, netstandby_daemon.netstandby_daemon_ts.exit_start.tv_sec, netstandby_daemon.netstandby_daemon_ts.exit_start.tv_usec);
				pthread_mutex_unlock(&netstandby_daemon.lock);
				continue;
			} else if (ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_STATUS_REQUEST) {
				struct netstandby_nl_msg_info ns_msg_send = {0};
				memcpy(&ns_msg_send.ns_msg.netstandby_status, &netstandby_daemon.netstandby_daemon_status, sizeof(struct netstandby_nl_status_info));
				syslog(LOG_NOTICE,"State of daemon is %d stats enter %d exit %d pid %d\n", ns_msg_send.ns_msg.netstandby_status.netstandby_system.state, ns_msg_send.ns_msg.netstandby_status.netstandby_system.num_enter, ns_msg_send.ns_msg.netstandby_status.netstandby_system.num_exit, ns_msg_info->ns_msg.netstandby_status.status_process_pid);
				pthread_mutex_unlock(&netstandby_daemon.lock);
				ns_msg_send.event_type = NETSTANDBY_NL_CLI_EVENT_STATUS_RESPONSE;
				netstandby_event_send(&ns_msg_send, ns_msg_info->ns_msg.netstandby_status.status_process_pid);
				continue;
			}

			int32_t received_event = ns_msg_info->ns_msg.param.event_type;
			int32_t type = ns_msg_info->ns_msg.param.system_type;
			syslog(LOG_NOTICE,"eventtype %d system_type: %d\n", received_event, type);

			switch (received_event) {
			case NETSTANDBY_NOTIF_ENTER_COMPLETE:
				if (type == NETSTANDBY_SUBSYSTEM_TYPE_NSS) {
					netstandby_daemon.enter_flags |= NETSTANDBY_NSS_ENTER_COMPLETE;
					gettimeofday(&netstandby_daemon.subsystem.nss_system_ts.enter_done, NULL);
					gettimeofday(&netstandby_daemon.subsystem.wifi_system_ts.enter_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										NETSTANDBY_SUBSYSTEM_TYPE_NSS,
										NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										 NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS);
					memcpy(&last_rule, &nl_msg.rule, sizeof(struct netstandby_rule));
					netstandby_enter_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_WIFI);
					syslog(LOG_NOTICE,"nss complete enter done sec %lu usec %lu wifi start sec %lu usec %lu\n",netstandby_daemon.subsystem.nss_system_ts.enter_done.tv_sec,netstandby_daemon.subsystem.nss_system_ts.enter_done.tv_usec, netstandby_daemon.subsystem.wifi_system_ts.enter_start.tv_sec, netstandby_daemon.subsystem.wifi_system_ts.enter_start.tv_usec);
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_WIFI) {
					netstandby_daemon.enter_flags |= NETSTANDBY_WIFI_ENTER_COMPLETE;
					gettimeofday(&netstandby_daemon.subsystem.wifi_system_ts.enter_done, NULL);
					gettimeofday(&netstandby_daemon.subsystem.bsp_system_ts.enter_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE);
					memcpy(&last_rule, &nl_msg.rule, sizeof(struct netstandby_rule));
					netstandby_enter_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
										 NETSTANDBY_NL_SYSTEM_ENTER_IN_PROGRESS);
					syslog(LOG_NOTICE,"wifi complete enter sec %lu usec %lu BSP start sec %lu usec %lu\n", netstandby_daemon.subsystem.wifi_system_ts.enter_done.tv_sec,netstandby_daemon.subsystem.wifi_system_ts.enter_done.tv_usec, netstandby_daemon.subsystem.bsp_system_ts.enter_start.tv_sec, netstandby_daemon.subsystem.bsp_system_ts.enter_start.tv_usec);
					system("./etc/pm/power.d/netstandby.sh enter");
					sleep(2); /* Sleep is added to complete the USB script */
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM) {
					netstandby_daemon.enter_flags |= NETSTANDBY_BSP_ENTER_COMPLETE;
					gettimeofday(&netstandby_daemon.subsystem.bsp_system_ts.enter_done, NULL);
                                        gettimeofday(&netstandby_daemon.netstandby_daemon_ts.enter_done, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
										NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE);
					netstandby_update_daemon_system_state(&netstandby_daemon,
									      NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE);
					syslog(LOG_NOTICE,"bsp complete enter sec %lu usec %lu system entered sec %lu usec %lu\n", netstandby_daemon.subsystem.bsp_system_ts.enter_done.tv_sec, netstandby_daemon.subsystem.bsp_system_ts.enter_done.tv_usec, netstandby_daemon.netstandby_daemon_ts.enter_done.tv_sec, netstandby_daemon.netstandby_daemon_ts.enter_done.tv_usec);
					if (netstandby_daemon.enter_flags == NETSTANDBY_ENTER_COMPLETE && netstandby_daemon.call_back) {
						syslog(LOG_NOTICE,"Invoking callback in Enter Event completion\n");
						netstandby_daemon.call_back(NETSTANDBY_NL_SYSTEM_ENTER_COMPLETE);
					} else if (netstandby_daemon.enter_flags == NETSTANDBY_ENTER_COMPLETE) {
						syslog(LOG_NOTICE,"Enter Event completion done addr %p\n", netstandby_daemon.call_back);
					}
				}
				break;

			case NETSTANDBY_NOTIF_EXIT_COMPLETE:
				if (type == NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM) {
                                        gettimeofday(&netstandby_daemon.subsystem.bsp_system_ts.exit_done, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
										 NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
					netstandby_daemon.exit_flags |= NETSTANDBY_BSP_EXIT_COMPLETE;
					gettimeofday(&netstandby_daemon.subsystem.wifi_system_ts.exit_start, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
                                                                                 NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
                                                                                 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
					memcpy(&last_rule, &nl_msg.rule, sizeof(struct netstandby_rule));
					netstandby_exit_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_WIFI);
					syslog(LOG_NOTICE,"bsp exit done sec %lu usec %lu exit wifi start sec %lu usec %lu\n", netstandby_daemon.subsystem.bsp_system_ts.exit_done.tv_sec, netstandby_daemon.subsystem.bsp_system_ts.exit_done.tv_usec, netstandby_daemon.subsystem.wifi_system_ts.exit_start.tv_sec, netstandby_daemon.subsystem.wifi_system_ts.exit_start.tv_usec);
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_WIFI) {
					netstandby_daemon.exit_flags |= NETSTANDBY_WIFI_EXIT_COMPLETE;
					gettimeofday(&netstandby_daemon.subsystem.wifi_system_ts.exit_done, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										 NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
                                                                                 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
                                                                                 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
					memcpy(&last_rule, &nl_msg.rule, sizeof(struct netstandby_rule));
					netstandby_exit_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_NSS);
					syslog(LOG_NOTICE,"wifi exit\n");
					gettimeofday(&netstandby_daemon.subsystem.nss_system_ts.exit_start, NULL);
					syslog(LOG_NOTICE,"wifi exit done sec %lu usec %lu NSS start sec %lu usec %lu\n", netstandby_daemon.subsystem.wifi_system_ts.exit_done.tv_sec,netstandby_daemon.subsystem.wifi_system_ts.exit_done.tv_usec, netstandby_daemon.subsystem.nss_system_ts.exit_start.tv_sec, netstandby_daemon.subsystem.nss_system_ts.exit_start.tv_usec);
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_NSS) {
					netstandby_daemon.exit_flags |= NETSTANDBY_NSS_EXIT_COMPLETE;
					gettimeofday(&netstandby_daemon.subsystem.nss_system_ts.exit_done, NULL);
					if (netstandby_daemon.exit_flags == NETSTANDBY_EXIT_COMPLETE && netstandby_daemon.call_back) {
						syslog(LOG_NOTICE,"Invoking callback in Exit Event completion\n");
						netstandby_daemon.call_back(NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
					} else if (netstandby_daemon.exit_flags == NETSTANDBY_EXIT_COMPLETE) {
						syslog(LOG_NOTICE,"Exit Event completion\n");
					}
					gettimeofday(&netstandby_daemon.netstandby_daemon_ts.exit_done, NULL);
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
										 NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
					netstandby_update_daemon_system_state(&netstandby_daemon,
									      NETSTANDBY_NL_SYSTEM_EXIT_COMPLETE);
					syslog(LOG_NOTICE,"nss exit sec %lu usec %lu system exit done sec %lu usec %lu\n", netstandby_daemon.subsystem.nss_system_ts.exit_done.tv_sec, netstandby_daemon.subsystem.nss_system_ts.exit_done.tv_usec, netstandby_daemon.netstandby_daemon_ts.exit_done.tv_sec, netstandby_daemon.netstandby_daemon_ts.exit_done.tv_usec);
				}
				break;

			case NETSTANDBY_NOTIF_TRIGGER:
				gettimeofday(&netstandby_daemon.netstandby_daemon_ts.exit_start, NULL);
				gettimeofday(&netstandby_daemon.subsystem.bsp_system_ts.exit_start, NULL);
				syslog(LOG_NOTICE,"Notifcation trigger sys exit start sec %lu usec %lu bsp exit sec %lu usec %lu\n", netstandby_daemon.netstandby_daemon_ts.exit_start.tv_sec, netstandby_daemon.netstandby_daemon_ts.exit_start.tv_usec, netstandby_daemon.subsystem.bsp_system_ts.exit_start.tv_sec, netstandby_daemon.subsystem.bsp_system_ts.exit_start.tv_usec);
				system("./etc/pm/power.d/netstandby.sh exit");
				sleep(2); /* Sleep is added to complete the USB script */
				memcpy(&last_rule, &nl_msg.rule, sizeof(struct netstandby_rule));
				netstandby_exit_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM);
				netstandby_update_daemon_subsystem_state(&netstandby_daemon,
									 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
									 NETSTANDBY_NL_SYSTEM_EXIT_IN_PROGRESS);
				netstandby_update_daemon_system_state(&netstandby_daemon,
								      NETSTANDBY_NL_SYSTEM_TRIGGER_IN_PROGRESS);
				break;
			default:
				netstandby_nl_sock_log_info("Default case\n");
				break;
			}
		}
		pthread_mutex_unlock(&netstandby_daemon.lock);
	}
}

/*
 * netstandby_read_status
 * 	Return the status of daemon
 */
enum netstandby_cmd_status netstandby_read_status(struct netstandby_status_info *daemon_status_info) {
	struct netstandby_nl_msg_info msg_info = {0};
	int sock_fd;
	struct sockaddr_nl src_addr, nladdr;
	struct nlmsghdr *nlh;
	struct iovec iov;
	struct msghdr msg;
	enum netstandby_cmd_status status;
	pid_t pid;

	/*
	 * Initialising the socket to receive status response from daemon
	 */
	sock_fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_USER);
	if (sock_fd < 0) {
		netstandby_nl_sock_log_warn("Error opening nl_socket");
		return NETSTANDBY_CMD_STATUS_SOCKET_FAIL;
	}

	memset(&src_addr, 0, sizeof(src_addr));
	src_addr.nl_family = AF_NETLINK;
	src_addr.nl_pid = getpid();

	bind(sock_fd, (struct sockaddr *)&src_addr, sizeof(src_addr));

	nlh = (struct nlmsghdr *)malloc(NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info)));
	memset(nlh, 0, NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info)));
	nlh->nlmsg_len = NLMSG_SPACE(sizeof(struct netstandby_nl_msg_info));
	nlh->nlmsg_pid = getpid();
	nlh->nlmsg_flags = 0;

	iov.iov_base = (void *)nlh;
	iov.iov_len = nlh->nlmsg_len;
	memset(&msg, 0, sizeof(msg));
	msg.msg_name = (void *)&nladdr;
	msg.msg_namelen = sizeof(nladdr);
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;

	pid = get_pid_of_app(netstandby_daemon_name);

	msg_info.event_type = NETSTANDBY_NL_CLI_EVENT_STATUS_REQUEST;
	msg_info.ns_msg.netstandby_status.status_process_pid = getpid();

	/*
	 * Send the request to daemon to get the status
	 */
	status = netstandby_event_send(&msg_info, pid);
       	if (status != NETSTANDBY_CMD_STATUS_SUCCESS) {
		return status;
	}

	/*
	 * Process the response received from the daemon
	 */
	if ((recvmsg(sock_fd, &msg, 0)) > 0) {
		struct netstandby_nl_msg_info *ns_msg_info = (struct netstandby_nl_msg_info *)NLMSG_DATA(nlh);
		if (ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_STATUS_RESPONSE) {
			memcpy(daemon_status_info, &ns_msg_info->ns_msg.netstandby_status,
					sizeof(struct netstandby_nl_status_info));
		}
	}

	return NETSTANDBY_CMD_STATUS_SUCCESS;
}

/*
 * netstandby_start()
 * 	Start the netstandby daemon
 */
enum netstandby_cmd_status netstandby_start(netstandby_cb_t cb) {
	int error;
	pid_t pid, sid;
	struct netstandby_nl_msg msg_rule = {{0}};
	int daemon_present = get_pid_of_app(netstandby_daemon_name);
	if (daemon_present > 0) {
		netstandby_nl_sock_log_warn("netstandby daemon is already started. Hence, not allowing to start the"
					    " daemon again\n");
		return NETSTANDBY_CMD_STATUS_DAEMON_ALREADY_STARTED;
	}

	pid = fork();

	if (pid < 0) {
		netstandby_nl_sock_log_warn("\nFork failed in standby application\n");
		return NETSTANDBY_CMD_STATUS_FORK_FAIL;
	} else if (pid > 0) {
		netstandby_init_rule(&msg_rule, NETSTANDBY_NL_INIT_MSG);

		error = netstandby_nl_user_sock_open(&netstandby_user_ctx, NULL);
		if (error < 0) {
			netstandby_nl_sock_log_warn("Failed to open Network standby nl_socket; error(%d)\n", error);
			return NETSTANDBY_CMD_STATUS_SOCK_OPEN_FAIL;
		}

		msg_rule.rule.msg.init.pid = pid;
		netstandby_nl_sock_log_info("pid is %d\n", msg_rule.rule.msg.init.pid);

		/*
		 * send message
		 */
		error = netstandby_nl_user_sock_send(&netstandby_user_ctx, &msg_rule, netstandby_nl_resp);
		if (error < 0) {
			netstandby_nl_sock_log_warn("Unable to send message\n");
			netstandby_nl_user_sock_close(&netstandby_user_ctx);
			return NETSTANDBY_CMD_STATUS_SOCK_SEND_FAIL;
		}

		netstandby_nl_user_sock_close(&netstandby_user_ctx);
	} else {
		// Create a new SID for the child process
		sid = setsid();
		if (sid < 0) {
			netstandby_nl_sock_log_warn("failure in setting ssid\n");
			return NETSTANDBY_CMD_STATUS_CHILD_SSID_FAIL;
		}

		if ((prctl(PR_SET_NAME, (unsigned long)netstandby_daemon_name)) < 0) {
			netstandby_nl_sock_log_warn("Updating the name to daemon process failed");
		}

		netstandby_daemon.call_back = cb;
		setbuf(stdout, NULL);
		netstandby_daemon_start();
	}

	return NETSTANDBY_CMD_STATUS_SUCCESS;
}

/*
 * netstandby_stop
 *	Stop the netstandby daemon
 */
enum netstandby_cmd_status netstandby_stop(bool override_stop) {
	struct netstandby_status_info daemon_status_info = {0};
	pid_t pid;
	struct netstandby_nl_msg msg_rule = {{0}};
	int error = 0;

	netstandby_read_status(&daemon_status_info);

	/*
	 * If override_stop flag is set, we should stop the daemon irrespective of the status of the SS
	 */
	if ((daemon_status_info.netstandby_system.state < NETSTANDBY_SYSTEM_INIT_STATE)
	    && (override_stop == false)) {
		netstandby_nl_sock_log_warn("System is in %d state and so, stop is not valid\n", daemon_status_info.netstandby_system.state);
		return NETSTANDBY_CMD_STATUS_OVERRIDE_STOP_FAIL;
	}

	netstandby_init_rule(&msg_rule, NETSTANDBY_NL_STOP_MSG);

	error = netstandby_nl_user_sock_open(&netstandby_user_ctx, NULL);
	if (error < 0) {
		netstandby_nl_sock_log_warn("Failed to open Network standby nl_socket; error(%d)\n", error);
		return NETSTANDBY_CMD_STATUS_SOCK_OPEN_FAIL;
	}

	/*
	 * send message
	 */
	error = netstandby_nl_user_sock_send(&netstandby_user_ctx, &msg_rule, netstandby_nl_resp);
	if (error < 0) {
		netstandby_nl_sock_log_warn("Unable to send message\n");
		netstandby_nl_user_sock_close(&netstandby_user_ctx);
		return NETSTANDBY_CMD_STATUS_SOCK_SEND_FAIL;
	}

	netstandby_nl_user_sock_close(&netstandby_user_ctx);

	pid = get_pid_of_app(netstandby_daemon_name);

	kill(pid, SIGTERM);
	netstandby_nl_sock_log_info("Daemon is stopped\n");
	return NETSTANDBY_CMD_STATUS_SUCCESS;
}
