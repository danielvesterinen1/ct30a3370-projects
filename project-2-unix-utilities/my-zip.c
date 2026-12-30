#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct run {
    int32_t count;
    int character;
};

/* Määrä ja merkki kirjoitetaan erikseen ilman rakenteen täytetavuja. */
static int write_run(const struct run *run)
{
    if (run->count == 0) {
        return 0;
    }
    if (fwrite(&run->count, sizeof(run->count), 1, stdout) != 1 ||
        fputc(run->character, stdout) == EOF) {
        fprintf(stderr, "my-zip: write error: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

/* Kesken oleva jakso jatkuu seuraavan syötetiedoston alussa. */
static int compress_file(FILE *input, struct run *run)
{
    int c;

    while ((c = fgetc(input)) != EOF) {
        /* Täysi laskuri katkaisee jakson ennen ylivuotoa. */
        if (run->count > 0 && c == run->character && run->count < INT32_MAX) {
            run->count++;
            continue;
        }
        if (write_run(run) != 0) {
            return -1;
        }
        run->character = c;
        run->count = 1;
    }
    if (ferror(input)) {
        fprintf(stderr, "my-zip: read error: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    struct run run = {0, 0};

    if (argc < 2) {
        printf("my-zip: file1 [file2 ...]\n");
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        FILE *input = fopen(argv[i], "r");
        int result;

        if (input == NULL) {

            fprintf(stderr, "my-zip: cannot open file\n");
            write_run(&run);
            return 1;
        }
        result = compress_file(input, &run);
        fclose(input);
        if (result != 0) {
            return 1;
        }
    }

    if (write_run(&run) != 0) {
        return 1;
    }

    if (fflush(stdout) != 0) {
        fprintf(stderr, "my-zip: write error: %s\n", strerror(errno));
        return 1;
    }
    return 0;
}
