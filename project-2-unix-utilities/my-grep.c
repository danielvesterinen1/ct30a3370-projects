#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

/* Osajonohaku käsittelee myös rivin mahdolliset NUL-tavut. */
static int contains(const char *line, size_t line_length,
                    const char *term, size_t term_length)
{
    if (term_length == 0) {
        return 1;
    }
    while (line_length >= term_length) {

        const char *hit = memchr(line, term[0], line_length - term_length + 1);

        if (hit == NULL) {
            return 0;
        }
        if (memcmp(hit, term, term_length) == 0) {
            return 1;
        }

        line_length -= (size_t)(hit - line) + 1;
        line = hit + 1;
    }
    return 0;
}

static int search(FILE *input, const char *term)
{
    size_t term_length = strlen(term);
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int result = 0;

    while ((length = getline(&line, &capacity, input)) != -1) {
        size_t line_length = (size_t)length;

        /* Osumarivi tulostetaan alkuperäisine rivinvaihtoineen. */
        if (contains(line, line_length, term, term_length) &&
            fwrite(line, 1, line_length, stdout) != line_length) {
            fprintf(stderr, "my-grep: write error: %s\n", strerror(errno));
            free(line);
            return -1;
        }
    }

    if (ferror(input) || !feof(input)) {
        fprintf(stderr, "my-grep: read error: %s\n", strerror(errno));
        result = -1;
    }
    free(line);
    return result;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("my-grep: searchterm [file ...]\n");
        return 1;
    }

    if (argc == 2) {
        if (search(stdin, argv[1]) != 0) {
            return 1;
        }
    }
    for (int i = 2; i < argc; i++) {
        FILE *input = fopen(argv[i], "r");
        int result;

        if (input == NULL) {
            printf("my-grep: cannot open file\n");
            return 1;
        }
        result = search(input, argv[1]);
        fclose(input);
        if (result != 0) {
            return 1;
        }
    }

    if (fflush(stdout) != 0) {
        fprintf(stderr, "my-grep: write error: %s\n", strerror(errno));
        return 1;
    }
    return 0;
}
