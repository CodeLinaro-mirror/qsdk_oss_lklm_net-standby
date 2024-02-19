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
 * @file netstandbynl_cmn_if.h
 *	NSS Netlink common headers
 */
#ifndef __NETSTANDBY_NL_CMN_IF_H
#define __NETSTANDBY_NL_CMN_IF_H

#define NETSTANDBY_NL_CMN_CB_MAX_SZ 64 /* bytes */
#define NETSTANDBY_NL_VER 1

#define MAX_INTERFACES 16
#define IFNAME_MAX 128

#define NETLINK_USER 28
#define NETSTANDBY_CLI_BASED_WAKEUP 0x1

#define NETSTANDBY_NSS_FLAG_ACL_ID 0x1
#define NETSTANDBY_NSS_FLAG_ACL_TUPLE 0x2
#define NETSTANDBY_NSS_FLAG_DEFAULT 0x4
#define NETSTANDBY_ENTER_NSS_FLAG_PORT_ID 0x8
#define NETSTANDBY_ENTER_NSS_FLAG_PORT_ALL 0x10
#define NETSTANDBY_ENTER_NSS_FLAG_PORT_NONE 0x20

#define IFNAME_SZ 128
#define NETSTANDBY_NL_FAMILY "nl_powersave"

/*
 * netstandby_status
 *	Network standby operation status
 */
enum netstandby_status {
	NETSTANDBY_SUCCESS = 0,
	NETSTANDBY_CB_REGISTER_FAIL = 1,
	NETSTANDBY_DESIGNATED_IFACE_INVALID = 2,
	NETSTANDBY_ACL_REGISTER_FAIL = 3,
};

/**
 * Real pointer size of the system.
 */
#ifdef __LP64__
typedef uint64_t netstandby_ptr_t;
#else
typedef uint32_t netstandby_ptr_t;
#endif

enum netstandby_ret {
	NETSTANDBY_RET_SUCCESS = 0,			/* Success */
	NETSTANDBY_INIT_MSG_RET_SUCCESS,		/* Init message success */
	NETSTANDBY_INIT_MSG_RET_FAIL,			/* Init message Failed */
	NETSTANDBY_MSG_RET_INVALID_IFACE,		/* Invalid interface */
	NETSTANDBY_ENTER_MSG_RET_SUCCESS,		/* Enter message success */
	NETSTANDBY_ENTER_MSG_RET_DEFAULT_ACL_FAIL,	/* Default ACL rule config failure */
	NETSTANDBY_ENTER_MSG_RET_ACL_ID_FAIL,		/* ACL ID config failure */
	NETSTANDBY_ENTER_MSG_RET_ACL_TUPLE_FAIL,	/* ACL tuple failure */
	NETSTANDBY_ENTER_MSG_RET_FAIL,			/* Enter message failed */
	NETSTANDBY_EXIT_MSG_RET_SUCCESS,		/* Exit message success */
	NETSTANDBY_EXIT_MSG_RET_FAIL,			/* Exit message Failed */
	NETSTANDBY_INIT_MSG_SOCK_FAIL,			/* Sock creation failed */
};

/*
 * netstandby_nl_user_message_types
 */
enum netstandby_message_types {
	NETSTANDBY_INIT_MSG = 0,		/* INIT message */
	NETSTANDBY_ENTER_MSG,	/* Standby enter message */
	NETSTANDBY_EXIT_MSG,	/* Standby exit message */
	NETSTANDBY_GET_STATUS_AND_STATS,	/* Standby system stats and interface status */
	NETSTANDBY_MAX_MSG,	/* Standby exit message */
};

/**
 * @brief Common message header for each NSS netlink message
 */
struct netstandby_nl_cmn {
	uint32_t version;			/* message version */
	uint32_t pid;				/* process ID for the message */
	netstandby_ptr_t sock_data;		/* socket specific info, used by kernel */
	uint16_t cmd_len;			/* command len */
	uint8_t cmd_type;			/* command type */
	uint8_t res;				/* reserve for future use */
	int32_t cb_owner;			/* CB identifier */
	uint8_t cb_data[NETSTANDBY_NL_CMN_CB_MAX_SZ]; 	/* user context buffer */
};

/*
 * netstandby_nssinfo()
 */
struct netstandby_nssinfo {
	int index;				/* When User uses ppecfg command to create an ACL rule */
	uint32_t flags;							/* Flag to identify features supported */
	char designated_wakeup_intf[MAX_INTERFACES][IFNAME_MAX];        /* List of ON interfaces */
	int iface_cnt; /* If this is 0, that means no designated interface and CLI should be used to wakeup */
	uint8_t port_id;	/* Port-Id associated with Manhattan switch */
};

/*
 * struct netstandby_per_iface_state
 */
struct netstandby_per_iface_state {
	char name[IFNAME_MAX];
//	enum netstandby_nl_notification state;
};

/*
 * netstandby_enter_msg()
 */
struct netstandby_enter_msg {
	struct netstandby_nssinfo nss_info;		/* NSS related information for wakeup */
	struct netstandby_exit_trigger_rule trigger_rule;
};

/*
 * netstandby_exit_msg()
 */
struct netstandby_exit_msg {

};

