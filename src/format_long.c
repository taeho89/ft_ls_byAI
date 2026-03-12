/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   format_long.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ft_ls                                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#             */
/*   Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
** Build a 10-character permission string from stat.st_mode.
** Result stored in entry->perms (11 bytes with NUL terminator).
**
** perms[0]: file type character
** perms[1-3]: owner rwx (setuid: x→s, no-x→S)
** perms[4-6]: group rwx (setgid: x→s, no-x→S)
** perms[7-9]: other rwx (sticky: x→t, no-x→T)
*/
void	build_perms_string(t_entry *entry)
{
	mode_t	m;
	char	*p;

	m = entry->stat.st_mode;
	p = entry->perms;
	if (S_ISREG(m))
		p[0] = '-';
	else if (S_ISDIR(m))
		p[0] = 'd';
	else if (S_ISLNK(m))
		p[0] = 'l';
	else if (S_ISBLK(m))
		p[0] = 'b';
	else if (S_ISCHR(m))
		p[0] = 'c';
	else if (S_ISFIFO(m))
		p[0] = 'p';
	else if (S_ISSOCK(m))
		p[0] = 's';
	else
		p[0] = '?';
	p[1] = (m & S_IRUSR) ? 'r' : '-';
	p[2] = (m & S_IWUSR) ? 'w' : '-';
	if (m & S_ISUID)
		p[3] = (m & S_IXUSR) ? 's' : 'S';
	else
		p[3] = (m & S_IXUSR) ? 'x' : '-';
	p[4] = (m & S_IRGRP) ? 'r' : '-';
	p[5] = (m & S_IWGRP) ? 'w' : '-';
	if (m & S_ISGID)
		p[6] = (m & S_IXGRP) ? 's' : 'S';
	else
		p[6] = (m & S_IXGRP) ? 'x' : '-';
	p[7] = (m & S_IROTH) ? 'r' : '-';
	p[8] = (m & S_IWOTH) ? 'w' : '-';
	if (m & S_ISVTX)
		p[9] = (m & S_IXOTH) ? 't' : 'T';
	else
		p[9] = (m & S_IXOTH) ? 'x' : '-';
	p[10] = '\0';
}

/*
** Convert an unsigned long long to a decimal string in buf.
** buf must be at least 21 bytes.
*/
static void	ull_to_str(unsigned long long n, char *buf)
{
	char	tmp[21];
	int		i;
	int		len;

	if (n == 0)
	{
		buf[0] = '0';
		buf[1] = '\0';
		return ;
	}
	i = 0;
	while (n > 0)
	{
		tmp[i++] = '0' + (n % 10);
		n /= 10;
	}
	len = i;
	i = 0;
	while (i < len)
	{
		buf[i] = tmp[len - 1 - i];
		i++;
	}
	buf[len] = '\0';
}

/*
** Resolve UID→owner name and GID→group name for the entry.
** If getpwuid / getgrgid returns NULL, leaves entry->owner/group NULL
** and fills uid_str / gid_str with decimal representations.
*/
void	resolve_owner_group(t_entry *entry)
{
	struct passwd	*pw;
	struct group	*gr;
	char			tmp[21];

	pw = getpwuid(entry->stat.st_uid);
	if (pw)
	{
		entry->owner = ft_strdup(pw->pw_name);
		if (!entry->owner)
			malloc_fail_exit();
	}
	else
	{
		ull_to_str((unsigned long long)entry->stat.st_uid, tmp);
		ft_strlcpy(entry->uid_str, tmp, sizeof(entry->uid_str));
		entry->owner = NULL;
	}
	gr = getgrgid(entry->stat.st_gid);
	if (gr)
	{
		entry->group = ft_strdup(gr->gr_name);
		if (!entry->group)
			malloc_fail_exit();
	}
	else
	{
		ull_to_str((unsigned long long)entry->stat.st_gid, tmp);
		ft_strlcpy(entry->gid_str, tmp, sizeof(entry->gid_str));
		entry->group = NULL;
	}
}

/*
** Format the modification time into entry->time_str (12 chars + NUL).
** Threshold: 15778476 seconds (~6 months).
** Recent (mtime > now - 15778476 AND mtime < now): "%b %e %H:%M" (12 chars)
** Non-recent: "%b %e  %Y" (12 chars — two spaces before year)
*/
void	format_time_field(t_entry *entry, time_t now)
{
	struct tm	*tm_info;
	time_t		mtime;
	time_t		six_months_ago;

	mtime = entry->stat.st_mtime;
	six_months_ago = now - 15778476L;
	tm_info = localtime(&mtime);
	if (!tm_info)
	{
		ft_strlcpy(entry->time_str, "????????????", sizeof(entry->time_str));
		return ;
	}
	if (mtime > six_months_ago && mtime <= now + 1)
		strftime(entry->time_str, sizeof(entry->time_str), "%b %e %H:%M",
			tm_info);
	else
		strftime(entry->time_str, sizeof(entry->time_str), "%b %e  %Y",
			tm_info);
}

/*
** Format the size field (or major,minor for block/char devices) into buf.
** buf must be at least 32 bytes.
*/
void	format_size_or_dev(t_entry *entry, char buf[32])
{
	mode_t			m;
	unsigned int	maj;
	unsigned int	min;
	char			maj_str[12];
	char			min_str[12];

	m = entry->stat.st_mode;
	if (S_ISBLK(m) || S_ISCHR(m))
	{
		maj = (unsigned int)major(entry->stat.st_rdev);
		min = (unsigned int)minor(entry->stat.st_rdev);
		ull_to_str((unsigned long long)maj, maj_str);
		ull_to_str((unsigned long long)min, min_str);
		ft_strlcpy(buf, maj_str, 32);
		ft_strlcat(buf, ", ", 32);
		ft_strlcat(buf, min_str, 32);
	}
	else
		ull_to_str((unsigned long long)entry->stat.st_size, buf);
}

/*
** Build the display name for an entry:
** - For symlinks: try readlink(); on success set "name -> target".
** - For non-symlinks: display_name = name (no allocation).
** dir_path is the directory containing the entry.
*/
void	build_display_name(t_entry *entry, const char *dir_path)
{
	char	target[4096];
	ssize_t	len;
	char	*full_path;
	char	*tmp;
	char	*result;
	size_t	name_len;
	size_t	target_len;

	if (!S_ISLNK(entry->stat.st_mode))
	{
		entry->display_name = entry->name;
		return ;
	}
	tmp = ft_strjoin(dir_path, "/");
	if (!tmp)
		malloc_fail_exit();
	full_path = ft_strjoin(tmp, entry->name);
	free(tmp);
	if (!full_path)
		malloc_fail_exit();
	len = readlink(full_path, target, sizeof(target) - 1);
	free(full_path);
	if (len == -1)
	{
		entry->display_name = entry->name;
		return ;
	}
	target[len] = '\0';
	name_len = ft_strlen(entry->name);
	target_len = (size_t)len;
	result = malloc(name_len + 4 + target_len + 1);
	if (!result)
		malloc_fail_exit();
	ft_strlcpy(result, entry->name, name_len + 1);
	ft_strlcpy(result + name_len, " -> ", 5);
	ft_strlcpy(result + name_len + 4, target, target_len + 1);
	entry->display_name = result;
}
