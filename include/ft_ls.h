/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_ls.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef FT_LS_H
# define FT_LS_H

# include "ft_printf.h"
# include <dirent.h>
# include <sys/stat.h>
# include <sys/types.h>
# include <pwd.h>
# include <grp.h>
# include <time.h>
# include <errno.h>
# include <string.h>
# include <stdlib.h>
# include <unistd.h>
# include <sys/sysmacros.h>

/*
** Parsed command-line flags (all default to 0 = off).
*/
typedef struct s_options
{
	int	show_all;    /* -a: show hidden files including . and .. */
	int	long_format; /* -l: long listing format */
	int	recursive;   /* -R: recurse into subdirectories */
	int	sort_by_time;/* -t: sort by modification time (newest first) */
	int	reverse_sort;/* -r: reverse sort order */
}	t_options;

/*
** A single directory entry with all metadata needed for display.
*/
typedef struct s_entry
{
	char		*name;          /* filename (not full path) */
	char		*display_name;  /* "name" or "name -> target" for symlinks */
	struct stat	stat;           /* lstat(2) result */
	char		perms[11];      /* "drwxr-xr-x\0" — 10 chars + NUL */
	char		*owner;         /* resolved from getpwuid; NULL → numeric */
	char		*group;         /* resolved from getgrgid; NULL → numeric */
	char		uid_str[16];    /* numeric fallback if owner == NULL */
	char		gid_str[16];    /* numeric fallback if group == NULL */
	char		time_str[13];   /* formatted mtime (12 chars + NUL) */
}	t_entry;

/*
** A directory being processed: entries + block total + path.
*/
typedef struct s_dir_ctx
{
	char		*path;        /* full path of directory */
	t_entry		**entries;    /* sorted array of t_entry pointers */
	int		count;        /* number of entries */
	int		capacity;     /* allocated capacity of entries array */
	blkcnt_t	total_blocks; /* sum of stat.st_blocks (512-byte units) */
}	t_dir_ctx;

/* Global exit status — set to 1 on any recoverable error */
extern int	g_exit_status;

/* ---------- error.c ---------- */
void	ft_ls_perror(const char *path, int err);
void	malloc_fail_exit(void);

/* ---------- parse_options.c ---------- */
void	parse_options(int argc, char **argv, t_options *opts, int *operand_idx);

/* ---------- list_entries.c ---------- */
int	list_entries(const char *path, t_options *opts, t_dir_ctx *ctx);
void	free_dir_ctx(t_dir_ctx *ctx);

/* ---------- sort_entries.c ---------- */
void	apply_sort(t_dir_ctx *ctx, t_options *opts);

/* ---------- format_basic.c ---------- */
void	format_basic(t_entry *entry);

/* ---------- format_long.c ---------- */
void	build_perms_string(t_entry *entry);
void	resolve_owner_group(t_entry *entry);
void	format_time_field(t_entry *entry, time_t now);
void	format_size_or_dev(t_entry *entry, char buf[32]);
void	build_display_name(t_entry *entry, const char *dir_path);

/* ---------- print_output.c ---------- */
void	print_ctx(t_dir_ctx *ctx, t_options *opts);
void	print_dir(const char *path, t_options *opts);

/* ---------- recurse.c ---------- */
void	recurse_dir(const char *path, t_options *opts, int is_first);

#endif
