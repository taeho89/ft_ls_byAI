/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   error.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

int	g_exit_status = 0;

/*
** Write a formatted error message to stderr:
**   "ft_ls: <path>: <strerror>\n"
** Uses write(2) directly to avoid printf dependency on stderr.
*/
void	ft_ls_perror(const char *path, int err)
{
	const char	*msg;
	const char	*prefix;

	prefix = "ft_ls: ";
	msg = strerror(err);
	write(2, prefix, 7);
	write(2, path, ft_strlen(path));
	write(2, ": ", 2);
	write(2, msg, ft_strlen(msg));
	write(2, "\n", 1);
	g_exit_status = 1;
}

/*
** Called when malloc/realloc returns NULL.
** Prints an error to stderr and exits with status 1.
*/
void	malloc_fail_exit(void)
{
	const char	*msg;

	msg = strerror(ENOMEM);
	write(2, "ft_ls: malloc: ", 15);
	write(2, msg, ft_strlen(msg));
	write(2, "\n", 1);
	exit(1);
}
