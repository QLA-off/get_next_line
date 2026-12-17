/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: klenesle <klenesle@student.42lehavre.fr    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 07:17:09 by klenesle          #+#    #+#             */
/*   Updated: 2026/12/17 07:35:43 by klenesle         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

static void	free_and_null(char **ptr)
{
	if (*ptr != NULL)
	{
		free(*ptr);
		*ptr = NULL;
	}
}

static char	*extract_line(int cut_index, char **stash)
{
	char	*line;
	char	*leftover;

	leftover = NULL;
	if (cut_index <= 0)
	{
		if (cut_index < 0 || *stash == NULL || **stash == '\0')
		{
			free_and_null(stash);
			return (NULL);
		}
		line = *stash;
		*stash = NULL;
		return (line);
	}
	leftover = ft_substr(*stash, cut_index, BUFFER_SIZE);
	line = *stash;
	line[cut_index] = 0;
	*stash = leftover;
	return (line);
}

static char	*read_until_newline(int fd, char **stash, char *read_buffer)
{
	ssize_t	bytes_read;
	char	*joined;
	char	*newline_ptr;

	newline_ptr = ft_strchr(*stash, '\n');
	joined = NULL;
	bytes_read = 0;
	while (newline_ptr == NULL)
	{
		bytes_read = read(fd, read_buffer, BUFFER_SIZE);
		if (bytes_read <= 0)
			return (extract_line(bytes_read, stash));
		read_buffer[bytes_read] = 0;
		joined = ft_strjoin(*stash, read_buffer);
		if (joined == NULL)
		{
			free_and_null(stash);
			return (NULL);
		}
		free_and_null(stash);
		*stash = joined;
		newline_ptr = ft_strchr(*stash, '\n');
	}
	return (extract_line(newline_ptr - *stash + 1, stash));
}

// fd default range on linux 0 -> 1023
// 0 = standard input (stdin)
// 1 = standard output (stdout)
// 2 = standard error (stderr)
char	*get_next_line(int fd)
{
	static char	*stash[1024 + 1];
	char		*read_buffer;
	char		*line;

	if (fd < 0 || BUFFER_SIZE <= 0 || fd > 1024)
	{
		return (NULL);
	}
	read_buffer = malloc(sizeof(char) * BUFFER_SIZE + 1);
	if (read_buffer == NULL)
	{
		return (NULL);
	}
	line = read_until_newline(fd, &stash[fd], read_buffer);
	free_and_null(&read_buffer);
	return (line);
}
