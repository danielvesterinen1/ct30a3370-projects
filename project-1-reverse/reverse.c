#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

/* Rivit lisätään listan alkuun. */
struct line {
    struct line *next;
    size_t length;
    char text[];
};

static void free_lines(struct line *head)
{
    while (head != NULL) {
        struct line *next = head->next;
        free(head);
        head = next;
    }
}

/* Puuttuva loppurivinvaihto lisätään, jotta rivit eivät yhdisty. */
static int push_line(struct line **head, const char *text, size_t length)
{
    int add_newline = (length == 0 || text[length - 1] != '\n');
    struct line *node;

    if (length > SIZE_MAX - sizeof(*node) - 1) {
        return -1;
    }
    node = malloc(sizeof(*node) + length + (add_newline ? 1 : 0));
    if (node == NULL) {
        return -1;
    }

    memcpy(node->text, text, length);
    if (add_newline) {
        node->text[length] = '\n';
        length++;
    }
    node->length = length;
    node->next = *head;
    *head = node;
    return 0;
}

static int read_lines(FILE *input, const char *name, struct line **head)
{
    char *buffer = NULL;
    size_t capacity = 0;
    ssize_t length;
    int result = 0;

    /* Lukemisen loppu erotetaan virheestä. */
    errno = 0;
    while ((length = getline(&buffer, &capacity, input)) != -1) {
        if (push_line(head, buffer, (size_t)length) != 0) {
            fprintf(stderr, "malloc failed\n");
            free(buffer);
            return -1;
        }
        errno = 0;
    }

    if (errno == ENOMEM) {
        fprintf(stderr, "malloc failed\n");
        result = -1;
    } else if (ferror(input) || !feof(input)) {
        fprintf(stderr, "error: cannot read file '%s'\n", name);
        result = -1;
    }
    free(buffer);
    return result;
}

static int write_lines(FILE *output, const struct line *head)
{
    for (; head != NULL; head = head->next) {
        if (fwrite(head->text, 1, head->length, output) != head->length) {
            return -1;
        }
    }
    return 0;
}

/* Laite- ja inode-numero tunnistavat saman tiedoston myös eri nimillä. */
static int is_same_file(FILE *input, const char *output_name)
{
    struct stat in_info;
    struct stat out_info;

    if (fstat(fileno(input), &in_info) != 0 ||
        stat(output_name, &out_info) != 0) {
        return 0;
    }
    return in_info.st_dev == out_info.st_dev &&
           in_info.st_ino == out_info.st_ino;
}

int main(int argc, char *argv[])
{
    const char *input_name = (argc > 1) ? argv[1] : "stdin";
    const char *output_name = (argc > 2) ? argv[2] : "stdout";
    FILE *input = stdin;
    FILE *output = stdout;
    struct line *lines = NULL;
    int result;

    if (argc > 3) {
        fprintf(stderr, "usage: reverse <input> <output>\n");
        exit(1);
    }

    if (argc > 1) {
        input = fopen(input_name, "r");
        if (input == NULL) {
            fprintf(stderr, "error: cannot open file '%s'\n", input_name);
            exit(1);
        }
    }

    if (argc > 2 && is_same_file(input, output_name)) {
        fprintf(stderr, "Input and output file must differ\n");
        fclose(input);
        exit(1);
    }

    result = read_lines(input, input_name, &lines);
    if (input != stdin) {
        fclose(input);
    }
    if (result != 0) {
        free_lines(lines);
        exit(1);
    }

    /* Tulostiedosto avataan vasta onnistuneen lukemisen jälkeen. */
    if (argc > 2) {
        output = fopen(output_name, "w");
        if (output == NULL) {
            fprintf(stderr, "error: cannot open file '%s'\n", output_name);
            free_lines(lines);
            exit(1);
        }
    }

    result = write_lines(output, lines);
    free_lines(lines);

    if (fclose(output) != 0) {
        result = -1;
    }
    if (result != 0) {
        fprintf(stderr, "error: cannot write file '%s'\n", output_name);
        exit(1);
    }
    return 0;
}
