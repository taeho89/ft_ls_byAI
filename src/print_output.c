/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print_output.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
** Column widths for long-format output, computed per directory.
*/
typedef struct s_col_widths
{
	int	nlink_w;
	int	owner_w;
	int	group_w;
	int	size_w;
}	t_col_widths;

/*
** Return the number of decimal digits in n (minimum 1).
*/
static int	numlen_ull(unsigned long long n)
{
	int	len;

	if (n == 0)
		return (1);
	len = 0;
	while (n > 0)
	{
		n /= 10;
		len++;
	}
	return (len);
}

/*
** Compute per-directory maximum column widths for long format.
** Single pass through all entries.
*/
static void	compute_col_widths(t_entry **entries, int n, t_col_widths *w)
{
	int		i;
	int		nl;
	int		sl;
	char	size_buf[32];
	char	*owner_ptr;
	char	*group_ptr;

	w->nlink_w = 1;
	w->owner_w = 1;
	w->group_w = 1;
	w->size_w = 1;
	i = 0;
	while (i < n)
	{
		nl = numlen_ull((unsigned long long)entries[i]->stat.st_nlink);
		if (nl > w->nlink_w)
			w->nlink_w = nl;
		owner_ptr = entries[i]->owner ? entries[i]->owner : entries[i]->uid_str;
		sl = (int)ft_strlen(owner_ptr);
		if (sl > w->owner_w)
			w->owner_w = sl;
		group_ptr = entries[i]->group ? entries[i]->group : entries[i]->gid_str;
		sl = (int)ft_strlen(group_ptr);
		if (sl > w->group_w)
			w->group_w = sl;
		format_size_or_dev(entries[i], size_buf);
		sl = (int)ft_strlen(size_buf);
		if (sl > w->size_w)
			w->size_w = sl;
		i++;
	}
}

/*
** Print "total N\n" where N = sum(st_blocks) / 2 in 1024-byte units
** (ceiling division: (sum + 1) / 2).
*/
static void	print_total_line(blkcnt_t total_blocks)
{
	unsigned long long	display;
	char				buf[21];
	unsigned long long	n;
	int					i;
	char				tmp[21];

	display = ((unsigned long long)total_blocks + 1) / 2;
	n = display;
	if (n == 0)
	{
		ft_printf("total 0\n");
		return ;
	}
	i = 0;
	while (n > 0)
	{
		tmp[i++] = '0' + (n % 10);
		n /= 10;
	}
	tmp[i] = '\0';
	/* reverse */
	{
		int	lo;
		int	hi;
		char c;

		lo = 0;
		hi = i - 1;
		while (lo < hi)
		{
			c = tmp[lo];
			tmp[lo] = tmp[hi];
			tmp[hi] = c;
			lo++;
			hi--;
		}
	}
	ft_strlcpy(buf, tmp, sizeof(buf));
	ft_printf("total %s\n", buf);
}

/*
** Right-pad a string with spaces to width `w` and print it.
** For left-aligned fields.
*/
static void	print_left(const char *s, int w)
{
	int	len;
	int	pad;

	len = (int)ft_strlen(s);
	ft_printf("%s", s);
	pad = w - len;
	while (pad-- > 0)
		ft_printf(" ");
}

/*
** Right-align a string to width `w` by printing leading spaces.
*/
static void	print_right(const char *s, int w)
{
	int	len;
	int	pad;

	len = (int)ft_strlen(s);
	pad = w - len;
	while (pad-- > 0)
		ft_printf(" ");
	ft_printf("%s", s);
}

/*
** Print a single entry in long format using precomputed column widths.
*/
static void	print_long_entry(t_entry *entry, t_col_widths *w)
{
	char			nlink_buf[21];
	char			size_buf[32];
	char			ctmp;
	int			i;
	char			tmp[21];
	unsigned long long	nl;
	char			*owner_ptr;
	char			*group_ptr;

	/* nlink as string */
	nl = (unsigned long long)entry->stat.st_nlink;
	if (nl == 0)
	{
		nlink_buf[0] = '0';
		nlink_buf[1] = '\0';
	}
	else
	{
		i = 0;
		while (nl > 0)
		{
			tmp[i++] = '0' + (nl % 10);
			nl /= 10;
		}
		tmp[i] = '\0';
		{
			int	lo;
			int	hi;

			lo = 0;
			hi = i - 1;
			while (lo < hi)
			{
				ctmp = tmp[lo];
				tmp[lo] = tmp[hi];
				tmp[hi] = ctmp;
				lo++;
				hi--;
			}
		}
		ft_strlcpy(nlink_buf, tmp, sizeof(nlink_buf));
	}
	format_size_or_dev(entry, size_buf);
	owner_ptr = entry->owner ? entry->owner : entry->uid_str;
	group_ptr = entry->group ? entry->group : entry->gid_str;
	ft_printf("%s ", entry->perms);
	print_right(nlink_buf, w->nlink_w);
	ft_printf(" ");
	print_left(owner_ptr, w->owner_w);
	ft_printf(" ");
	print_left(group_ptr, w->group_w);
	ft_printf(" ");
	print_right(size_buf, w->size_w);
	ft_printf(" %s %s\n", entry->time_str, entry->display_name);
}

/*
** Prepare all long-format metadata for every entry in ctx.
** Called before printing: builds perms, resolves owner/group,
** formats time, and sets display_name.
*/
static void	prepare_long_entries(t_dir_ctx *ctx, time_t now)
{
	int	i;

	i = 0;
	while (i < ctx->count)
	{
		build_perms_string(ctx->entries[i]);
		resolve_owner_group(ctx->entries[i]);
		format_time_field(ctx->entries[i], now);
		build_display_name(ctx->entries[i], ctx->path);
		i++;
	}
}

/*
** Print the long-format listing for all entries in ctx.
*/
static void	print_long_format(t_dir_ctx *ctx)
{
	t_col_widths	w;
	time_t		now;
	int		i;

	now = time(NULL);
	prepare_long_entries(ctx, now);
	compute_col_widths(ctx->entries, ctx->count, &w);
	print_total_line(ctx->total_blocks);
	i = 0;
	while (i < ctx->count)
	{
		print_long_entry(ctx->entries[i], &w);
		i++;
	}
}

/*
** Print a pre-sorted, pre-populated dir context (long or basic format).
** Does NOT free ctx — caller is responsible for that.
** Used by recurse_dir to avoid double directory reads.
*/
void	print_ctx(t_dir_ctx *ctx, t_options *opts)
{
	int	i;

	if (opts->long_format)
		print_long_format(ctx);
	else
	{
		i = 0;
		while (i < ctx->count)
		{
			format_basic(ctx->entries[i]);
			i++;
		}
	}
}

/*
** List directory at `path` using the given options.
** Handles opendir failure, sorting, and dispatching to long or basic format.
*/
void	print_dir(const char *path, t_options *opts)
{
	t_dir_ctx	ctx;
	int		i;

	ft_memset(&ctx, 0, sizeof(ctx));
	if (list_entries(path, opts, &ctx) == -1)
		return ;
	apply_sort(&ctx, opts);
	if (opts->long_format)
		print_long_format(&ctx);
	else
	{
		i = 0;
		while (i < ctx.count)
		{
			format_basic(ctx.entries[i]);
			i++;
		}
	}
	free_dir_ctx(&ctx);
}
