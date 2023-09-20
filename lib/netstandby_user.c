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
#include <syslog.h>
#include <sys/types.h>
#include <unistd.h>
#include <linux/if_ether.h>
#include <signal.h>
#include <linux/netstandby.h>

/* Generic Netlink header */
#include <netlink/genl/ctrl.h>
#include <netlink/genl/family.h>
#include <netlink/genl/genl.h>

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
		return 1;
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
void netstandby_event_send(struct netstandby_nl_msg_info *msg_info, char *app_name)
{
	int sock_fd;
	struct sockaddr_nl src_addr, dest_addr;
	struct nlmsghdr *nlh;
	struct iovec iov;
	struct msghdr msg;
	struct netstandby_nl_msg_info *msg_info_temp;

	int pid;

	pid = get_pid_of_app(app_name);

	if (pid == -1) {
		netstandby_nl_sock_log_warn("Error in pid\n");
		return;
	}

	sock_fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_USER);
	if (sock_fd < 0) {
		netstandby_nl_sock_log_warn("Error opening nl_socket");
		return;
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
	close(sock_fd);
	free(nlh);
}

/*
 * netstandby_daemon_stop()
 *	Stop netstandby daemon task
 */
void netstandby_daemon_stop()
{
	int pid = get_pid_of_app(netstandby_daemon_name);
	kill(pid, SIGTERM);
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
 */
int netstandby_exit(){
	struct netstandby_nl_msg_info msg_info = {0};

	msg_info.event_type = NETSTANDBY_NL_CLI_EVENT_EXIT;
	netstandby_event_send(&msg_info, netstandby_daemon_name);
	return 0;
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
 */
int netstandby_enter(struct netstandby_rule *rule){
	struct netstandby_nl_msg_info msg_info = {0};

	msg_info.event_type = NETSTANDBY_NL_CLI_EVENT_ENTER;
	memcpy(&msg_info.ns_msg.rule, rule, sizeof(struct netstandby_rule));

	netstandby_event_send(&msg_info, netstandby_daemon_name);
	return 0;
}

/*
 * netstandby_init_rule()
 *      Init the rule message
 */
void netstandby_init_rule(struct netstandby_nl_msg *msg_rule, enum netstandby_nl_msg_type type)
{
	if (type >= NETSTANDBY_MAX_MSG) {
		netstandby_nl_sock_log_warn("Incorrect rule type\n");
		return;
	}

	netstandby_nl_rule_init(msg_rule, type);
}

/*
 * is_received_event_valid
 * 	Check whether the event is valid or not
 */

bool is_received_event_valid(struct netstandby_daemon_state_machine *netstandby_daemon,
			     struct netstandby_nl_msg_info *ns_msg_info) {

	if ((ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_ENTER) &&
	   ((netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_ENTER_COMPLETE) ||
	    (netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_ENTER_IN_PROGRESS) ||
	    (netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_TRIGGER_IN_PROGRESS))) {
		return false;
	}

	if ((ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_EXIT) &&
	   ((netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_EXIT_COMPLETE) ||
	    (netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_EXIT_IN_PROGRESS) ||
	    (netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_TRIGGER_IN_PROGRESS))) {
		return false;
	}

	if (ns_msg_info->event_type == NETSTANDBY_NL_KERNEL_EVENT) {
		int32_t received_event = ns_msg_info->ns_msg.param.event_type;
		if ((received_event == NETSTANDBY_NOTIF_TRIGGER) &&
		   ((netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_EXIT_COMPLETE) ||
		   (netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_EXIT_IN_PROGRESS) ||
		   (netstandby_daemon->daemon_system_state == NETSTANDBY_SYSTEM_TRIGGER_IN_PROGRESS))) {
	//		syslog(LOG_NOTICE," type %d receivent event %d sys state %d\n",ns_msg_info->ns_msg.param.system_type, received_event, netstandby_daemon->daemon_system_state);
			return false;
		}
	}

	return true;
}

/*
 * netstandby_update_daemon_subsystem_state
 * 	Update the sub system state
 */
void netstandby_update_daemon_subsystem_state(struct netstandby_daemon_state_machine *netstandby_daemon,
					      enum netstandby_subsystem_type subsystem_type,
					      enum netstandby_subsystem_state subsystem_state) {

	if (subsystem_type == NETSTANDBY_SUBSYSTEM_TYPE_NSS) {
		netstandby_daemon->subsystem_state.nss_state = subsystem_state;
	} else if (subsystem_type == NETSTANDBY_SUBSYSTEM_TYPE_WIFI) {
		netstandby_daemon->subsystem_state.wifi_state = subsystem_state;
	} else {
		netstandby_daemon->subsystem_state.bsp_state = subsystem_state;
	}
}

/*
 * netstandby_update_daemon_state
 * 	Update the daemon state
 */
void netstandby_update_daemon_system_state(struct netstandby_daemon_state_machine *netstandby_daemon,
					   enum netstandby_system_state system_state) {

	netstandby_daemon->daemon_system_state = system_state;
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
	struct msghdr msg;
//	struct netstandby_rule rule = {0};
	struct netstandby_nl_msg nl_msg = {{0}};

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
		if ((recvmsg(fd, &msg, MSG_DONTWAIT)) > 0) {
			struct netstandby_nl_msg_info *ns_msg_info = (struct netstandby_nl_msg_info *)NLMSG_DATA(nlh);
			if (!is_received_event_valid(&netstandby_daemon, ns_msg_info)) {
			//	syslog(LOG_NOTICE," Invalid case state %d \n", netstandby_daemon.daemon_system_state);
				continue;
			}
			if (ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_ENTER) {
				syslog(LOG_NOTICE,"CLI enter event case devname %s cnt %d addr %p cb addr %p\n", ns_msg_info->ns_msg.rule.msg.enter.designated_wakeup_intf[0], ns_msg_info->ns_msg.rule.msg.enter.iface_cnt, &netstandby_daemon, netstandby_daemon.call_back);
				netstandby_update_daemon_subsystem_state(&netstandby_daemon,
									 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
									 NETSTANDBY_SUBSYSTEM_ENTER_IN_PROGRESS);
				netstandby_update_daemon_system_state(&netstandby_daemon,
								      NETSTANDBY_SYSTEM_ENTER_IN_PROGRESS);
				netstandby_enter_internal(&ns_msg_info->ns_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_NSS);
				continue;
			} else if (ns_msg_info->event_type == NETSTANDBY_NL_CLI_EVENT_EXIT) {
				syslog(LOG_NOTICE,"CLI enter exit case\n");
				netstandby_exit_internal(&ns_msg_info->ns_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM);
				netstandby_update_daemon_subsystem_state(&netstandby_daemon,
									 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
									 NETSTANDBY_SUBSYSTEM_EXIT_IN_PROGRESS);
				netstandby_update_daemon_system_state(&netstandby_daemon,
								      NETSTANDBY_SYSTEM_EXIT_IN_PROGRESS);
				continue;
			}

			int32_t received_event = ns_msg_info->ns_msg.param.event_type;
			int32_t type = ns_msg_info->ns_msg.param.system_type;
			syslog(LOG_NOTICE,"eventtype %d system_type: %d\n", received_event, type);

			switch (received_event) {
			case NETSTANDBY_NOTIF_ENTER_COMPLETE:
				pthread_mutex_lock(&netstandby_daemon.lock);
				if (type == NETSTANDBY_SUBSYSTEM_TYPE_NSS) {
					netstandby_daemon.flags |= NETSTANDBY_NSS_ENTER_COMPLETE;
					syslog(LOG_NOTICE,"nss complete enter\n");
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										NETSTANDBY_SUBSYSTEM_TYPE_NSS,
										NETSTANDBY_SUBSYSTEM_ENTER_COMPLETE);
					netstandby_enter_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_WIFI);
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_WIFI) {
					netstandby_daemon.flags |= NETSTANDBY_WIFI_ENTER_COMPLETE;
					syslog(LOG_NOTICE,"wifi complete enter\n");
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										NETSTANDBY_SUBSYSTEM_ENTER_COMPLETE);
					netstandby_enter_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM);
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM) {
					syslog(LOG_NOTICE,"bsp complete enter\n");
					netstandby_daemon.flags |= NETSTANDBY_BSP_ENTER_COMPLETE;
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
										NETSTANDBY_SUBSYSTEM_ENTER_COMPLETE);
					netstandby_update_daemon_system_state(&netstandby_daemon,
									      NETSTANDBY_SYSTEM_ENTER_COMPLETE);
					if (netstandby_daemon.flags == NETSTANDBY_ENTER_COMPLETE && netstandby_daemon.call_back) {
						syslog(LOG_NOTICE,"Invoking callback in Enter Event completion\n");
						netstandby_daemon.call_back(NETSTANDBY_SYSTEM_ENTER_COMPLETE);
					} else if (netstandby_daemon.flags == NETSTANDBY_ENTER_COMPLETE) {
						syslog(LOG_NOTICE,"Enter Event completion done addr %p\n", netstandby_daemon.call_back);
 					}
				}
				pthread_mutex_unlock(&netstandby_daemon.lock);
				break;

			case NETSTANDBY_NOTIF_EXIT_COMPLETE:
				pthread_mutex_lock(&netstandby_daemon.lock);
				if (type == NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM) {
					syslog(LOG_NOTICE,"bsp exit\n");
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
										 NETSTANDBY_SUBSYSTEM_EXIT_COMPLETE);
					netstandby_daemon.flags |= NETSTANDBY_BSP_EXIT_COMPLETE;
					netstandby_exit_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_WIFI);
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_WIFI) {
					netstandby_daemon.flags |= NETSTANDBY_WIFI_EXIT_COMPLETE;
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_WIFI,
										 NETSTANDBY_SUBSYSTEM_EXIT_COMPLETE);
					netstandby_exit_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_NSS);
					syslog(LOG_NOTICE,"wifi exit\n");
				} else if (type == NETSTANDBY_SUBSYSTEM_TYPE_NSS) {
					syslog(LOG_NOTICE,"nss exit\n");
					netstandby_daemon.flags |= NETSTANDBY_NSS_EXIT_COMPLETE;
					netstandby_update_daemon_subsystem_state(&netstandby_daemon,
										 NETSTANDBY_SUBSYSTEM_TYPE_NSS,
										 NETSTANDBY_SUBSYSTEM_EXIT_COMPLETE);
					netstandby_update_daemon_system_state(&netstandby_daemon,
									      NETSTANDBY_SYSTEM_EXIT_COMPLETE);
					if (netstandby_daemon.flags == NETSTANDBY_EXIT_COMPLETE && netstandby_daemon.call_back) {
						syslog(LOG_NOTICE,"Invoking callback in Exit Event completion\n");
						netstandby_daemon.call_back(NETSTANDBY_SYSTEM_EXIT_COMPLETE);
					} else if (netstandby_daemon.flags == NETSTANDBY_EXIT_COMPLETE) {
						syslog(LOG_NOTICE,"Exit Event completion done cb addr %p\n", netstandby_daemon.call_back);
 					}
				}
				pthread_mutex_unlock(&netstandby_daemon.lock);
				break;

			case NETSTANDBY_NOTIF_TRIGGER:
				netstandby_exit_internal(&nl_msg.rule, NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM);
				netstandby_update_daemon_subsystem_state(&netstandby_daemon,
									 NETSTANDBY_SUBSYSTEM_TYPE_PLATFORM,
									 NETSTANDBY_SUBSYSTEM_EXIT_IN_PROGRESS);
				netstandby_update_daemon_system_state(&netstandby_daemon,
								      NETSTANDBY_SYSTEM_TRIGGER_IN_PROGRESS);
				break;
			default:
				netstandby_nl_sock_log_info("Default case\n");
				break;
			}
		}
	}
}

