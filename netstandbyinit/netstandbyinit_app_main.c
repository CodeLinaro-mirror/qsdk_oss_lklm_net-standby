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

#include "netstandbyinit_hlos.h"
#include "netstandbyinit_param.h"
#include "netstandbyinit_family.h"

/*
 * netstandbyinit handler table
 */
static struct netstandbyinit_param root = NETSTANDBYINIT_PARAMLIST_INIT("netstandbyinit", netstandbyinit_app_params, netstandbyinit_param_iter_tbl);

/*
 * main()
 */
int main(int argc, char *argv[])
{
	struct netstandbyinit_param_in match = {0};
	int error;

	match.total = argc;
	match.args = (char **)argv;

	if (argc < 2) {
		netstandbyinit_log_arg_error((struct netstandbyinit_param *)&root);
		match.cur_param = &root;
		error = -EINVAL;
		goto help;
	}

	error = netstandbyinit_param_iter_tbl(&root, &match);
	if (error < 0) {
		goto help;
	}

	return 0;
help:
	netstandbyinit_param_help(match.cur_param);

	return error;
}
