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

#include "netstandby_hlos.h"
#include "netstandby_param.h"
#include "netstandby_family.h"

/*
 * netstandby handler table
 */
static struct netstandby_param root = NETSTANDBY_PARAMLIST_INIT("netstandby", netstandby_app_params, netstandby_param_iter_tbl);

/*
 * main()
 */
int main(int argc, char *argv[])
{
	struct netstandby_param_in match = {0};
	int error;

	match.total = argc;
	match.args = (char **)argv;

	if (argc < 2) {
		netstandby_log_arg_error((struct netstandby_param *)&root);
		match.cur_param = &root;
		error = -EINVAL;
		goto help;
	}

	error = netstandby_param_iter_tbl(&root, &match);
	if (error < 0) {
		goto help;
	}

	return 0;
help:
	netstandby_param_help(match.cur_param);

	return error;
}
