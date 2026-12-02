# Get Next Line: A Study Guide to This Project

This guide describes the code currently in this project, not a generic GNL
implementation. The project contains both a mandatory implementation and a
bonus implementation. They use the same linked-list strategy, but keep their
saved data differently.

## Project files

| File | What it contains |
|---|---|
| [get_next_line.c](./get_next_line.c) | Mandatory `get_next_line()` and its private helpers |
| [get_next_line.h](./get_next_line.h) | Mandatory list type, `BUFFER_SIZE`, and helper declarations |
| [get_next_line_utils.c](./get_next_line_utils.c) | Mandatory linked-list and copying helpers |
| [get_next_line_bonus.c](./get_next_line_bonus.c) | Bonus `get_next_line()` and private helpers |
| [get_next_line_bonus.h](./get_next_line_bonus.h) | Bonus list type, `BUFFER_SIZE`, and helper declarations |
| [get_next_line_utils_bonus.c](./get_next_line_utils_bonus.c) | Bonus versions of the linked-list and copying helpers |
| [main.c](./main.c) | A test driver that reads `test.txt`, prints each line, and frees it |
| [test.txt](./test.txt) | The Lorem Ipsum input used by the test driver |
| [README.MD](./README.MD) | Project summary and a mandatory build example |

There is no Makefile in the project root. Compile either the mandatory pair or
the bonus pair, not both pairs together: both implementations define a function
named `get_next_line`, and their utility files define the same helper symbols.

The requested walkthrough below uses `Hello\nWorld\n42` with
`BUFFER_SIZE = 5`. That is a teaching example. The actual `test.txt` contains
Lorem Ipsum paragraphs instead.

## 1. What Get Next Line does

`get_next_line(int fd)` returns one line from a file descriptor each time it is
called. A returned line includes its `\n` when the input contains one. If the
last line reaches end-of-file without a newline, that final text is returned
without adding a newline. After all input has been consumed, the function
returns `NULL`.

The problem it solves is that a call to `read()` does not understand lines. It
reads a requested number of bytes, which may contain part of a line, one whole
line, or several lines. GNL keeps bytes that were read but not returned, so the
next call can continue from the correct place.

### File descriptors and `read()`

A file descriptor, or `fd`, is a small integer used by the operating system to
identify an open input or output resource. `open("test.txt", O_RDONLY)` in
`main.c` asks the operating system to open the file for reading and returns an
fd. The code passes that integer to `get_next_line()`.

`read(fd, buffer, BUFFER_SIZE)` asks the operating system to put up to
`BUFFER_SIZE` bytes into `buffer`. Its return value is:

| `read()` result | Meaning in this implementation |
|---|---|
| Positive number | That many bytes were placed in the buffer |
| `0` | End-of-file (EOF); no more bytes are available now |
| `-1` | A read error occurred |

`read()` is allowed to return fewer bytes than requested. The code uses the
actual return value, places a `'\0'` after those bytes, and continues reading
if it still needs a newline.

Before reading data, each implementation calls `read(fd, &c, 0)`. The request
length is zero, so it does not consume input. The code uses a negative result
as an early check for an invalid or unusable descriptor.

### `BUFFER_SIZE`

`BUFFER_SIZE` is the maximum number of bytes requested in each data-reading
call to `read()`. Both headers define it as `5` unless the compiler supplies a
different value. For example:

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=5 \
	get_next_line.c get_next_line_utils.c main.c -o gnl
```

The code allocates `BUFFER_SIZE + 1` bytes for every read buffer. The extra byte
stores the terminating `'\0'`, making the bytes usable as a C string.

### Why `saved` is static

In the mandatory implementation, `saved` is declared inside
`get_next_line()` as:

```c
static t_list *saved;
```

Normally, a function's local variables stop existing when the function
returns. A `static` local variable keeps its value between calls. It starts as
`NULL` automatically and continues to point to unread data after each call.

The bonus implementation instead declares:

```c
static t_list *saved[1024];
```

That is an array of 1024 list-head pointers. It keeps a separate list for each
fd index, allowing calls for different descriptors to keep separate saved
bytes, provided the fd is within the array's bounds.

### Why a linked list

Each successful read gets its own node and buffer. The implementation can
append a newly read chunk without first calculating how large one combined
string must be. The list also makes it possible to free old chunks and retain
the final chunk that contains unread characters.

The list is temporary storage for data from `read()`. It is not the returned
line. `get_line()` allocates a separate string for the caller.

## 2. Data structure and memory model

Both headers define the same-shaped node:

```c
typedef struct s_list
{
	char			*str_buf;
	struct s_list	*next;
}				t_list;
```

Each node has two fields:

* `str_buf` points to a separately allocated character buffer.
* `next` points to the next allocated node, or is `NULL` at the end.

The node and its character buffer are separate allocations:

```text
static saved
    |
    v
  +--------------------------+        +-----------------------+
  | heap: one t_list node    |        | heap: character data  |
  | str_buf -----------------|------->| 'H' 'e' ... '\0'      |
  | next --------------------|---+    +-----------------------+
  +--------------------------+   |
                                 +----> next node, if any
