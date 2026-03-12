/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   recurse.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
** Build "parent/child" path.  Caller must free the result.
*/
static char	*join_path(const char *parent, const char *child)
{
	size_t	plen;
	size_t	clen;
	char	*result;

	plen = ft_strlen(parent);
	clen = ft_strlen(child);
	result = malloc(plen + 1 + clen + 1);
	if (!result)
		malloc_fail_exit();
	ft_strlcpy(result, parent, plen + 1);
	result[plen] = '/';
	ft_strlcpy(result + plen + 1, child, clen + 1);
	return (result);
}

/*
** Collect subdirectory full-paths from a sorted ctx, excluding "." and "..".
** Returns a NULL-terminated array of heap-allocated strings.
** Sets *count to the number of subdirectories found.
** Caller must free each string and the array itself.
*/
static char	**collect_subdirs(const char *parent, t_dir_ctx *ctx, int *count)
{
	char	**subdirs;
	int		i;
	int		n;

	n = 0;
	i = 0;
	while (i < ctx->count)
	{
		if (S_ISDIR(ctx->entries[i]->stat.st_mode)
			&& ft_strncmp(ctx->entries[i]->name, ".", 2) != 0
			&& ft_strncmp(ctx->entries[i]->name, "..", 3) != 0)
			n++;
		i++;
	}
	subdirs = malloc(sizeof(char *) * (n + 1));
	if (!subdirs)
		malloc_fail_exit();
	n = 0;
	i = 0;
	while (i < ctx->count)
	{
		if (S_ISDIR(ctx->entries[i]->stat.st_mode)
			&& ft_strncmp(ctx->entries[i]->name, ".", 2) != 0
			&& ft_strncmp(ctx->entries[i]->name, "..", 3) != 0)
			subdirs[n++] = join_path(parent, ctx->entries[i]->name);
		i++;
	}
	subdirs[n] = NULL;
	*count = n;
	return (subdirs);
}

/*
** Recursive directory traversal:
**  - Prints "\n" separator (unless is_first == 1 for top-level call)
**  - Prints "path:\n" header
**  - Lists directory content (long or basic format)
**  - Collects subdirectory names from the sorted listing
**  - Recurses into each subdirectory
**
** is_first == 1 suppresses the leading blank line for the very first dir.
*/
void	recurse_dir(const char *path, t_options *opts, int is_first)
{
	t_dir_ctx	ctx;
	char		**subdirs;
	int		sub_count;
	int		i;

	if (!is_first)
		ft_printf("\n");
	ft_printf("%s:\n", path);
	ft_memset(&ctx, 0, sizeof(ctx));
	if (list_entries(path, opts, &ctx) == -1)
		return ;
	apply_sort(&ctx, opts);
	/* Collect subdirs before printing (while ctx entries are still valid) */
	subdirs = collect_subdirs(path, &ctx, &sub_count);
	/* Print this directory's content */
	print_ctx(&ctx, opts);
	free_dir_ctx(&ctx);
	/* Recurse into subdirectories */
	i = 0;
	while (i < sub_count)
	{
		recurse_dir(subdirs[i], opts, 0);
		free(subdirs[i]);
		i++;
	}
	free(subdirs);
}

