/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   list_entries.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
** Grow the entries array in ctx by doubling capacity.
*/
static void	grow_entries(t_dir_ctx *ctx)
{
	int		new_cap;
	t_entry	**new_entries;

	new_cap = ctx->capacity == 0 ? 16 : ctx->capacity * 2;
	new_entries = malloc(sizeof(t_entry *) * new_cap);
	if (!new_entries)
		malloc_fail_exit();
	if (ctx->entries)
	{
		ft_memcpy(new_entries, ctx->entries, sizeof(t_entry *) * ctx->count);
		free(ctx->entries);
	}
	ctx->entries = new_entries;
	ctx->capacity = new_cap;
}

/*
** Build the full path "dir_path/name" in a heap-allocated buffer.
*/
static char	*make_full_path(const char *dir_path, const char *name)
{
	size_t	dir_len;
	size_t	name_len;
	char	*full;

	dir_len = ft_strlen(dir_path);
	name_len = ft_strlen(name);
	full = malloc(dir_len + 1 + name_len + 1);
	if (!full)
		malloc_fail_exit();
	ft_strlcpy(full, dir_path, dir_len + 1);
	full[dir_len] = '/';
	ft_strlcpy(full + dir_len + 1, name, name_len + 1);
	return (full);
}

/*
** Allocate and populate a t_entry from (dir_path, d_name).
** Returns NULL if lstat fails (ENOENT tolerance: skip silently for ENOENT,
** print error for other failures).
*/
static t_entry	*make_entry(const char *dir_path, const char *name)
{
	t_entry	*entry;
	char	*full_path;
	int		saved_err;

	entry = malloc(sizeof(t_entry));
	if (!entry)
		malloc_fail_exit();
	ft_memset(entry, 0, sizeof(t_entry));
	entry->name = ft_strdup(name);
	if (!entry->name)
		malloc_fail_exit();
	full_path = make_full_path(dir_path, name);
	if (lstat(full_path, &entry->stat) == -1)
	{
		saved_err = errno;
		free(full_path);
		if (saved_err != ENOENT)
			ft_ls_perror(name, saved_err);
		free(entry->name);
		free(entry);
		return (NULL);
	}
	free(full_path);
	entry->display_name = entry->name;
	return (entry);
}

/*
** Populate a synthetic t_entry for "." or ".." via lstat on the directory.
** Used when show_all is set.
*/
static t_entry	*make_dot_entry(const char *dir_path, const char *dot_name)
{
	t_entry	*entry;
	char	*full_path;

	entry = malloc(sizeof(t_entry));
	if (!entry)
		malloc_fail_exit();
	ft_memset(entry, 0, sizeof(t_entry));
	entry->name = ft_strdup(dot_name);
	if (!entry->name)
		malloc_fail_exit();
	if (dir_path[0] == '\0')
		full_path = ft_strdup(dot_name);
	else
		full_path = make_full_path(dir_path, dot_name);
	if (!full_path)
		malloc_fail_exit();
	if (lstat(full_path, &entry->stat) == -1)
	{
		free(full_path);
		free(entry->name);
		free(entry);
		return (NULL);
	}
	free(full_path);
	entry->display_name = entry->name;
	return (entry);
}

/*
** Add entry to ctx, growing the array if needed.
*/
static void	add_entry(t_dir_ctx *ctx, t_entry *entry)
{
	if (ctx->count == ctx->capacity)
		grow_entries(ctx);
	ctx->entries[ctx->count++] = entry;
	ctx->total_blocks += (blkcnt_t)entry->stat.st_blocks;
}

/*
** Free all entries and the entries array in ctx.
*/
void	free_dir_ctx(t_dir_ctx *ctx)
{
	t_entry	*e;
	int		i;

	i = 0;
	while (i < ctx->count)
	{
		e = ctx->entries[i];
		if (e->display_name && e->display_name != e->name)
			free(e->display_name);
		if (e->owner)
			free(e->owner);
		if (e->group)
			free(e->group);
		free(e->name);
		free(e);
		i++;
	}
	if (ctx->entries)
		free(ctx->entries);
	ctx->entries = NULL;
	ctx->count = 0;
	ctx->capacity = 0;
	ctx->total_blocks = 0;
}

/*
** Open `path` as a directory, iterate entries, and populate `ctx`.
** When show_all is 0, skip entries starting with '.'.
** When show_all is 1, include all entries AND synthesise "." and "..".
** Returns 0 on success, -1 if opendir fails.
*/
int	list_entries(const char *path, t_options *opts, t_dir_ctx *ctx)
{
	DIR				*dir;
	struct dirent	*ent;
	t_entry			*entry;

	dir = opendir(path);
	if (!dir)
	{
		ft_ls_perror(path, errno);
		return (-1);
	}
	ctx->path = (char *)path;
	ctx->entries = NULL;
	ctx->count = 0;
	ctx->capacity = 0;
	ctx->total_blocks = 0;
	if (opts->show_all)
	{
		entry = make_dot_entry(path, ".");
		if (entry)
			add_entry(ctx, entry);
		entry = make_dot_entry(path, "..");
		if (entry)
			add_entry(ctx, entry);
	}
	errno = 0;
	ent = readdir(dir);
	while (ent)
	{
		if (!opts->show_all && ent->d_name[0] == '.')
		{
			ent = readdir(dir);
			continue ;
		}
		if (opts->show_all && (ft_strncmp(ent->d_name, ".", 2) == 0
				|| ft_strncmp(ent->d_name, "..", 3) == 0))
		{
			ent = readdir(dir);
			continue ;
		}
		entry = make_entry(path, ent->d_name);
		if (entry)
			add_entry(ctx, entry);
		ent = readdir(dir);
	}
	closedir(dir);
	return (0);
}
