/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

static int	cmp_str(const void *a, const void *b)
{
	return (ft_strncmp(*(const char **)a, *(const char **)b, 4096));
}

/*
** Print a single non-directory path (basic or long format).
*/
static void	print_single_file(const char *path, t_options *opts)
{
	t_entry		entry;
	t_entry		*ep;
	t_dir_ctx	fake_ctx;
	time_t		now;

	ft_memset(&entry, 0, sizeof(entry));
	if (lstat(path, &entry.stat) == -1)
	{
		ft_ls_perror(path, errno);
		return ;
	}
	entry.name = (char *)path;
	entry.display_name = (char *)path;
	if (!opts->long_format)
	{
		ft_printf("%s\n", path);
		return ;
	}
	now = time(NULL);
	build_perms_string(&entry);
	resolve_owner_group(&entry);
	format_time_field(&entry, now);
	build_display_name(&entry, ".");
	ep = &entry;
	fake_ctx.path = ".";
	fake_ctx.entries = &ep;
	fake_ctx.count = 1;
	fake_ctx.capacity = 1;
	fake_ctx.total_blocks = (blkcnt_t)entry.stat.st_blocks;
	print_ctx(&fake_ctx, opts);
	if (entry.owner)
		free(entry.owner);
	if (entry.group)
		free(entry.group);
	if (entry.display_name != entry.name)
		free(entry.display_name);
}

int	main(int argc, char **argv)
{
	t_options	opts;
	int		operand_idx;
	char		**files;
	char		**dirs;
	int		nfiles;
	int		ndirs;
	struct stat	st;
	int		i;
	int		multi;

	ft_memset(&opts, 0, sizeof(opts));
	parse_options(argc, argv, &opts, &operand_idx);
	if (operand_idx >= argc)
	{
		if (opts.recursive)
			recurse_dir(".", &opts, 1);
		else
			print_dir(".", &opts);
		return (g_exit_status);
	}
	files = malloc(sizeof(char *) * (argc - operand_idx + 1));
	dirs = malloc(sizeof(char *) * (argc - operand_idx + 1));
	if (!files || !dirs)
		malloc_fail_exit();
	nfiles = 0;
	ndirs = 0;
	i = operand_idx;
	while (i < argc)
	{
		if (lstat(argv[i], &st) == -1)
		{
			ft_ls_perror(argv[i], errno);
			i++;
			continue ;
		}
		if (S_ISDIR(st.st_mode))
			dirs[ndirs++] = argv[i];
		else
			files[nfiles++] = argv[i];
		i++;
	}
	files[nfiles] = NULL;
	dirs[ndirs] = NULL;
	if (nfiles > 1)
		qsort(files, nfiles, sizeof(char *), cmp_str);
	if (ndirs > 1)
		qsort(dirs, ndirs, sizeof(char *), cmp_str);
	/* Print non-directory operands first */
	i = 0;
	while (i < nfiles)
	{
		print_single_file(files[i], &opts);
		i++;
	}
	/* Blank line between file section and directory section */
	if (nfiles > 0 && ndirs > 0)
		ft_printf("\n");
	/* Multiple total operands → headers needed for dirs */
	multi = (nfiles + ndirs) > 1;
	i = 0;
	while (i < ndirs)
	{
		if (opts.recursive)
		{
			/* recurse_dir always prints the "path:\n" header.
			** is_first=1 suppresses the leading blank line (already printed
			** by the file→dir separator above, or first-ever output). */
			if (i == 0)
				recurse_dir(dirs[i], &opts, 1);
			else
				recurse_dir(dirs[i], &opts, 0);
		}
		else
		{
			if (i > 0)
				ft_printf("\n");
			if (multi)
				ft_printf("%s:\n", dirs[i]);
			print_dir(dirs[i], &opts);
		}
		i++;
	}
	free(files);
	free(dirs);
	return (g_exit_status);
}

