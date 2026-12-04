#include "test_support.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int	g_total;
static int	g_failed;

static int	colors_enabled(void)
{
	return (isatty(STDOUT_FILENO) && getenv("NO_COLOR") == NULL);
}

static int	write_all(int fd, const char *data, size_t length)
{
	ssize_t	written;
	size_t	offset;

	offset = 0;
	while (offset < length)
	{
		written = write(fd, data + offset, length - offset);
		if (written < 0 && errno == EINTR)
			continue ;
		if (written <= 0)
			return (-1);
		offset += (size_t)written;
	}
	return (0);
}

int	create_input_fd(const char *data, size_t length)
{
	char	path[] = "/tmp/gnl_test_XXXXXX";
	int		fd;

	fd = mkstemp(path);
	if (fd < 0)
		return (-1);
	unlink(path);
	if (write_all(fd, data, length) < 0 || lseek(fd, 0, SEEK_SET) < 0)
	{
		close(fd);
		return (-1);
	}
	return (fd);
}

int	check_line(int fd, const char *expected, size_t expected_len,
		char *reason, size_t size)
{
	char	*actual;
	size_t	actual_len;
	size_t	i;

	actual = get_next_line(fd);
	if (!actual)
	{
		snprintf(reason, size, "expected a line but got NULL");
		return (0);
	}
	actual_len = strlen(actual);
	if (actual_len != expected_len)
	{
		snprintf(reason, size, "expected %lu bytes, got %lu",
			(unsigned long)expected_len, (unsigned long)actual_len);
		free(actual);
		return (0);
	}
	i = 0;
	while (i < expected_len && actual[i] == expected[i])
		i++;
	if (i != expected_len)
	{
		snprintf(reason, size, "byte %lu differs (expected 0x%02x, got 0x%02x)",
			(unsigned long)i, (unsigned char)expected[i],
			(unsigned char)actual[i]);
		free(actual);
		return (0);
	}
	free(actual);
	return (1);
}

int	check_eof(int fd, char *reason, size_t size)
{
	char	*actual;

	actual = get_next_line(fd);
	if (actual)
	{
		snprintf(reason, size, "expected NULL at EOF, got \"%s\"", actual);
		free(actual);
		return (0);
	}
	return (1);
}

void	report_test(const char *name, int passed, const char *reason)
{
	const char	*color;
	const char	*reset;

	g_total++;
	color = "";
	reset = "";
	if (colors_enabled())
	{
		if (passed)
			color = "\033[1;32m";
		else
			color = "\033[1;31m";
		reset = "\033[0m";
	}
	if (passed)
		printf("%sPASS%s: %s\n", color, reset, name);
	else
	{
		g_failed++;
		printf("%sFAIL%s: %s: %s\n", color, reset, name, reason);
	}
}

static void	drain_fd(int fd)
{
	char	*line;
	int		count;

	count = 0;
	while (count++ < 100000)
	{
		line = get_next_line(fd);
		if (!line)
			break ;
		free(line);
	}
}

static int	verify_fd(const char *name, int fd, const char *expected,
		size_t length)
{
	char	reason[256];
	size_t	offset;
	size_t	line_len;
	int		passed;

	offset = 0;
	passed = 1;
	while (offset < length)
	{
		line_len = offset;
		while (line_len < length && expected[line_len] != '\n')
			line_len++;
		if (line_len < length)
			line_len++;
		reason[0] = '\0';
		if (!check_line(fd, expected + offset, line_len - offset,
				reason, sizeof(reason)))
		{
			passed = 0;
			break ;
		}
		offset = line_len;
	}
	if (passed && !check_eof(fd, reason, sizeof(reason)))
		passed = 0;
	if (passed && !check_eof(fd, reason, sizeof(reason)))
		passed = 0;
	if (!passed)
		drain_fd(fd);
	if (passed)
		reason[0] = '\0';
	report_test(name, passed, reason);
	return (passed);
}

int	run_case(const char *name, const char *expected, size_t length)
{
	int	fd;
	int	passed;

	fd = create_input_fd(expected, length);
	if (fd < 0)
	{
		report_test(name, 0, "could not create the temporary input file");
		return (0);
	}
	passed = verify_fd(name, fd, expected, length);
	close(fd);
	return (passed);
}

int	run_file_case(const char *name, const char *path,
		const char *expected, size_t length)
{
	char	*contents;
	size_t	offset;
	ssize_t	bytes_read;
	int		fd;
	int		passed;

	fd = open(path, O_RDONLY);
	if (fd < 0)
	{
		report_test(name, 0, "could not open the fixture file");
		return (0);
	}
	contents = malloc(length + 1);
	if (!contents)
	{
		close(fd);
		report_test(name, 0, "could not allocate fixture verification memory");
		return (0);
	}
	offset = 0;
	while (offset < length)
	{
		bytes_read = read(fd, contents + offset, length - offset);
		if (bytes_read <= 0)
			break ;
		offset += (size_t)bytes_read;
	}
	contents[offset] = '\0';
	passed = offset == length && memcmp(contents, expected, length) == 0;
	if (passed)
		passed = read(fd, contents, 1) == 0;
	free(contents);
	if (!passed || lseek(fd, 0, SEEK_SET) < 0)
	{
		close(fd);
		report_test(name, 0, "fixture bytes do not match the expected content");
		return (0);
	}
	passed = verify_fd(name, fd, expected, length);
	close(fd);
	return (passed);
}

int	run_repeated_line_case(const char *name, size_t length, int newline)
{
	char	*data;
	size_t	total;
	int		passed;

	total = length + (size_t)newline;
	data = malloc(total + 1);
	if (!data)
	{
		report_test(name, 0, "could not allocate the test fixture");
		return (0);
	}
	memset(data, 'L', length);
	if (newline)
		data[length] = '\n';
	data[total] = '\0';
	passed = run_case(name, data, total);
	free(data);
	return (passed);
}

int	run_repeated_file_case(const char *name, const char *path,
		size_t length, int newline)
{
	char	*data;
	size_t	total;
	int		passed;

	total = length + (size_t)newline;
	data = malloc(total + 1);
	if (!data)
	{
		report_test(name, 0, "could not allocate the expected fixture bytes");
		return (0);
	}
	memset(data, 'L', length);
	if (newline)
		data[length] = '\n';
	data[total] = '\0';
	passed = run_file_case(name, path, data, total);
	free(data);
	return (passed);
}

int	finish_tests(void)
{
	const char	*color;
	const char	*reset;

	color = "";
	reset = "";
	if (colors_enabled())
	{
		if (g_failed == 0)
			color = "\033[1;32m";
		else
			color = "\033[1;31m";
		reset = "\033[0m";
	}
	printf("\n%sTests: %d total, %d passed, %d failed%s\n",
		color, g_total, g_total - g_failed, g_failed, reset);
	return (g_failed != 0);
}
