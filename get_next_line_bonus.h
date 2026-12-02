#ifndef GET_NEXT_LINE_BONUS_H
# define GET_NEXT_LINE_BONUS_H

# include <unistd.h>
# include <stdlib.h>
# include <fcntl.h>

typedef struct s_list
{
	char			*str_buf;
	struct s_list	*next;
}				t_list;

# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 5
# endif

char	*get_next_line(int fd);
t_list	*last_node(t_list *list);
void	dealloc(t_list **list, t_list *stop);
int		found_new_line(t_list *saved);
int		len_to_new_line(t_list *saved);
void	ft_copy(t_list *saved, char *line);

#endif