```

`malloc(sizeof(t_list))` allocates the node structure.
`malloc(BUFFER_SIZE + 1)` allocates its `str_buf`. The node owns the buffer
after `append()` successfully attaches it. `dealloc()` frees the buffer and
then the node.

`get_line()` also uses `malloc()`, but that allocation belongs to the caller.
In this project's `main()`, each returned line is printed and then released
with `free(line)`.

## 3. Mandatory implementation: every function

The mandatory implementation is in [get_next_line.c](./get_next_line.c) and
[get_next_line_utils.c](./get_next_line_utils.c).

### `polish_list(t_list **saved)` — `get_next_line.c`

**Purpose:** Remove the characters already returned to the caller while
preserving any unread characters for the next call.

**Parameter:** `saved` is the address of the list-head pointer. The function
can therefore change the caller's `saved` pointer through `*saved`.

**Return:** No return value.

**Variables:**

* `last` points to the final node in the list.
* `i` scans to the first newline in `last->str_buf`, then moves past it.
* `j` is the destination index used to shift the unread suffix to the front
  of that same buffer.

**Execution and memory:**

1. If `saved` itself is `NULL`, or if `*saved` is `NULL`, there is no list to
   clean. The function returns.
2. `last_node(*saved)` finds the final node.
3. The first loop advances `i` until it reaches `'\n'` or the string terminator.
4. If `i` is on a newline, `i++` makes it point just after that newline.
5. If the character at `i` is `'\0'`, no unread suffix remains. Calling
   `dealloc(saved, NULL)` frees every node and buffer and sets `*saved` to
   `NULL`.
6. Otherwise, `j` starts at zero. The second loop copies characters from
   index `i` toward the beginning of the same buffer. It stops at `'\0'`, then
   writes a new terminator.
7. `dealloc(saved, last)` frees every node before `last` but stops when the
   head reaches `last`. The shortened `last` node becomes the new list head.

The code searches for the newline in the last node because of the list
invariant created by the other functions: `creat_list()` reads only while no
saved node contains a newline, and `polish_list()` leaves at most the final
node for the next call. Therefore, a newline found after new reads is in the
newest node. If EOF arrives with no newline, the final node has no suffix and
the whole list is freed.

The suffix is shifted toward lower indexes. The source index starts after the
destination index, so each byte is read before that earlier position is
overwritten. This is why the copy can be done in place without another
allocation.

`polish_list()` calls `last_node()` and `dealloc()`. It does not allocate
memory.

### `append(t_list **saved, char *buffer)` — `get_next_line.c`

**Purpose:** Put one freshly read buffer at the end of the linked list.

**Parameters:**

* `saved` is the address of the head pointer, so the first node can be installed
  when the list is empty.
* `buffer` is a heap buffer already containing read bytes and a `'\0'`.

**Return:** `0` on success; `-1` if allocating a node fails.

**Variables:**

* `last` is the current final node, or `NULL` if the list is empty.
* `new_node` is the newly allocated node.

**Execution and memory:**

1. `last_node(*saved)` locates the current end.
2. `malloc(sizeof(t_list))` allocates a node.
3. If that allocation fails, `free(buffer)` releases the buffer passed in, and
   `-1` is returned. The caller treats this as an error.
4. If there was no old node, `*saved` is changed to point to `new_node`.
   Otherwise, `last->next` is changed to point to it.
5. `new_node->str_buf` takes ownership of `buffer`.
6. `new_node->next` is set to `NULL`, marking the new end.
7. The function returns `0`.

`append()` calls `last_node()`. It does not copy the characters; it transfers
the buffer pointer into the node.

### `creat_list(t_list **saved, int fd)` — `get_next_line.c`

**Purpose:** Read and append chunks until a newline is already in the list,
EOF occurs, or an error occurs. The name is spelled `creat_list` in the
source.

**Parameters:** `saved` is the address of the list head; `fd` is the descriptor
to read from.

**Return:** `1` when a newline is present, `0` when EOF is reached, and `-1`
when allocation or reading fails. `get_next_line()` checks for the error
value; EOF is handled by checking whether the list contains data.

**Variables:**

* `buffer` points to the buffer allocated for one read.
* `byte_read` stores the number of bytes returned by `read()`.

**Each loop iteration:**

1. `found_new_line(*saved)` scans existing nodes. If it finds a newline, the
   loop ends without another read.
2. `malloc(BUFFER_SIZE + 1)` allocates room for the requested bytes plus a
   terminator. If it fails, the function returns `-1`.
3. `read(fd, buffer, BUFFER_SIZE)` requests data.
4. If `byte_read <= 0`, the temporary buffer is freed. A negative value returns
   `-1`; zero returns `0` for EOF.
5. For a positive count, `buffer[byte_read] = '\0'` terminates the bytes that
   were actually read.
6. `append(saved, buffer)` adds that buffer to the list. If node allocation
   fails, `append()` frees the buffer and returns `-1`, which is passed back to
   `get_next_line()`.
7. The loop checks for a newline again. It may read more chunks if there is
   none yet.

This function calls `found_new_line()` and `append()`. `append()` calls
`last_node()`.

### `get_line(t_list *saved)` — `get_next_line.c`

**Purpose:** Allocate and fill the line that will be returned to the caller.

**Parameter:** `saved` is a local pointer to the first node. The list itself
is not changed by moving this local pointer.

**Return:** A newly allocated, NUL-terminated line, or `NULL` if there is no
list or allocation fails.

**Variable:** `line` points to the returned string's allocation.

**Execution and memory:**

1. If `saved` is `NULL`, there is nothing to copy, so the function returns
   `NULL`.
2. `len_to_new_line(saved)` counts the bytes to the first newline, including
   that newline, or counts all remaining bytes if no newline exists.
3. `malloc(length + 1)` reserves room for those bytes plus `'\0'`.
4. If allocation fails, the function returns `NULL`. It does not alter or free
   the list, so a later call can retry.
5. `ft_copy(saved, line)` copies through the first newline, or to the end of
   the list if there is no newline.
6. The pointer `line` is returned. The caller now owns it and must call `free()`.

### `get_next_line(int fd)` — `get_next_line.c`

**Purpose:** Coordinate validation, reading, line creation, and preservation
of unread input.

**Parameter:** `fd` is the open file descriptor.

**Return:** A heap-allocated line, or `NULL` for invalid input, EOF with no
remaining bytes, or an error.

**Variables:**

* `saved` is a static pointer, shared between calls to this mandatory
  implementation.
* `line` holds the newly allocated line returned to the caller.
* `c` is a local byte whose address is passed to the zero-byte descriptor
  check. Its value is not read or used.

**Execution:**

1. A negative `fd` or a nonpositive `BUFFER_SIZE` returns `NULL`.
2. `read(fd, &c, 0)` checks for an error without consuming input. A negative
   result returns `NULL`.
3. `creat_list(&saved, fd)` fills the list as needed. If it reports an error,
   `dealloc(&saved, NULL)` frees all saved nodes and buffers, then the function
   returns `NULL`.
4. If `saved` is still `NULL`, there is no line to return, so it returns
   `NULL`.
5. `get_line(saved)` allocates and fills the next result. If it fails, the
   function returns `NULL` and keeps the saved list unchanged.
6. `polish_list(&saved)` removes the returned part and preserves unread
   characters.
7. The allocated `line` is returned to the caller.

The static pointer is not reset when a call fails the initial fd or
`BUFFER_SIZE` checks. That behavior is discussed under issues below.

### `last_node(t_list *list)` — `get_next_line_utils.c`

**Purpose:** Find the final node.

**Parameter:** `list` is the node at which to start.

**Return:** `NULL` if the input is `NULL`; otherwise, a pointer to the node
whose `next` field is `NULL`.

**Variable:** `list` is also the traversal pointer. Each loop iteration
reassigns this local copy to its `next` node. It does not change the caller's
head pointer.

The `if` prevents dereferencing a null pointer. The `while (list->next)` loop
stops on the last node. The function allocates and frees nothing.

### `dealloc(t_list **list, t_list *stop)` — `get_next_line_utils.c`

**Purpose:** Free nodes from the head up to a chosen stopping node.

**Parameters:**

* `list` is the address of the head pointer, allowing the function to advance
  the caller's head as nodes are removed.
* `stop` is the first node that must be kept. If `stop` is `NULL`, all nodes
  are freed.

**Return:** No return value.

**Variable:** `tmp` saves the next node before the current node is freed.

**Each loop iteration:**

1. The loop continues while the head exists and is not `stop`.
2. `tmp` is set to the current node's `next`.
3. The current node's `str_buf` allocation is freed.
4. The current node structure is freed.
5. `*list` advances to `tmp`.

Saving `next` before freeing the node matters: after `free(*list)`, reading
`(*list)->next` would access freed memory. If the loop stops at `stop`,
`*list` points to that kept node.

### `found_new_line(t_list *saved)` — `get_next_line_utils.c`

**Purpose:** Tell the reader whether any buffered chunk contains `'\n'`.

**Parameter:** `saved` is the head node to scan.

**Return:** `1` on the first newline; `0` if no node contains one.

**Variable:** `i` indexes characters in the current node's string.

The outer loop visits nodes. The inner loop visits characters until the NUL
terminator. A matching newline returns immediately; otherwise, the outer loop
advances to the next node. It neither allocates nor modifies the list.

### `len_to_new_line(t_list *saved)` — `get_next_line_utils.c`

**Purpose:** Calculate how many characters `get_line()` must allocate and copy.

**Parameter:** `saved` is the list head.

**Return:** The number of bytes through and including the first newline. If
there is no newline, it returns the number of bytes in all nodes.

**Variables:**

* `i` indexes a character in the current node.
* `len` counts characters across all visited nodes.

For each character, `len` increases. The condition checks the current
character and then advances `i`. If that character is `'\n'`, the current
count is returned immediately. If all nodes end first, the total is returned.
The extra byte for `'\0'` is added by `get_line()`, not by this helper.

### `ft_copy(t_list *saved, char *line)` — `get_next_line_utils.c`

**Purpose:** Copy exactly one line into the already allocated destination.

**Parameters:** `saved` is the source list; `line` is the destination buffer.

**Return:** No return value. The function writes `'\0'` to finish the string.

**Variables:**

* `i` indexes the current source buffer.
* `j` indexes the destination line.

The outer loop visits nodes. The inner loop copies one source character to
`line[j]`, then increments `j`. If the source character was a newline, it
writes a terminator after the copied newline and returns. If no newline exists,
it reaches the end of every node and terminates the destination after the last
byte. Its destination is large enough because `get_line()` used
`len_to_new_line()`.

## 4. Complete execution walkthrough

Input bytes:

```text
Hello\nWorld\n42
```

Here `\n` represents one newline byte. The input has 14 bytes and no newline
after `42`. Assume a regular file returns the available requested bytes in each
read: 5, 5, and 4 bytes.

The diagrams use symbolic addresses such as `Node A` and `Buffer A`; they are
not literal addresses.

### Step 1: First call starts

Before the first call, static storage has initialized `saved` to `NULL`.

```text
saved -> NULL
```

`get_next_line(fd)` checks `fd` and `BUFFER_SIZE`. It then calls
`read(fd, &c, 0)`. The descriptor is valid, so this check returns zero and
consumes no input.

`creat_list(&saved, fd)` calls `found_new_line(NULL)`, which returns `0`.
It allocates a 6-byte buffer and `read()` returns the first five input bytes:

```text
Buffer A, 6 bytes:  H  e  l  l  o  \0
```

The `'\0'` is written at index 5. `append()` allocates Node A and links its
`str_buf` to Buffer A:

```text
saved
  |
  v
