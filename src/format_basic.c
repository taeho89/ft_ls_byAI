/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   format_basic.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
** Print a single filename followed by newline (basic / non-long format).
*/
void	format_basic(t_entry *entry)
{
	ft_printf("%s\n", entry->name);
}