/*
 * netstandby_init_msg()
 */
struct netstandby_init_msg {
	pid_t pid;			/* ID of process creating custom socket */
};

/*
 * Netlink messsage
 */
struct netstandby_rule {
	/*
	 * Request
	 */
	struct netstandby_nl_cmn cm;			/* Netlink common message */
	uint32_t flags;					/* General flag */
	int type;					/* Subsystem type */
	union {
		struct netstandby_init_msg init;	/* Init message */
		struct netstandby_enter_msg enter;	/* Enter message */
		struct netstandby_exit_msg exit;	/* Exit message */
		struct netstandby_per_iface_state state[MAX_INTERFACES];  /* Per interace state */
	} msg;

	/*
	 * Response
	 */
	int ret;
};

/*
 * netstandby_event_param()
 */
struct netstandby_event_param {
	enum netstandby_notif_type event_type;		/* Notification type */
	enum netstandby_subsystem_type system_type;	/* Subsystem type */
};

/*
 * netstandby_event_type
 */
enum netstandby_event_type {
	NETSTANDBY_CLI_EVENT_ENTER = 0,			/* Enter Event type */
	NETSTANDBY_CLI_EVENT_EXIT,			/* Exit Event type */
	NETSTANDBY_KERNEL_EVENT,			/* Event from Kernel to Userspace */
};

/*
 * netstandby_msg_info
 *	common message information
 */
struct netstandby_msg_info {
	enum netstandby_event_type event_type;		/* Event type */
	union {
		struct netstandby_rule rule;		/* Rule structure to be used from CLI to daemon */
		struct netstandby_event_param param;	/* Param structure to be passed from kernel to daemon */
	} ns_msg;
};

/**
 * @brief messages senders must use this to initialize command
 *
 * @param cm[IN] common message
 * @param len[IN] command length
 * @param cmd[IN] command for the family
 */
static inline void netstandby_nl_cmn_init_cmd(struct netstandby_nl_cmn *cm, uint16_t len, uint8_t cmd)
{
	cm->cmd_type = cmd;
	cm->cmd_len = len;
}

/**
 * @brief check the version number of the incoming message
 *
 * @param cm[IN] common message header
 *
 * @return true on version match
 */
static inline bool netstandby_nl_cmn_chk_ver(struct netstandby_nl_cmn *cm, uint32_t ver)
{
	return cm->version == ver;
}

/**
 * @brief set the version number for common message header
 *
 * @param cm[IN] common message header
 * @param ver[IN] version number to apply
 */
static inline void netstandby_nl_cmn_set_ver(struct netstandby_nl_cmn *cm, uint32_t ver)
{
	cm->version = ver;
}

/**
 * @brief get the version number from common message header
 *
 * @param cm[IN] common message header
 *
 * @return version
 */
static inline uint32_t netstandby_nl_cmn_get_ver(struct netstandby_nl_cmn *cm)
{
	return cm->version;
}

/**
 * @brief get the NSS Family command type
 *
 * @param cm[IN] common message
 *
 * @return command type
 */
static inline uint8_t netstandby_nl_cmn_get_cmd_type(struct netstandby_nl_cmn *cm)
{
	return cm->cmd_type;
}

/**
 * @brief get the NSS Family command len
 *
 * @param cm[IN] common message
 *
 * @return command len
 */
static inline uint16_t netstandby_nl_cmn_get_cmd_len(struct netstandby_nl_cmn *cm)
{
	return cm->cmd_len;
}

/**
 * @brief get the callback data
 *
 * @param cm[IN] common message
 * @param cb_owner[IN] callback owner ID
 *
 * @return callback data or NULL if the owner doesn't match
 */
static inline void *netstandby_nl_cmn_get_cb_data(struct netstandby_nl_cmn *cm, int32_t cb_owner)
{
	/*
	 * If owner doesn't match then the caller is not the owner
	 */
	if (cm->cb_owner != cb_owner) {
		return NULL;
	}

	return cm->cb_data;
}

/**
 * @brief set the callback data ownership
 *
 * @param cm[IN] common message
 * @param cb_owner[IN] callback owner ID
 */
static inline void netstandby_nl_cmn_set_cb_owner(struct netstandby_nl_cmn *cm, int32_t cb_owner)
{
	cm->cb_owner = cb_owner;
}

/**
 * @brief clear the CB ownership (ID) after use
 *
 * @param cm[IN] common message
 */
static inline void netstandby_nl_cmn_clr_cb_owner(struct netstandby_nl_cmn *cm)
{
	netstandby_nl_cmn_set_cb_owner(cm, -1);
}

/**
 * @brief NETLINK Network standby message init
 *
 * @param rule[IN] NSS NETLINK Network standby rule
 * @param type[IN] Network Standby Message type
 */
static inline void netstandby_nl_rule_init(struct netstandby_rule *rule, enum netstandby_message_types type)
{
	netstandby_nl_cmn_set_ver(&rule->cm, NETSTANDBY_NL_VER);
	netstandby_nl_cmn_init_cmd(&rule->cm, sizeof(struct netstandby_rule), type);
}
#endif /* __NETSTANDBY_NL_CMN_IF_H */