+-------------------+        +----------------------+
| Node A            |        | Buffer A (6 bytes)   |
| str_buf ----------|------->| H e l l o \0         |
| next = NULL       |        +----------------------+
+-------------------+
```

The next `found_new_line()` scans `Hello` and returns `0`. No newline has been
read yet, so `creat_list()` continues.

### Step 2: The second read finds a newline

`creat_list()` allocates Buffer B. The next `read()` returns
`\nWorl` (five bytes), followed by a NUL in the sixth slot. `append()` creates
Node B and links Node A to it:

```text
saved
  |
  v
+-------------------+       +-------------------+       +----------------------+
| Node A            |       | Node B            |       | Buffer B (6 bytes)   |
| str_buf ----------|------>| str_buf ----------|------>| \n W o r l \0        |
| next -------------|--+    | next = NULL       |       +----------------------+
+-------------------+  |    +-------------------+
        |              |
        v              +----> Buffer B
   Buffer A: "Hello\0"
```

`found_new_line()` scans Node A and finds no newline. It then scans Node B.
At `str_buf[0]`, it sees `'\n'` and returns `1`. The loop in `creat_list()`
stops. No third read occurs during this first call.

### Step 3: The first line is allocated and copied

`get_line(saved)` calls `len_to_new_line(saved)`:

* Node A contributes 5 bytes: `Hello`.
* Node B contributes 1 byte: `\n`.
* The result is 6.

`get_line()` allocates 7 bytes: six line bytes plus the terminator.
`ft_copy()` copies `Hello`, then the newline, then writes `'\0'`:

```text
line allocation (7 bytes): H e l l o \n \0
returned C string:         "Hello\n"
```

This line allocation is separate from both node buffers. `saved` still points
to the list while copying; `ft_copy()` does not remove any nodes.

### Step 4: The first cleanup preserves `Worl`

`polish_list(&saved)` finds Node B as `last`. It scans to the newline at index
0, increments `i` to index 1, and finds unread bytes after it.

The loop copies those bytes toward the start of Node B's existing buffer:

```text
Before: \n W o r l \0
After:  W o r l \0
```

`dealloc(&saved, Node B)` frees Node A's Buffer A and Node A structure. It
stops at Node B, so Node B and its buffer stay allocated. The head pointer is
now advanced to Node B:

```text
saved
  |
  v
