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
 * @file netstandby handler
 */

#include "netstandby_hlos.h"
#include "netstandby_param.h"
#include "netstandby_app.h"

static int netstandby_app_enter(struct netstandby_param *param, struct netstandby_param_in *match);
static int netstandby_app_exit(struct netstandby_param *param, struct netstandby_param_in *match);
static int netstandby_system_status(struct netstandby_param *param, struct netstandby_param_in *match);

#define MAX_IFACE_NAME		5
char manhattan_supported_iface[MAX_IFACE_NAME] = "eth1";

#define NETSTANDBY_SYSTEM_MAX_STATES 6
const char *daemon_states[NETSTANDBY_SYSTEM_MAX_STATES] = {
	"Standby init state",
	"Standby enter in progress",
	"Standby enter complete",
	"Standby exit in progress",
	"Standby trigger in progress",
	"Standby exit complete"
};

/*
 * netstandby enter params
 */
static struct netstandby_param enter_params[NETSTANDBY_ENTER_MAX] = {
	NETSTANDBY_PARAM_INIT(NETSTANDBY_DEV_NAME, "dev="),
#if defined(MIAMI_PORT_ERP)
	NETSTANDBY_PARAM_INIT(NETSTANDBY_PORT_ID, "port_id="),
#endif
	NETSTANDBY_PARAM_INIT(NETSTANDBY_ACL_RULE_ID, "acl_id="), /*TODO:Need to add changes to receive multple aclid */
	NETSTANDBY_PARAM_INIT(NETSTANDBY_ACL_RULE_ADD_PROTOCOL, "protocol="),
	NETSTANDBY_PARAM_INIT(NETSTANDBY_ACL_RULE_ADD_SMAC, "smac="),
	NETSTANDBY_PARAM_INIT(NETSTANDBY_ACL_RULE_ADD_DMAC, "dmac="),
	NETSTANDBY_PARAM_INIT(NETSTANDBY_ACL_RULE_IS_V6, "is_v6="),
	NETSTANDBY_PARAM_INIT(NETSTANDBY_ACL_RULE_ADD_SIP, "sip="),
	NETSTANDBY_PARAM_INIT(NETSTANDBY_ACL_RULE_ADD_DIP, "dip="),
};

/*
 * netstandby option params
 * Added for populating the table and will not be used by the user
 * TODO: Need to explore whether this can be removed
 */
static struct netstandby_param option_params[NETSTANDBY_APP_PARAM_OPTION_MAX] = {
	NETSTANDBY_PARAM_INIT(NETSTANDBY_APP_PARAM_OPTION, "option="),
};

/*
 * NOTE: whenever this table is updated, the 'enum netstandby_app_cmd' should also get updated
 */
struct netstandby_param netstandby_app_params[NETSTANDBY_APP_CMD_MAX] = {
	NETSTANDBY_PARAMLIST_INIT("cmd=enter", enter_params, netstandby_app_enter),
	NETSTANDBY_PARAMLIST_INIT("cmd=exit", option_params, netstandby_app_exit),
	NETSTANDBY_PARAMLIST_INIT("cmd=status", option_params, netstandby_system_status),
};

unsigned long int usec_to_sec(unsigned long int usec) {
	return usec/1000000;
}

/*
 * netstandby_system_status
 * 	Get the status of interface
 */
static int netstandby_system_status(struct netstandby_param *param, struct netstandby_param_in *match)
{
	struct netstandby_status_info daemon_status_info = {0};
	enum netstandby_cmd_status status;

	status = netstandby_read_status(&daemon_status_info);
	if (status != NETSTANDBY_CMD_STATUS_SUCCESS) {
		netstandby_log_error("Reading status failed with status: %d\n", status);
		return 0;
	}

	netstandby_log_info("Overall system \n\t Status: %s \n\t Avg Enter time: %lu sec \n\t Avg Exit time: %lu sec"
			    "\n\t Enter cnt: %d \n\t Exit cnt: %d\n\n",  daemon_states[daemon_status_info.netstandby_system.state], usec_to_sec(daemon_status_info.netstandby_system.avg_enter_time), usec_to_sec(daemon_status_info.netstandby_system.avg_exit_time), daemon_status_info.netstandby_system.num_enter, daemon_status_info.netstandby_system.num_exit);
	netstandby_log_info("NSS SS \n\t Status: %s \n\t Avg Enter time: %lu usec \n\t Avg Exit time: %lu usec"
			    "\n\t Enter cnt: %d \n\t Exit cnt: %d\n\n", daemon_states[daemon_status_info.netstandby_subsystem.nss_system.state], daemon_status_info.netstandby_subsystem.nss_system.avg_enter_time, daemon_status_info.netstandby_subsystem.nss_system.avg_exit_time, daemon_status_info.netstandby_subsystem.nss_system.num_enter, daemon_status_info.netstandby_subsystem.nss_system.num_exit);
	netstandby_log_info("WIFI SS \n\t Status: %s \n\t Avg Enter time: %lu sec \n\t Avg Exit time: %lu sec"
			    "\n\t Enter cnt: %d \n\t Exit cnt: %d\n\n", daemon_states[daemon_status_info.netstandby_subsystem.wifi_system.state], usec_to_sec(daemon_status_info.netstandby_subsystem.wifi_system.avg_enter_time), usec_to_sec(daemon_status_info.netstandby_subsystem.wifi_system.avg_exit_time), daemon_status_info.netstandby_subsystem.wifi_system.num_enter, daemon_status_info.netstandby_subsystem.wifi_system.num_exit);
	netstandby_log_info("BSP SS \n\t Status: %s \n\t Avg Enter time: %lu sec \n\t Avg Exit time: %lu sec"
			    "\n\t Enter cnt: %d \n\t Exit cnt: %d\n\n", daemon_states[daemon_status_info.netstandby_subsystem.bsp_system.state], usec_to_sec(daemon_status_info.netstandby_subsystem.bsp_system.avg_enter_time), usec_to_sec(daemon_status_info.netstandby_subsystem.bsp_system.avg_exit_time), daemon_status_info.netstandby_subsystem.bsp_system.num_enter, daemon_status_info.netstandby_subsystem.bsp_system.num_exit);

	return 0;
}

