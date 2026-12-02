#include "get_next_line_bonus.h"

static void	polish_list(t_list **saved)
{
	t_list	*last;
	int		i;
	int		j;

	if (!saved || !*saved)
		return ;
	last = last_node(*saved);
	i = 0;
	while (last->str_buf[i] && last->str_buf[i] != '\n')
		i++;
	if (last->str_buf[i] == '\n')
		i++;
	if (!last->str_buf[i])
	{
		dealloc(saved, NULL);
		return ;
	}
	j = 0;
	while (last->str_buf[i])
		last->str_buf[j++] = last->str_buf[i++];
	last->str_buf[j] = '\0';
	dealloc(saved, last);
}

static int	append(t_list **saved, char *buffer)
{
	t_list	*last;
	t_list	*new_node;

	last = last_node(*saved);
	new_node = malloc(sizeof(t_list));
	if (!new_node)
	{
		free(buffer);
		return (-1);
	}
	if (!last)
		*saved = new_node;
	else
		last->next = new_node;
	new_node->str_buf = buffer;
	new_node->next = NULL;
	return (0);
}

static int	creat_list(t_list **saved, int fd)
{
	char	*buffer;
	int		byte_read;

	while (!found_new_line(*saved))
	{
		buffer = malloc(BUFFER_SIZE + 1);
		if (!buffer)
			return (-1);
		byte_read = read(fd, buffer, BUFFER_SIZE);
		if (byte_read <= 0)
		{
			free(buffer);
			if (byte_read < 0)
				return (-1);
			return (0);
		}
		buffer[byte_read] = '\0';
		if (append(saved, buffer) < 0)
			return (-1);
	}
	return (1);
}

static char	*get_line(t_list *saved)
{
	char	*line;

	if (!saved)
		return (NULL);
	line = malloc(len_to_new_line(saved) + 1);
	if (!line)
		return (NULL);
	ft_copy(saved, line);
	return (line);
}

char	*get_next_line(int fd)
{
	static t_list	*saved[1024];
	char			*line;
	char			c;

	if (fd < 0 || BUFFER_SIZE <= 0)
		return (NULL);
	if (read(fd, &c, 0) < 0)
		return (NULL);
	if (creat_list(&saved[fd], fd) < 0)
	{
		dealloc(&saved[fd], NULL);
		return (NULL);
	}
	if (!saved[fd])
		return (NULL);
	line = get_line(saved[fd]);
	if (!line)
		return (NULL);
	polish_list(&saved[fd]);
	return (line);
}