+-------------------+        +----------------------+
| Node B            |        | Buffer B (same addr) |
| str_buf ----------|------->| W o r l \0           |
| next = NULL       |        +----------------------+
+-------------------+
```

The caller receives `"Hello\n"` and, as `main()` does, should print and free
that returned allocation. The list's buffer is not the returned string.

### Step 5: The second call reuses saved data and reads again

At the second call, the static `saved` still points to Node B containing
`Worl`. `read(fd, &c, 0)` again consumes nothing.

`creat_list()` checks for a newline. Node B has none, so it allocates Buffer C
and reads the next available four bytes: `d\n42`. It writes a terminator at
index 4 and appends Node C:

```text
saved
  |
  v
+-------------------+       +-------------------+       +----------------------+
| Node B            |       | Node C            |       | Buffer C (6 bytes)   |
| str_buf ----------|------>| str_buf ----------|------>| d \n 4 2 \0          |
| next -------------|--+    | next = NULL       |       +----------------------+
+-------------------+  |    +-------------------+
        |              |
        v              +----> Buffer C
   Buffer B: "Worl\0"
```

`found_new_line()` returns `1` when it reaches the newline at index 1 in
Buffer C. `creat_list()` stops without reading `42` separately; those bytes
are already in the same chunk after the newline.

`len_to_new_line()` counts four bytes from Node B (`Worl`), then `d` and `\n`
from Node C. It returns 6. `get_line()` allocates 7 bytes, and `ft_copy()`
returns:

```text
line allocation: W o r l d \n \0
returned string: "World\n"
```

### Step 6: The second cleanup preserves `42`

`polish_list()` scans Node C. The newline is at index 1, so it starts copying
at index 2. It shifts `42` to the front of Buffer C:

```text
Before: d \n 4 2 \0
After:  4 2 \0
```

`dealloc(&saved, Node C)` frees Node B and Buffer B, then leaves Node C as the
head:

```text
saved
  |
  v
