/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sort_entries.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
** Byte-wise name comparison (LC_ALL=C semantics).
** Use ft_strncmp with a large bound (equivalent to strcmp).
*/
static int	cmp_name(const void *a, const void *b)
{
	const t_entry	*ea;
	const t_entry	*eb;

	ea = *(const t_entry **)a;
	eb = *(const t_entry **)b;
	return (ft_strncmp(ea->name, eb->name, 4096));
}

/*
** Sort by mtime descending (newest first).
** On tie, sort by name ascending.
*/
static int	cmp_time(const void *a, const void *b)
{
	const t_entry	*ea;
	const t_entry	*eb;
	time_t			ta;
	time_t			tb;
	long			na;
	long			nb;

	ea = *(const t_entry **)a;
	eb = *(const t_entry **)b;
	ta = ea->stat.st_mtime;
	tb = eb->stat.st_mtime;
	if (ta != tb)
	{
		if (ta > tb)
			return (-1);
		return (1);
	}
	na = ea->stat.st_mtim.tv_nsec;
	nb = eb->stat.st_mtim.tv_nsec;
	if (na != nb)
	{
		if (na > nb)
			return (-1);
		return (1);
	}
	return (ft_strncmp(ea->name, eb->name, 4096));
}

/*
** Apply the correct sort to ctx->entries based on opts.
** Reverse sort is achieved by negating the comparator result.
*/
void	apply_sort(t_dir_ctx *ctx, t_options *opts)
{
	int	(*cmp)(const void *, const void *);

	if (ctx->count <= 1)
		return ;
	if (opts->sort_by_time)
		cmp = cmp_time;
	else
		cmp = cmp_name;
	qsort(ctx->entries, ctx->count, sizeof(t_entry *), cmp);
	if (opts->reverse_sort)
	{
		int		lo;
		int		hi;
		t_entry	*tmp;

		lo = 0;
		hi = ctx->count - 1;
		while (lo < hi)
		{
			tmp = ctx->entries[lo];
			ctx->entries[lo] = ctx->entries[hi];
			ctx->entries[hi] = tmp;
			lo++;
			hi--;
		}
	}
}
