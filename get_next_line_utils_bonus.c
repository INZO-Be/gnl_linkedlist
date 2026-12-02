#include "get_next_line_bonus.h"

t_list	*last_node(t_list *list)
{
	if (!list)
		return (NULL);
	while (list->next)
		list = list->next;
	return (list);
}

void	dealloc(t_list **list, t_list *stop)
{
	t_list	*tmp;

	if (!list)
		return ;
	while (*list && *list != stop)
	{
		tmp = (*list)->next;
		free((*list)->str_buf);
		free(*list);
		*list = tmp;
	}
}

int	found_new_line(t_list *saved)
{
	int	i;

	while (saved)
	{
		i = 0;
		while (saved->str_buf[i])
		{
			if (saved->str_buf[i] == '\n')
				return (1);
			i++;
		}
		saved = saved->next;
	}
	return (0);
}

int	len_to_new_line(t_list *saved)
{
	int	i;
	int	len;

	len = 0;
	while (saved)
	{
		i = 0;
		while (saved->str_buf[i])
		{
			len++;
			if (saved->str_buf[i++] == '\n')
				return (len);
		}
		saved = saved->next;
	}
	return (len);
}

void	ft_copy(t_list *saved, char *line)
{
	int	i;
	int	j;

	j = 0;
	while (saved)
	{
		i = 0;
		while (saved->str_buf[i])
		{
			line[j++] = saved->str_buf[i];
			if (saved->str_buf[i++] == '\n')
			{
				line[j] = '\0';
				return ;
			}
		}
		saved = saved->next;
	}
	line[j] = '\0';
}