+-------------------+        +----------------------+
| Node C            |        | Buffer C (same addr) |
| str_buf ----------|------->| 4 2 \0               |
| next = NULL       |        +----------------------+
+-------------------+
```

The returned allocation contains `"World\n"`; Node C still contains the
unread `"42"`.

### Step 7: The third call reaches EOF and returns the final partial line

At the third call, `saved` points to Node C with `42`, which has no newline.
`creat_list()` checks the list, finds no newline, allocates a temporary buffer,
and calls `read()`. It returns `0` because the input has ended. The temporary
buffer is freed. The saved Node C is not discarded by `creat_list()`.

`get_line()` counts the two saved characters, allocates three bytes, and
`ft_copy()` returns `"42"`:

```text
line allocation: 4 2 \0
returned string: "42"
```

`polish_list()` scans to the end of Node C and finds no suffix after a
newline. It calls `dealloc(&saved, NULL)`, freeing Buffer C and Node C:

```text
saved -> NULL
```

The caller owns the separate `"42"` allocation and must free it.

### Step 8: A later call reports completion

On the fourth call, `saved` is `NULL`. `creat_list()` attempts another read,
gets `0`, frees its temporary buffer, and returns. Since `saved` is still
`NULL`, `get_next_line()` returns `NULL`.

### Read and node summary for the example

| Call | Data read in that call | Line returned | List kept afterward |
|---|---|---|---|
| 1 | `Hello`, then `\nWorl` | `Hello\n` | `Worl` |
| 2 | `d\n42` | `World\n` | `42` |
| 3 | EOF (`read()` returns 0) | `42` | Empty |
| 4 | EOF (`read()` returns 0) | `NULL` | Empty |

## 5. Pointer and pointer-to-pointer visualization

### `t_list *saved`

A single pointer holds one node address:

```text
local or static pointer slot
saved --------------------------> Node A
```

In `get_line(t_list *saved)`, the function receives a copy of the pointer
value. Moving its local `saved` to `saved->next` traverses the list but does
not change the caller's head pointer.

### `t_list **saved`

A pointer-to-pointer holds the address of a pointer slot:

```text
get_next_line's static slot
        +----------------+
        | saved = Node A |<----- saved parameter (t_list **)
        +----------------+          |
                                    | dereference once
                                    v
                                  Node A
```

When `append()` receives `&saved`, it can assign through the parameter:

```c
*saved = new_node;
```

That updates the original head slot when the list was empty. Likewise,
`dealloc()` advances `*list` as it frees nodes. This is why a pointer-to-pointer
is used when a helper may need to change the caller's head.

### `t_list *last` and `t_list *new_node`

`last` is a temporary pointer to the final existing node. In `append()`,
`new_node` points to a fresh `malloc()` allocation:

```text
last --------------------------> old final node
new_node ----------------------> newly malloc'd node

