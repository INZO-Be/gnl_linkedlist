#include "get_next_line_bonus.h"
#include "test_support.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int	expect_line(int fd, const char *expected, char *reason)
{
	return (check_line(fd, expected, strlen(expected), reason, 256));
}

static int	expect_eof(int fd, char *reason)
{
	return (check_eof(fd, reason, 256));
}

static void	test_two_descriptors(void)
{
	char	reason[256] = "";
	int		first;
	int		second;
	int		passed;

	first = create_input_fd("A1\nA2\nA3", 8);
	second = create_input_fd("B1\nB2\n", 6);
	passed = first >= 0 && second >= 0;
	if (passed)
	{
		passed = expect_line(first, "A1\n", reason);
		passed = passed && expect_line(second, "B1\n", reason);
		passed = passed && expect_line(first, "A2\n", reason);
		passed = passed && expect_line(second, "B2\n", reason);
		passed = passed && expect_line(first, "A3", reason);
		passed = passed && expect_eof(first, reason);
		passed = passed && expect_eof(second, reason);
	}
	else
		snprintf(reason, sizeof(reason), "could not create input descriptors");
	if (first >= 0)
		close(first);
	if (second >= 0)
		close(second);
	report_test("two fds preserve independent leftovers", passed, reason);
}

static void	test_three_descriptors(void)
{
	char	reason[256] = "";
	int		fd[3];
	int		passed;

	fd[0] = create_input_fd("red\nRED", 7);
	fd[1] = create_input_fd("green\n", 6);
	fd[2] = create_input_fd("blue\nBLUE\n", 10);
	passed = fd[0] >= 0 && fd[1] >= 0 && fd[2] >= 0;
	if (passed)
	{
		passed = expect_line(fd[0], "red\n", reason);
		passed = passed && expect_line(fd[1], "green\n", reason);
		passed = passed && expect_line(fd[2], "blue\n", reason);
		passed = passed && expect_line(fd[0], "RED", reason);
		passed = passed && expect_line(fd[2], "BLUE\n", reason);
		passed = passed && expect_eof(fd[0], reason);
		passed = passed && expect_eof(fd[1], reason);
		passed = passed && expect_eof(fd[2], reason);
	}
	else
		snprintf(reason, sizeof(reason), "could not create all descriptors");
	if (fd[0] >= 0)
		close(fd[0]);
	if (fd[1] >= 0)
		close(fd[1]);
	if (fd[2] >= 0)
		close(fd[2]);
	report_test("three fds and alternating calls", passed, reason);
}

static void	test_independent_eof(void)
{
	char	reason[256] = "";
	int		early;
	int		active;
	int		passed;

	early = create_input_fd("done\n", 5);
	active = create_input_fd("more1\nmore2\n", 12);
	passed = early >= 0 && active >= 0;
	if (passed)
	{
		passed = expect_line(early, "done\n", reason);
		passed = passed && expect_eof(early, reason);
		passed = passed && expect_line(active, "more1\n", reason);
		passed = passed && expect_line(active, "more2\n", reason);
		passed = passed && expect_eof(active, reason);
		passed = passed && expect_eof(early, reason);
	}
	else
		snprintf(reason, sizeof(reason), "could not create input descriptors");
	if (early >= 0)
		close(early);
	if (active >= 0)
		close(active);
	report_test("EOF on one fd leaves the other readable", passed, reason);
}

static void	test_empty_file_interleaving(void)
{
	char	reason[256] = "";
	int		empty;
	int		data;
	int		passed;

	empty = open("test_files/empty.txt", O_RDONLY);
	data = create_input_fd("kept\nnext", 9);
	passed = empty >= 0 && data >= 0;
	if (passed)
	{
		passed = expect_eof(empty, reason);
		passed = passed && expect_line(data, "kept\n", reason);
		passed = passed && expect_eof(empty, reason);
		passed = passed && expect_line(data, "next", reason);
		passed = passed && expect_eof(data, reason);
	}
	else
		snprintf(reason, sizeof(reason), "could not open both descriptors");
	if (empty >= 0)
		close(empty);
	if (data >= 0)
		close(data);
	report_test("empty fd stays independent while another has data",
		passed, reason);
}

static void	test_same_descriptor(void)
{
	char	reason[256] = "";
	int		fd;
	int		passed;

	fd = create_input_fd("a\nbb\nccc", 8);
	passed = fd >= 0;
	if (passed)
	{
		passed = expect_line(fd, "a\n", reason);
		passed = passed && expect_line(fd, "bb\n", reason);
		passed = passed && expect_line(fd, "ccc", reason);
		passed = passed && expect_eof(fd, reason);
		passed = passed && expect_eof(fd, reason);
	}
	else
		snprintf(reason, sizeof(reason), "could not create input descriptor");
	if (fd >= 0)
		close(fd);
	report_test("repeated calls on one fd, final line without newline",
		passed, reason);
}

static void	test_closed_descriptor(void)
{
	char	reason[256] = "";
	int		fd;
	int		passed;

	fd = open("/dev/null", O_RDONLY);
	if (fd < 0)
	{
		report_test("closed fd returns NULL", 0, "could not open /dev/null");
		return ;
	}
	close(fd);
	passed = expect_eof(fd, reason);
	report_test("closed fd returns NULL", passed, reason);
}

static void	test_reused_descriptor(void)
{
	char	reason[256] = "";
	int		first_fd;
	int		next_fd;
	int		passed;

	first_fd = create_input_fd("old\nleft", 8);
	passed = first_fd >= 0;
	if (passed)
	{
		passed = expect_line(first_fd, "old\n", reason);
		passed = passed && expect_line(first_fd, "left", reason);
		passed = passed && expect_eof(first_fd, reason);
	}
	if (first_fd >= 0)
		close(first_fd);
	next_fd = create_input_fd("new\nfresh", 9);
	if (next_fd < 0)
		passed = 0;
	else if (first_fd >= 0 && next_fd != first_fd)
	{
		if (dup2(next_fd, first_fd) < 0)
		{
			passed = 0;
			snprintf(reason, sizeof(reason), "could not reuse the fd number");
		}
		else
		{
			close(next_fd);
			next_fd = first_fd;
		}
	}
	if (passed)
	{
		passed = expect_line(next_fd, "new\n", reason);
		passed = passed && expect_line(next_fd, "fresh", reason);
		passed = passed && expect_eof(next_fd, reason);
	}
	if (next_fd >= 0)
		close(next_fd);
	if (!passed && !reason[0])
		snprintf(reason, sizeof(reason), "could not create input descriptors");
	report_test("fd number can be reused after its input is consumed",
		passed, reason);
}

int	main(void)
{
	test_two_descriptors();
	test_three_descriptors();
	test_independent_eof();
	test_empty_file_interleaving();
	test_same_descriptor();
	test_closed_descriptor();
	test_reused_descriptor();
	return (finish_tests());
}