/*
 * netstandby_app_enter
 *	Enter the netstandby mode
 */
static int netstandby_app_enter(struct netstandby_param *param, struct netstandby_param_in *match)
{
	int error;
	struct netstandby_param *sub_params = NULL;
	struct netstandby_rule rule = {0};
	enum netstandby_cmd_status status;
	bool is_v6 = false, acl_id_flag = false, acl_tuple_flag = false;
#if defined(MIAMI_PORT_ERP)
	bool dev_flag = false;
#endif

	if (!param || !match) {
		netstandby_log_error("Param or match table is NULL \n");
		return -EINVAL;
	}

	error = netstandby_param_iter_tbl(param, match);

	for (int Index = NETSTANDBY_DEV_NAME; Index <= NETSTANDBY_ACL_RULE_ADD_DIP; Index++) {
		sub_params = &param->sub_params[Index];
		if (sub_params->valid == false) {
			continue;
		}

		switch (Index) {
		case NETSTANDBY_DEV_NAME:
			error = netstandby_param_get_str(sub_params->data, sizeof(rule.msg.enter.designated_wakeup_intf[0]),
                                        &rule.msg.enter.designated_wakeup_intf[0]);
			if (error < 0) {
				goto print_error;
			}
#if defined(MIAMI_PORT_ERP)
			if (memcmp(manhattan_supported_iface, &rule.msg.enter.designated_wakeup_intf[0], MAX_IFACE_NAME) == 0) {
				rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_PORT_ALL;
                        } else {
				rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_PORT_NONE;
			}

			dev_flag = true;
#endif
			rule.msg.enter.iface_cnt++;
			netstandby_log_info("dev name is %s iface cnt %d\n",
					    rule.msg.enter.designated_wakeup_intf[0],
					    rule.msg.enter.iface_cnt);
			break;
#if defined(MIAMI_PORT_ERP)
		case NETSTANDBY_PORT_ID:
			error = netstandby_param_get_int(sub_params->data, sizeof(uint32_t), &rule.msg.enter.nss_info.port_id);
			if (error < 0) {
				goto print_error;
			}
			if (memcmp(manhattan_supported_iface, &rule.msg.enter.designated_wakeup_intf[0], MAX_IFACE_NAME) == 0) {
				rule.msg.enter.nss_info.flags &= ~(1 << NETSTANDBY_ENTER_NSS_FLAG_PORT_ALL);
				rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_PORT_ID;
			} else {
				rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_PORT_NONE;
			}
			netstandby_log_info("Port ID %d NSS flag %d\n",rule.msg.enter.nss_info.port_id,
					    rule.msg.enter.nss_info.flags);
			break;
#endif
		case NETSTANDBY_ACL_RULE_ID:
			error = netstandby_param_get_int(sub_params->data, sizeof(uint32_t), &rule.msg.enter.nss_info.acl_id);
			if (error < 0) {
				goto print_error;
			}
			acl_id_flag = true;
			netstandby_log_info("ACL index %d\n", rule.msg.enter.nss_info.acl_id);
			break;
		case NETSTANDBY_ACL_RULE_ADD_PROTOCOL:
			if (acl_id_flag) {
				goto print_error;
			}
			error = netstandby_param_get_int(sub_params->data, sizeof(int), &rule.msg.enter.trigger_rule.protocol);
			if (error < 0) {
				goto print_error;
			}
			acl_tuple_flag = true;
			rule.msg.enter.trigger_rule.valid_flags |= NETSTANDBY_EXIT_TRIGGER_RULE_PROTOCOL_VALID;
			netstandby_log_info("Protocol %d\n", rule.msg.enter.trigger_rule.protocol);
			break;
		case NETSTANDBY_ACL_RULE_ADD_SMAC:
			if (acl_id_flag) {
				goto print_error;
			}
			error = netstandby_param_verify_mac(sub_params->data, rule.msg.enter.trigger_rule.smac);
			if (error < 0) {
				goto print_error;
			}
			acl_tuple_flag = true;
			rule.msg.enter.trigger_rule.valid_flags |= NETSTANDBY_EXIT_TRIGGER_RULE_SRC_MAC_VALID;
			break;
		case NETSTANDBY_ACL_RULE_ADD_DMAC:
			if (acl_id_flag) {
				goto print_error;
			}
			error = netstandby_param_verify_mac(sub_params->data, rule.msg.enter.trigger_rule.dmac);
			if (error < 0) {
				goto print_error;
			}
			acl_tuple_flag = true;
			rule.msg.enter.trigger_rule.valid_flags |= NETSTANDBY_EXIT_TRIGGER_RULE_DEST_MAC_VALID;
			break;
		case NETSTANDBY_ACL_RULE_IS_V6:
			if (acl_id_flag) {
				goto print_error;
			}
			error = netstandby_param_get_bool(sub_params->data, &is_v6);
			if (error < 0) {
				goto print_error;
			}
			if (is_v6) {
				rule.msg.enter.trigger_rule.valid_flags |= NETSTANDBY_EXIT_TRIGGER_RULE_IPV6;
			} else {
				rule.msg.enter.trigger_rule.valid_flags |= NETSTANDBY_EXIT_TRIGGER_RULE_IPV4;
			}
			netstandby_log_info("ISV6 %d\n", is_v6);
			break;
		case NETSTANDBY_ACL_RULE_ADD_SIP:
			if (acl_id_flag) {
				goto print_error;
			}
			if (is_v6) {
				error = netstandby_param_get_ipaddr(sub_params->data, sizeof(rule.msg.enter.trigger_rule.src_ip),
								    &rule.msg.enter.trigger_rule.src_ip);
			} else {
				error = netstandby_param_get_ipaddr(sub_params->data, sizeof(uint32_t),
								    &rule.msg.enter.trigger_rule.src_ip[0]);
			}
			if (error < 0) {
				goto print_error;
			}
			acl_tuple_flag = true;
			rule.msg.enter.trigger_rule.valid_flags |= NETSTANDBY_EXIT_TRIGGER_RULE_SRC_IP_VALID;
			break;
		case NETSTANDBY_ACL_RULE_ADD_DIP:
			if (acl_id_flag) {
				goto print_error;
			}
			if (is_v6) {
				error = netstandby_param_get_ipaddr(sub_params->data, sizeof(rule.msg.enter.trigger_rule.dest_ip),
								    &rule.msg.enter.trigger_rule.dest_ip);
			} else {
				error = netstandby_param_get_ipaddr(sub_params->data, sizeof(uint32_t),
								    &rule.msg.enter.trigger_rule.dest_ip[0]);
			}
			if (error < 0) {
				goto print_error;
			}
			acl_tuple_flag = true;
			rule.msg.enter.trigger_rule.valid_flags |= NETSTANDBY_EXIT_TRIGGER_RULE_DES_IP_VALID;
			break;
		}
	}

#if defined(MIAMI_PORT_ERP)
	/*
	 * In miami, when dev is not provided by the user, all the ports will go down
	 */
	if (!dev_flag) {
		rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_PORT_NONE;
	}
#endif

	if (acl_id_flag) {
		rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_ACL_ID;
	} else if (acl_tuple_flag) {
		rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_ACL_TUPLE;
	} else {
		rule.msg.enter.nss_info.flags |= NETSTANDBY_ENTER_NSS_FLAG_DEFAULT;
	}

	status = netstandby_enter(&rule);
	if (status != NETSTANDBY_CMD_STATUS_SUCCESS) {
		netstandby_log_error("netstandby_enter failed\n", status);
	}

	return 0;
print_error:
        netstandby_log_arg_error(sub_params);
	return 0;
}

/*
 * netstandby_app_exit
 *	Exit the netstandby mode
 */
static int netstandby_app_exit(struct netstandby_param *param, struct netstandby_param_in *match)
{
	enum netstandby_cmd_status status;

	status = netstandby_exit();
	if (status != NETSTANDBY_CMD_STATUS_SUCCESS) {
		netstandby_log_error("netstandby_exit failed\n", status);
	}

	return 0;
}