old final node's next = new_node
new_node's next = NULL
```

`last_node()` only returns a node address; it does not allocate, free, or
change the list. `polish_list()` uses `last` to retain the final node while
`dealloc()` frees nodes before it.

## 6. Error and edge-case behavior in the actual code

| Situation | Actual behavior |
|---|---|
| `fd < 0` | `get_next_line()` returns `NULL` before reading. Existing static data is left untouched. |
| `BUFFER_SIZE <= 0` | Returns `NULL` before allocating or reading. |
| Invalid nonnegative fd | The zero-byte `read()` usually returns `-1`; the function returns `NULL` before cleaning any existing saved list. |
| Empty file | `creat_list()` allocates a temporary read buffer, `read()` returns 0, the buffer is freed, and the empty list causes `NULL` to be returned. |
| Read reaches EOF with saved bytes and no newline | The EOF buffer is freed; `get_line()` returns all saved bytes; `polish_list()` frees the list. |
| File ends immediately after a newline | The newline is returned with its line. Any later call reads EOF and returns `NULL`. |
| File contains only `\n` | Returns a two-byte allocation containing newline and NUL; cleanup empties the list. |
| `BUFFER_SIZE == 1` | Reads one byte per data read. Each byte is initially stored in its own node until a newline is found. The algorithm still handles it, but makes many allocations. |
| Read returns `-1` inside `creat_list()` | The temporary buffer is freed; `get_next_line()` frees the saved list and returns `NULL`. |
| Buffer allocation fails in `creat_list()` | It returns an error; `get_next_line()` frees the saved list and returns `NULL`. |
| Node allocation fails in `append()` | `append()` frees the buffer it was given; `get_next_line()` then frees previous saved nodes and returns `NULL`. |
| Line allocation fails in `get_line()` | Returns `NULL` without clearing `saved`. Buffered bytes remain available for a later retry. |

`main()` treats every `NULL` from `get_next_line()` as the end of its loop. It
does not distinguish EOF from a read or allocation error.

### The bonus fd limit

The bonus code declares `saved[1024]` but checks only `fd < 0`. It does not
check `fd >= 1024` before using `saved[fd]`. A valid descriptor with a numeric
value of 1024 or greater would index outside the array. This is a real
out-of-bounds access in the current bonus implementation.

The mandatory implementation has a different limitation: it has only one
static list, not one list per fd. Alternating calls for two open descriptors can
mix their buffered data. That is the distinction the bonus array is intended
to address.

## 7. Memory management and ownership

### Allocations in this code

| Allocation | Created in | Owner after success | Normal release |
|---|---|---|---|
| `BUFFER_SIZE + 1` bytes | `creat_list()` | Passed to `append()`, then owned by its node | `dealloc()` frees `node->str_buf` |
| `sizeof(t_list)` bytes | `append()` | The linked list | `dealloc()` frees the node |
| `length + 1` bytes for a line | `get_line()` | Caller of `get_next_line()` | Caller calls `free(line)`; `main()` does this |

The bonus implementation has the same allocation pattern.

### Normal cleanup

Before cleanup, a list might look like this:

```text
saved
  |
  v
[Node A] -> [Node B] -> [Node C] -> NULL
   |           |           |
 Buffer A    Buffer B    Buffer C
```

If Node C contains the remaining suffix, `dealloc(&saved, Node C)` performs:

```text
1. Save Node A's next pointer.
2. free(Buffer A)
3. free(Node A)
4. Advance saved to Node B.
5. Repeat for Node B.
6. Stop when saved == Node C.
```

Afterward:

```text
saved -> [Node C] -> NULL
            |
         Buffer C (suffix moved to its beginning)
