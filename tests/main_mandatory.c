#include "get_next_line.h"
#include "test_support.h"
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>

static void	test_bad_descriptors(void)
{
	char	reason[256];
	int		fd;
	int		passed;

	reason[0] = '\0';
	passed = check_eof(-1, reason, sizeof(reason));
	report_test("negative file descriptor returns NULL", passed, reason);
	reason[0] = '\0';
	passed = check_eof(INT_MAX, reason, sizeof(reason));
	report_test("invalid positive descriptor returns NULL", passed, reason);
	fd = open("test_files/empty.txt", O_RDONLY);
	if (fd < 0)
	{
		report_test("closed descriptor returns NULL", 0,
			"could not open empty fixture");
		return ;
	}
	close(fd);
	reason[0] = '\0';
	passed = check_eof(fd, reason, sizeof(reason));
	report_test("closed descriptor returns NULL", passed, reason);
}

static void	test_empty_device(void)
{
	char	reason[256];
	int		fd;
	int		passed;

	fd = open("/dev/null", O_RDONLY);
	if (fd < 0)
	{
		report_test("empty file descriptor returns NULL", 0,
			"could not open /dev/null");
		return ;
	}
	reason[0] = '\0';
	passed = check_eof(fd, reason, sizeof(reason));
	if (passed)
		passed = check_eof(fd, reason, sizeof(reason));
	close(fd);
	report_test("empty file descriptor returns NULL", passed, reason);
}

int	main(void)
{
	size_t	short_len;
	size_t	buffer_size;

	buffer_size = (size_t)BUFFER_SIZE;
	run_file_case("empty file", "test_files/empty.txt", "", 0);
	run_file_case("one character", "test_files/one_char.txt", "Q", 1);
	run_file_case("one line ending with newline",
		"test_files/simple.txt", "One simple line\n", 16);
	run_file_case("one line without newline",
		"test_files/no_newline.txt", "No final newline", 16);
	run_file_case("multiple lines, final line has no newline",
		"test_files/multiple_lines.txt", "first\nsecond\nlast", 17);
	run_file_case("file containing only newline characters",
		"test_files/only_newlines.txt", "\n\n\n\n", 4);
	run_repeated_file_case("long line fixture",
		"test_files/long_line.txt", 4096, 1);
	run_case("consecutive blank lines inside text",
		"top\n\n\nbottom\n", 13);
	run_case("CRLF bytes are preserved",
		"crlf\r\nnext\r\n", 12);
	run_case("multiple calls through EOF",
		"first\nsecond\nthird\n", 19);
	run_case("calling get_next_line again after EOF", "last\n", 5);
	short_len = 0;
	if (buffer_size > 1)
	{
		short_len = buffer_size - 1;
		if (short_len > 31)
			short_len = 31;
	}
	run_repeated_line_case("line shorter than BUFFER_SIZE", short_len, 1);
	run_repeated_line_case("line equal to BUFFER_SIZE",
		buffer_size, 1);
	run_repeated_line_case("line longer than BUFFER_SIZE",
		buffer_size + 7, 1);
	run_repeated_line_case("newline is last byte of a read chunk",
		buffer_size - 1, 1);
	run_repeated_line_case("full-size final line without newline",
		buffer_size, 0);
	run_case("requested read size is BUFFER_SIZE",
		"ab\ncdefghijkl\nz", 15);
	test_bad_descriptors();
	run_file_case("empty fixture descriptor returns NULL",
		"test_files/empty.txt", "", 0);
	test_empty_device();
	return (finish_tests());
}
