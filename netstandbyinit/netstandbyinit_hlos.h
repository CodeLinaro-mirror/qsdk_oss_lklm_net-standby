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

#ifndef __NETSTANDBYINIT_HLOS_H
#define __NETSTANDBYINIT_HLOS_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/netstandby.h>
#include <sys/ioctl.h>
#include <sys/msg.h>
#include <sys/ipc.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <getopt.h>
#include <stdint.h>
#include <limits.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <netstandby_user_api.h>

#define NETLINK_USER 28

#define  NETSTANDBYINIT_ALIGN(x, b) (((x) + (b) - 1) & ~((b) - 1))

#define NETSTANDBYINIT_COLOR_RST "\x1b[0m"
#define NETSTANDBYINIT_COLOR_GRN "\x1b[32m"
#define NETSTANDBYINIT_COLOR_RED "\x1b[31m"
#define NETSTANDBYINIT_COLOR_MGT "\x1b[35m"

#define netstandbyinit_log_error(fmt, arg...) printf(NETSTANDBYINIT_COLOR_RED"[ERR]"NETSTANDBYINIT_COLOR_RST fmt, ## arg)
#define netstandbyinit_log_info(fmt, arg...) printf(NETSTANDBYINIT_COLOR_GRN"[INF]"NETSTANDBYINIT_COLOR_RST fmt, ## arg)
#define netstandbyinit_log_trace(fmt, arg...) printf(NETSTANDBYINIT_COLOR_MGT"[TRC(<%s>)]"NETSTANDBYINIT_COLOR_RST fmt, __func__, ## arg)
#define netstandbyinit_log_options(fmt, arg...) printf(NETSTANDBYINIT_COLOR_MGT"[OPT_%d]"NETSTANDBYINIT_COLOR_RST fmt, ## arg)
#define netstandbyinit_log_warn(fmt, arg...) printf(NETSTANDBYINIT_COLOR_RED"[WARN]"NETSTANDBYINIT_COLOR_RST fmt, ##arg)

#define netstandbyinit_log_arg_options(num, param) netstandbyinit_log_options("'%s'\n", num, (param)->name)
#define netstandbyinit_log_arg_error(param) netstandbyinit_log_error("invalid args for '%s'\n", (param)->name)
#define netstandbyinit_log_data_error(param) netstandbyinit_log_error("invalid data for '%s'\n", (param)->name)

#endif /* __NETSTANDBYINIT_HLOS_H*/