```

If there is no suffix, `dealloc(&saved, NULL)` frees every buffer and node and
leaves `saved == NULL`.

### Possible retained allocations and other issues

These are observations about the current code, separate from the intended
normal flow:

1. **Early descriptor or size rejection leaves saved memory in place.** The
   negative-fd, nonpositive-size, and zero-byte-read-error checks return before
   calling `dealloc()`. In the mandatory version, this leaves its one static
   list intact. In the bonus version, the list at that fd index remains intact.
2. **A line-allocation failure also keeps the list.** This is intentional in
   the code so another call could retry, but a caller such as `main()` treats
   `NULL` as finished and stops. In that usage, the static list remains
   allocated until process termination.
3. **Bonus fd indexing has no upper-bound check.** `saved[fd]` can access
   outside the 1024-pointer array when `fd >= 1024`.
4. **Mandatory calls are not isolated by fd.** Its single static `saved`
   pointer cannot preserve independent leftovers for interleaved descriptors.
5. **Stopping before consuming the stream retains saved data.** There is no
   public cleanup function for a partially used descriptor. If a caller stops
   requesting lines while the static list still contains data, those nodes and
   buffers remain allocated. In the bonus version, this can happen separately
   for each fd index.
6. **The caller must free each returned line.** If the caller does not free a
   returned allocation, that line allocation is leaked independently of the
   linked-list cleanup.

The usual successful path does not lose the suffix: `polish_list()` shifts it
to the start of the final buffer, frees only earlier nodes, and retains the
final node. The line returned to the caller is a different allocation.

## 8. Bonus implementation: every function and how it differs

The bonus files duplicate the mandatory algorithm. The functions have the
same names, local variables, conditions, and list operations, with the bonus
header and per-fd saved pointer used instead.

### `polish_list(t_list **saved)` — `get_next_line_bonus.c`

**Purpose and return:** Same as mandatory `polish_list()`: it removes the
returned portion and keeps the unread suffix; it returns no value.

**Parameter and variables:** `saved` points to the head slot for one fd,
specifically `&saved[fd]`. `last` points to that list's final node. `i` scans
to and past the newline. `j` indexes the shifted suffix at the start of the
same buffer.

**Conditions and loops:** It first returns if the pointer or list is empty.
It calls `last_node()`, scans `last->str_buf` for `'\n'`, and advances past it
if found. If the next character is the terminator, `dealloc(saved, NULL)`
frees that fd's complete list. Otherwise, a loop copies the suffix to the
front and appends a terminator. Finally, `dealloc(saved, last)` frees nodes
before the retained final node. Its memory behavior is identical to the
mandatory version, but it changes only the current fd's head.

### `append(t_list **saved, char *buffer)` — `get_next_line_bonus.c`

**Purpose and parameters:** Same as mandatory `append()`: attach `buffer` to
the list whose head slot is `&saved[fd]`.

**Variables and return:** `last` points to the last node, and `new_node` is
the structure allocated for this buffer. It returns `0` on success and `-1`
on node-allocation failure.

**Conditions and memory:** It gets `last` using `last_node()`, then allocates
`sizeof(t_list)`. On failure it frees `buffer` and returns `-1`. Otherwise, it
updates the selected head if the list was empty, or sets `last->next`, stores
`buffer` in `new_node->str_buf`, and sets `new_node->next` to `NULL`. It does
not copy the buffer bytes.

### `creat_list(t_list **saved, int fd)` — `get_next_line_bonus.c`

**Purpose and parameters:** Read into the selected fd's list until there is a
newline or EOF. `saved` points to that fd's head slot; `fd` is passed to
`read()`.

**Variables and return:** `buffer` points to a new read allocation and
`byte_read` stores `read()`'s result. The function returns `1` after finding a
newline, `0` at EOF, and `-1` for allocation or read errors.

**Loop and memory:** While `found_new_line(*saved)` is false, it allocates
`BUFFER_SIZE + 1` bytes and reads up to `BUFFER_SIZE`. If allocation fails it
returns `-1`. If `read()` returns zero or a negative value, it frees the
temporary buffer and returns `0` or `-1` respectively. For positive reads, it
adds a NUL and passes ownership of the buffer to `append()`. An append error
is propagated as `-1`. The loop repeats until a newline is found.

### `get_line(t_list *saved)` — `get_next_line_bonus.c`

**Purpose and parameter:** Make a separate returned line from the selected
fd's saved list. The `saved` parameter points to that list.

**Variable and return:** `line` points to a `malloc()` allocation. If the list
is `NULL` or allocation fails, it returns `NULL`; otherwise, it returns the
line pointer.

**Conditions and calls:** It returns early for a null list. It calls
`len_to_new_line()` to get the required character count, allocates that count
plus one, checks allocation, and calls `ft_copy()`. It does not change or free
the list. The caller owns the returned allocation.

### `get_next_line(int fd)` — `get_next_line_bonus.c`

**Purpose and parameter:** Return one line for descriptor `fd`, keeping that
descriptor's unread data separate from other descriptors.

**Variables:** `saved` is a static array of 1024 head pointers; `line` holds
the returned allocation; `c` is the unused destination of the zero-byte
validation read.

**Conditions and execution:** It returns `NULL` for a negative fd or
nonpositive `BUFFER_SIZE`. It calls `read(fd, &c, 0)` and returns `NULL` if
that reports an error. It then uses `creat_list(&saved[fd], fd)`. On a
reported error, it frees that list with `dealloc(&saved[fd], NULL)` and
returns `NULL`. If the list is empty, it returns `NULL`. Otherwise it calls
`get_line(saved[fd])`; if that allocation fails, it returns `NULL` and keeps
the list. On success it calls `polish_list(&saved[fd])` and returns `line`.

The array declaration is the key difference:

```c
static t_list *saved[1024];
```

Each array element has static storage and starts as `NULL`. The function
does not check `fd >= 1024` before using `saved[fd]`, which is the bonus
out-of-bounds issue described earlier.

### `last_node(t_list *list)` — `get_next_line_utils_bonus.c`

**Purpose, parameter, and return:** Find the final node, starting at `list`.
Return `NULL` for a null input; otherwise return the node with `next == NULL`.

**Variable and loop:** `list` itself is the local traversal pointer. An `if`
checks for null before dereferencing it. A `while (list->next)` loop advances
it to the final node. Moving this local pointer does not change the fd's head.
No memory is allocated or freed.

### `dealloc(t_list **list, t_list *stop)` — `get_next_line_utils_bonus.c`

**Purpose and parameters:** Free nodes in the selected list until `stop`;
`list` is the address of that fd's head slot. A null `stop` means free all.

**Variable, condition, and loop:** `tmp` stores the next node. The function
returns if the pointer-to-pointer itself is null. Its loop continues while
the head exists and is not `stop`: save `next`, free the current buffer, free
the node, then advance `*list` to `tmp`. If `stop` is encountered, that node
remains allocated and becomes the head.

### `found_new_line(t_list *saved)` — `get_next_line_utils_bonus.c`

**Purpose and parameter:** Search the current fd's list for a newline.
`saved` begins at that list's head.

**Variable, conditions, and loops:** `i` starts at zero for each node. The
outer `while (saved)` visits nodes; the inner loop visits characters until
NUL. An `if` returns `1` at the first newline. If no character matches, the
outer loop advances to `saved->next`. Reaching the end returns `0`. It changes
no memory.

### `len_to_new_line(t_list *saved)` — `get_next_line_utils_bonus.c`

**Purpose and parameter:** Count bytes to copy from the current fd's list.
`saved` is the head.

**Variables, loops, and condition:** `len` starts at zero and counts bytes;
`i` indexes characters in the current node. The outer loop visits nodes. The
inner loop increments `len` once per character and tests that character for
newline while advancing `i`. It returns immediately after counting a newline,
so newline is included. If there is no newline, it returns the total across
all nodes. It allocates and changes nothing.

### `ft_copy(t_list *saved, char *line)` — `get_next_line_utils_bonus.c`

**Purpose and parameters:** Copy one line from the current fd's list `saved`
into the preallocated destination `line`.

**Variables, loops, and conditions:** `j` starts at zero and tracks the
destination; `i` is reset to zero for each source node. The outer loop visits
nodes and the inner loop copies one character at a time. After copying a
newline, it writes NUL and returns. If no newline exists, it visits every
character and writes NUL after the final byte. It allocates and frees nothing.

### Headers and the test driver

`get_next_line_bonus.h` mirrors `get_next_line.h`: it includes the declarations
needed for `read`, allocation, and file-opening constants; defines `t_list`;
uses a default `BUFFER_SIZE` of 5; and declares the bonus function and helper
prototypes.

`main()` in `main.c` is the project's test function:

* `fd` receives the result of `open("test.txt", O_RDONLY)`.
* If `fd < 0`, it returns status 1.
* `line` receives each `get_next_line(fd)` result.
* The loop breaks on `NULL`; otherwise it prints the line and frees its
  allocation.
* After the loop it calls `close(fd)` and returns 0.

The driver includes the mandatory header and calls the mandatory symbol. The
bonus implementation should be tested as a separate build using the bonus
source/header pair, rather than linking both implementations together.

## 9. Function call flow

### Mandatory call graph

```text
main()
  +-- open("test.txt")
  +-- get_next_line(fd)
  |     +-- read(fd, &c, 0)                 [validation; reads no bytes]
  |     +-- creat_list(&saved, fd)
  |     |     +-- found_new_line(saved)
  |     |     +-- malloc(BUFFER_SIZE + 1)
  |     |     +-- read(fd, buffer, BUFFER_SIZE)
  |     |     +-- append(&saved, buffer)
  |     |           +-- last_node(saved)
  |     |           +-- malloc(sizeof(t_list))
  |     +-- get_line(saved)
  |     |     +-- len_to_new_line(saved)
  |     |     +-- malloc(length + 1)
  |     |     +-- ft_copy(saved, line)
  |     +-- polish_list(&saved)
  |           +-- last_node(saved)
  |           +-- dealloc(&saved, last) or dealloc(&saved, NULL)
  +-- printf("%s", line)
  +-- free(line)
  +-- close(fd)
