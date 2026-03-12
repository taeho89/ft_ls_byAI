/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse_options.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
** Apply a single flag character to opts.
** Returns 0 on success, -1 if the flag is unknown.
*/
static int	apply_flag(char flag, t_options *opts)
{
	if (flag == 'a')
		opts->show_all = 1;
	else if (flag == 'l')
		opts->long_format = 1;
	else if (flag == 'R')
		opts->recursive = 1;
	else if (flag == 'r')
		opts->reverse_sort = 1;
	else if (flag == 't')
		opts->sort_by_time = 1;
	else
		return (-1);
	return (0);
}

/*
** Parse argv, filling opts and setting *operand_idx to the first
** non-option argument index. Unknown flags emit an error and exit(2).
**
** Supports combined flags (-la) and separate flags (-l -a).
** Option processing stops at "--" or the first non-flag argument.
*/
void	parse_options(int argc, char **argv, t_options *opts, int *operand_idx)
{
	int		i;
	int		j;
	char	bad_flag_msg[30];

	i = 1;
	while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0')
	{
		if (argv[i][1] == '-' && argv[i][2] == '\0')
		{
			i++;
			break ;
		}
		j = 1;
		while (argv[i][j] != '\0')
		{
			if (apply_flag(argv[i][j], opts) == -1)
			{
				ft_strlcpy(bad_flag_msg, "illegal option -- ", 30);
				bad_flag_msg[18] = argv[i][j];
				bad_flag_msg[19] = '\0';
				write(2, "ft_ls: ", 7);
				write(2, bad_flag_msg, ft_strlen(bad_flag_msg));
				write(2, "\n", 1);
				exit(2);
			}
			j++;
		}
		i++;
	}
	*operand_idx = i;
}
