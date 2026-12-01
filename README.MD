Get Next Line

📖 Description

Get Next Line is a 42 School project written in C. The goal is to create a function that reads a file descriptor line by line.

The function returns one line per call, including the newline character (\n) when it exists.

This project introduces important concepts in C programming, such as:

* Static variables.
* File descriptors.
* The read() system call.
* Dynamic memory allocation.
* Linked lists.
* Memory management.

⚙️ How It Works

This implementation uses a linked list to store the data read from a file descriptor.

Instead of storing all the data in a single string, each node contains a buffer filled by read().

The implementation follows four main steps:

1. creat_list()

Reads data from the file descriptor using read() and stores it in linked list nodes.

Reading continues until:

* A newline character is found.
* End of file is reached.
* A reading or allocation error occurs.

2. get_line()

Extracts the next line from the linked list and allocates memory for the returned string.

3. polish_list()

Removes the data that has already been returned and preserves the remaining characters for the next call.

4. dealloc()

Handles memory deallocation by freeing the linked list nodes and their allocated buffers.

🧠 Static Variable

The project uses a static variable to preserve the linked list between function calls.

This allows the function to keep the remaining data in memory instead of reading it again.

📌 Function Prototype

char *get_next_line(int fd);

Parameters

* fd: The file descriptor to read from.

Return Value

* Returns the next line read from the file descriptor.
* Returns NULL when there is nothing left to read or when an error occurs.

🛠️ Compilation

Compile the project using:

cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
get_next_line.c get_next_line_utils.c main.c -o gnl

You can change BUFFER_SIZE to test different reading sizes.

🚀 Usage

Example:

#include "get_next_line.h"
#include <fcntl.h>
#include <stdio.h>
int main(void)
{
    int     fd;
    char    *line;
    fd = open("test.txt", O_RDONLY);
    if (fd < 0)
        return (1);
    while ((line = get_next_line(fd)) != NULL)
    {
        printf("%s", line);
        free(line);
    }
    close(fd);
    return (0);
}

📚 What I Learned

Through this project, I practiced:

* Understanding how file descriptors work.
* Using read() to retrieve data from files.
* Understanding static variable lifetime.
* Managing dynamically allocated memory.
* Building and manipulating linked lists.
* Working with pointers and pointer-to-pointer.
* Handling EOF and reading errors.

🏫 Project Information

* School: 42
* Project: Get Next Line
* Language: C
* Standard: C with 42 Norminette conventions