int netstandby_read_status()
{
       return 0;
}

/*
 * netstandby_start()
 */
int netstandby_start(netstandby_cb_t cb) {
	int error;
	pid_t pid, sid;
	struct netstandby_nl_msg msg_rule = {{0}};
	pid = fork();

	if (pid < 0) {
		netstandby_nl_sock_log_warn("\nFork failed in standby application\n");
		error = -EINVAL;
	} else if (pid > 0) {
		netstandby_init_rule(&msg_rule, NETSTANDBY_NL_INIT_MSG);

		error = netstandby_nl_user_sock_open(&netstandby_user_ctx, NULL);
		if (error < 0) {
			netstandby_nl_sock_log_warn("Failed to open Network standby nl_socket; error(%d)\n", error);
			return error;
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
			return error;
		}

		netstandby_nl_user_sock_close(&netstandby_user_ctx);
	} else {
		// Create a new SID for the child process
		sid = setsid();
		if (sid < 0) {
			netstandby_nl_sock_log_warn("failure in setting ssid\n");
			return -EINVAL;
		}

		if ((prctl(PR_SET_NAME, (unsigned long)netstandby_daemon_name)) < 0) {
			netstandby_nl_sock_log_warn("Updaing the namme to daemon process failed");
		}

		netstandby_daemon.call_back = cb;
		setbuf(stdout, NULL);
		netstandby_daemon_start();
	}

	return error;
}

int netstandby_stop() {
	netstandby_daemon_stop();
	return 0;
}
