*This project has been created as part of the 42 curriculum by klenesle.*

# get_next_line

## Description

`get_next_line` is a C function that returns one line at a time from a file descriptor:

```c
char	*get_next_line(int fd);
```

Each call returns the next line from `fd`, including its terminating `\n` (except when the last line of the file has none). It returns `NULL` when there is nothing left to read or when an error occurs.

The goal of the project is to understand **static variables**, **file descriptors** and **dynamic memory management** in C. The function must work with any `BUFFER_SIZE`, from 1 byte to several megabytes, without leaking memory, and it must read only what it needs.

### Bonus

The bonus part is implemented:

- **Only one static variable** is used.
- **Several file descriptors can be read at the same time.** You can alternate calls between `fd 3`, `fd 4` and `fd 5`, and each one keeps its own reading position.

### Files

| File | Content |
|------|---------|
| `get_next_line.c` / `get_next_line_bonus.c` | Main logic: `get_next_line`, reading loop, line extraction |
| `get_next_line_utils.c` / `get_next_line_utils_bonus.c` | Helpers: `ft_strlen`, `ft_strchr`, `ft_strjoin`, `ft_substr` |
| `get_next_line.h` / `get_next_line_bonus.h` | Prototypes, includes and default `BUFFER_SIZE` (42) |

## Instructions

### Compilation

The function is meant to be compiled together with your own program. `BUFFER_SIZE` can be set at compile time. If it is not set, the default value is 42.

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c main.c
```

Bonus version:

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line_bonus.c get_next_line_utils_bonus.c main.c
```

### Usage example

```c
#include <fcntl.h>
#include <stdio.h>
#include "get_next_line.h"

int	main(void)
{
	int		fd;
	char	*line;

	fd = open("file.txt", O_RDONLY);
	if (fd < 0)
		return (1);
	line = get_next_line(fd);
	while (line != NULL)
	{
		printf("%s", line);
		free(line);
		line = get_next_line(fd);
	}
	close(fd);
	return (0);
}
```

Each returned line is allocated with `malloc` and must be freed by the caller.

### Testing

```bash
# Memory leaks
valgrind --leak-check=full ./a.out

# Norm
norminette get_next_line*.c get_next_line*.h

# Full test suite (mandatory + bonus, several BUFFER_SIZE values)
paco
```

#### gnl_tester.c

[gnl_tester.c](https://gist.github.com/cezelot/48e027335e752d246efb0f44fb14a2b5) prints each returned line with its line number.

- With **one file**, it reads the file line by line.
- With **two files**, it alternates between them and shows their lines side by side. This tests the bonus (several file descriptors at the same time).

```bash
# Mandatory
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c gnl_tester.c -o gnl_tester
./gnl_tester file.txt

# Bonus
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line_bonus.c get_next_line_utils_bonus.c gnl_tester.c -o gnl_tester
./gnl_tester file1.txt file2.txt
```

## Algorithm

### Overview

The function relies on a **stash**: a string that keeps the bytes that were read from the file but not returned yet. It is stored in a static variable so that it survives between two calls.

Each call follows these steps:

1. **Check the input.** If `fd` is negative or greater than 1024, or if `BUFFER_SIZE <= 0`, return `NULL`.
2. **Look for a `\n` in the stash.** If the stash already contains a full line (left over from the previous call), skip reading.
3. **Read until a `\n` appears.** While the stash has no newline, read `BUFFER_SIZE` bytes into a temporary buffer, add a `\0`, and join it to the stash.
4. **Extract the line.**
   - If a `\n` was found, everything after it is copied into a new string (the new stash). The current stash is cut right after the `\n` and returned as the line.
   - If `read` returns `0` (end of file), the remaining stash is returned as the last line. If the stash is empty, the function frees it and returns `NULL`.
   - If `read` returns `-1` (error), the stash is freed and the function returns `NULL`.

```
stash: "Hello\nWor"   ──►  line: "Hello\n"   stash: "Wor"
read:  "ld\n42"       ──►  stash: "World\n42"
                      ──►  line: "World\n"   stash: "42"
read:  (EOF)          ──►  line: "42"        stash: NULL
next call             ──►  NULL
```

### Why this algorithm

**Read only what is needed.** The function stops reading as soon as a `\n` is in the stash. It never reads the whole file at once, so it works on huge files, on `stdin` and on pipes.

**Keep the leftover in a static variable.** `read` cannot go back in a file (`lseek` is forbidden), so the bytes read after the `\n` must be kept somewhere for the next call. A static variable is the only way to do that without a global variable.

**One stash per file descriptor (bonus).** The static variable is an array of pointers, `static char *stash[1025]`, indexed directly by `fd`:

- Access is immediate (`stash[fd]`), with no search.
- It is a single static variable, as required by the bonus.
- It costs about 8 KB of memory (1025 pointers), whatever the number of open files.
- 1024 is the default limit of open file descriptors per process on Linux (`ulimit -n`).

A linked list of `(fd, stash)` nodes would save some memory but would need a search on every call and more code to manage. With an array, the bonus needs no extra logic: the same code handles one or several files.

**Return the stash itself as the line.** When a newline is found, the leftover is copied into a new string, and the old stash is cut with a `\0` and returned directly. This saves one allocation and one copy per line.

**Clean up on error.** If `read` fails or `ft_strjoin` cannot allocate memory, the stash is freed and the function returns `NULL`. It never returns a partial line in these cases, and no memory is leaked.

### Limits

- With a very small `BUFFER_SIZE` (for example 1) and very long lines, the stash is copied again on every `read`. This is slower, but it stays correct.
- File descriptors greater than 1024 are rejected.

## Resources

### Documentation

- [`read(2)` — Linux manual page](https://man7.org/linux/man-pages/man2/read.2.html)
- [`open(2)` — Linux manual page](https://man7.org/linux/man-pages/man2/open.2.html)
- [`malloc(3)` — Linux manual page](https://man7.org/linux/man-pages/man3/malloc.3.html)
- [Storage duration and static variables — cppreference](https://en.cppreference.com/w/c/language/storage_duration)
- [File descriptor — Wikipedia](https://en.wikipedia.org/wiki/File_descriptor)

### Tools

- [Valgrind Quick Start Guide](https://valgrind.org/docs/manual/quick-start.html)
- [norminette](https://github.com/42School/norminette)
- [francinette](https://github.com/xicodomingues/francinette)
- [gnl_tester.c by cezelot](https://gist.github.com/cezelot/48e027335e752d246efb0f44fb14a2b5)

### Use of AI

AI (Claude) was used as a **reviewer**, not to write the project. The code was written by me, then reviewed with the AI:

- **Norm:** reducing `read_until_newline` to 25 lines or fewer after adding the `malloc` check.
- **Bonus files:** generating the `_bonus` copies (renamed includes and header guard) from my mandatory files.
- **Testing:** running `norminette`, compiling with several `BUFFER_SIZE` values, and checking for leaks with `valgrind`.
- **README:** writing a first draft of this file, which I then reviewed.