```

On an error returned by `creat_list()`, `get_next_line()` calls
`dealloc(&saved, NULL)` instead of making a line.

### Bonus call graph difference

The bonus graph is the same, but every list operation receives the address
of the fd-specific head:

```text
get_next_line(fd)
  +-- creat_list(&saved[fd], fd)
  +-- get_line(saved[fd])
  +-- polish_list(&saved[fd])
```

## 10. Final summary

One successful `get_next_line()` call has this lifecycle:

1. Validate the fd and buffer size.
2. Use a zero-byte `read()` as an early fd check.
3. Read chunks into separately allocated buffers until the saved list contains
   a newline or the fd reaches EOF.
4. Attach each successful buffer to a newly allocated linked-list node.
5. Count and allocate the next line.
6. Copy the line, including `\n` if present.
7. Shift any unread suffix to the beginning of the last node's buffer.
8. Free nodes and buffers that no longer contain needed data.
9. Return the line allocation to the caller, who must free it.

In the mandatory version, the static `saved` pointer is the persistent owner
of the current list. It is `NULL` initially, points to buffered data between
calls, and returns to `NULL` when no suffix remains. Every node owns one read
buffer; `polish_list()` keeps only the last node when it contains a suffix.

The linked list preserves unread content because `read()` may fetch bytes
beyond the line currently being returned. Those extra bytes are not thrown
away: `polish_list()` moves them to the start of the final buffer and the next
call begins with that saved data before asking `read()` for more.

Before attempting the bonus, make sure you understand:

* Why a line allocation and a saved read buffer are different allocations.
* Why a read can include bytes after the first newline.
* Why `polish_list()` must preserve those bytes.
* Why the mandatory single static list cannot keep two fds independent.
* How the bonus `saved[fd]` array separates them, and why every array index
  must be checked against its bounds.

The bonus code is already present in this project. The next learning step is to
understand its per-fd state and its missing upper-bound validation, not to
assume that it is a separate architecture.
