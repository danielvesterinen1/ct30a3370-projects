#define _POSIX_C_SOURCE 200809L
/*
 * Project 1: reverse
 * Tehtavananto: LUT CT30A3370, Project 1
 * https://moodle.lut.fi/mod/page/view.php?id=2132240
 * Alkuperainen tehtava (ei kopioitu ratkaisu):
 * https://github.com/remzi-arpacidusseau/ostep-projects/tree/master/initial-reverse
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct Line {
    char *text;
    size_t length;
    struct Line *next;
} Line;

static void free_lines(Line *head)
{
    while (head != NULL) {
        Line *next = head->next;
        free(head->text);
        free(head);
        head = next;
    }
}

int main(int argc, char *argv[])
{
    FILE *input = stdin;
    FILE *output = stdout;
    Line *head = NULL;
    char *buffer = NULL;
    size_t capacity = 0;
    int result = 1;

    if (argc > 3) {
        fprintf(stderr, "usage: reverse <input> <output>\n");
        return 1;
    }

    if (argc >= 2) {
        input = fopen(argv[1], "rb");
        if (input == NULL) {
            fprintf(stderr, "error: cannot open file '%s'\n", argv[1]);
            return 1;
        }
    }

    /* Tarkistetaan tiedoston identiteetti, ei vain polun merkkijonoa.
       Nain myos ./input ja symboliset/kovat linkit tunnistetaan.
       Tama tarkistus tehdaan ennen tulostiedoston avaamista wb-tilassa. */
    if (argc == 3) {
        struct stat in_info;
        struct stat out_info;
        if (fstat(fileno(input), &in_info) != 0) {
            fprintf(stderr, "error: cannot inspect input file\n");
            goto cleanup;
        }
        if (stat(argv[2], &out_info) == 0 &&
            in_info.st_dev == out_info.st_dev &&
            in_info.st_ino == out_info.st_ino) {
            fprintf(stderr, "Input and output file must differ\n");
            goto cleanup;
        }
    }

    for (;;) {
        ssize_t length;
        errno = 0;
        length = getline(&buffer, &capacity, input);
        if (length < 0) {
            if (errno == ENOMEM) {
                fprintf(stderr, "malloc failed\n");
                goto cleanup;
            }
            if (ferror(input) || !feof(input)) {
                fprintf(stderr, "error: cannot read input\n");
                goto cleanup;
            }
            break;
        }

        Line *line = malloc(sizeof(*line));
        if (line == NULL) {
            fprintf(stderr, "malloc failed\n");
            goto cleanup;
        }
        line->text = buffer;
        line->length = (size_t)length;
        line->next = head;
        head = line;

        /* Puskuri kuuluu nyt listalle. Seuraava getline varaa uuden. */
        buffer = NULL;
        capacity = 0;
    }

    /* Avataan tulostiedosto vasta onnistuneen lukemisen jalkeen. */
    if (argc == 3) {
        output = fopen(argv[2], "wb");
        if (output == NULL) {
            fprintf(stderr, "error: cannot open file '%s'\n", argv[2]);
            goto cleanup;
        }
    }

    for (Line *line = head; line != NULL; line = line->next) {
        /* Sailytetaan rivin tavut, myos mahdollinen rivinvaihto. */
        if (fwrite(line->text, 1, line->length, output) != line->length) {
            fprintf(stderr, "error: cannot write output\n");
            goto cleanup;
        }
    }
    if (fflush(output) == EOF) {
        fprintf(stderr, "error: cannot write output\n");
        goto cleanup;
    }
    result = 0;

cleanup:
    free(buffer);
    free_lines(head);
    if (input != stdin && fclose(input) == EOF && result == 0) {
        fprintf(stderr, "error: cannot close input\n");
        result = 1;
    }
    if (output != stdout && fclose(output) == EOF && result == 0) {
        fprintf(stderr, "error: cannot close output\n");
        result = 1;
    }
    return result;
}
