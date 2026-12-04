#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include <stddef.h>

char	*get_next_line(int fd);
int		create_input_fd(const char *data, size_t length);
int		check_line(int fd, const char *expected, size_t expected_len,
			char *reason, size_t size);
int		check_eof(int fd, char *reason, size_t size);
void	report_test(const char *name, int passed, const char *reason);
int		finish_tests(void);
int		run_case(const char *name, const char *expected, size_t length);
int		run_file_case(const char *name, const char *path,
			const char *expected, size_t length);
int		run_repeated_line_case(const char *name, size_t length, int newline);
int		run_repeated_file_case(const char *name, const char *path,
			size_t length, int newline);

#endif
