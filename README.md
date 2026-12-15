# CT30A3370 — Project 1: reverse

A C program that reverses the order of input lines. It supports standard input, an input file, and separate input/output files.

## Build and run

Requires a POSIX environment (tested on macOS), a C compiler, and Python 3 for the local test suite.

```sh
make
./reverse
./reverse example-input.txt
./reverse example-input.txt output.txt
make test
```

When reading from a terminal, finish input with Ctrl+D on an empty line. The program prints the result after reaching end-of-file.

Build without make:

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic reverse.c -o reverse
```

## Implementation

`getline` reads dynamically sized lines. A singly linked list stores each new line at the front, so traversing the list gives reversed order. Each node owns its line buffer. Both the buffers and nodes are freed on success and on error. Memory usage grows with the entire input; there is no hard-coded input size limit, but available memory is finite.

The input/output identity check compares device and inode numbers to catch symbolic links and hard links as well as matching paths. It runs before opening the output file for writing. This educational program does not defend against another process replacing a path between the identity check and opening the file.

Original line bytes are preserved. No missing final newline is inserted: input `one\ntwo` produces `twoone\n`. The assignment does not explicitly settle this edge case.

## Validation

- Compiles with `-std=c11 -Wall -Wextra -Werror -pedantic` on macOS.
- 19 local tests passed. Tests check standard streams, file I/O, empty input, long lines, many lines, UTF-8, errors and same-file links.
- A separate test build simulated failure of the list-node `malloc`; the expected error and exit code were observed. Allocation failure inside `getline` was not injected.
- Original OSTEP tests: 3/7 passed; the other four expected error-message wording that differs from the Moodle specification.
- A separate copy with only the four expected error strings adapted to Moodle passed 7/7. The original tests were not claimed to pass unchanged.
- A sanitizer build compiled, but its execution did not complete in this environment and was stopped. No successful sanitizer validation is claimed.
- Linux execution, hidden course tests and a grade have not been verified.

The local tests are not official course tests. Recorded runs and logs are included in the local report package, not in this source-only repository.

## Sources

- [LUT Moodle assignment](https://moodle.lut.fi/mod/page/view.php?id=2132240)
- [Original OSTEP assignment and tests](https://github.com/remzi-arpacidusseau/ostep-projects/tree/master/initial-reverse)

The source repository supplied the assignment and tests, not solution code.

This repository contains Project 1 only. Moodle requires all selected mini-projects to be reported together in one PDF; this is not a complete three-project submission.
