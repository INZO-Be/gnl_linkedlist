# Get Next Line test suite

The Makefile in this directory builds the mandatory and bonus implementations
as separate programs, then runs their respective test suites. It never links
the mandatory and bonus source files into the same executable.

## Run from the tests directory

```sh
cd tests
make
```

Or, from the project root:

```sh
make -C tests
```

## Make targets

| Command | Action |
|---|---|
| `make` or `make all` | Build and run mandatory and bonus tests |
| `make mandatory` | Build and run only mandatory tests |
| `make bonus` | Build and run only bonus tests |
| `make clean` | Remove generated test binaries and object files |
| `make fclean` | Remove all generated build files |
| `make re` | Clean, then rebuild and run both suites |
| `make asan` | Clean, then build and run both suites with AddressSanitizer |
| `make help` | Display the available targets and variables |

`BUFFER_SIZE` defaults to 42. Each value gets a separate build directory, so
changing it rebuilds the appropriate executable without requiring a manual
clean:

```sh
make BUFFER_SIZE=1
make BUFFER_SIZE=10
make BUFFER_SIZE=100
```

The suite also supports optional AddressSanitizer builds:

```sh
make asan
```

The Makefile uses `cc -Wall -Wextra -Werror`. AddressSanitizer availability
depends on the installed macOS compiler/runtime. The suite does not enable a
separate LeakSanitizer flag.

## Test layout

```text
tests/
├── Makefile
├── README.md
├── main_mandatory.c
├── main_bonus.c
├── test_support.c
├── test_support.h
└── test_files/
    ├── empty.txt
    ├── one_char.txt
    ├── simple.txt
    ├── no_newline.txt
    ├── multiple_lines.txt
    ├── only_newlines.txt
    └── long_line.txt
```

Fixtures are verified against expected bytes before being passed to GNL.
Dynamic cases create temporary files for exact and greater-than-`BUFFER_SIZE`
line lengths. Returned strings are compared byte-for-byte, including `\n`.
Each sequence checks that the full expected content was returned and that
subsequent calls return `NULL`.

The mandatory suite covers empty input, one character, newline and no-newline
files, multiple lines, blank lines, a 4096-character line, line lengths
shorter than/equal to/longer than `BUFFER_SIZE`, newline-at-chunk-boundary,
CRLF preservation, full-size final lines without a newline, repeated calls
through EOF, calls after EOF, negative/invalid/closed descriptors, and an
empty descriptor.

The bonus suite alternates between two and three descriptors with different
line contents and lengths. It checks each result from each fd independently,
including an fd reaching EOF while another still has data, and an empty file
interleaved with a nonempty one. It also checks reusing a descriptor number
after its previous contents have been fully consumed. These cases detect mixed
saved state.

## “Read with a size different than BUFFER_SIZE”

I inspected both current GNL implementations. Each data read is:

```c
read(fd, buffer, BUFFER_SIZE)
```

Neither current implementation has a call like `read(fd, &c, 0)`. Thus, the
code currently requests exactly `BUFFER_SIZE` bytes in every GNL `read()`
call. A zero-byte validation read, if present, would use a count different
from `BUFFER_SIZE` but would not consume file data; however, it is not present
in these source files.

The test named `requested read size is BUFFER_SIZE` checks line correctness
when input crosses read boundaries. It does not instrument the system call
arguments; those were verified by inspecting the source. POSIX `read()` may
return fewer bytes than requested, so a correct caller must use the actual
return value rather than expect every read to fill the whole buffer.

The bonus implementation declares `saved[1024]` but does not check `fd >=
1024`. This suite avoids out-of-range positive descriptors, which could cause
an out-of-bounds access in the existing implementation. Tested descriptors
are valid and small, closed small descriptors, or `-1`.

## Results

Each test prints `PASS: ...` or `FAIL: ...` with a reason. The executable
returns a nonzero status if any test fails, so `make` also fails. A compilation
failure is reported separately by Make. The `all` target attempts both suites
even if the first suite fails, then returns failure if either suite failed.
When stdout is a terminal, suite headings and PASS/FAIL results use colors.
Set `NO_COLOR=1` to disable ANSI colors.

This distinction matters: a failing assertion is a behavior failure observed
in the existing GNL implementation; a compile failure is a build/toolchain
failure. The tests do not automatically change or repair project source files.
