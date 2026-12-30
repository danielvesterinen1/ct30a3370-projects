#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define COUNT_SIZE sizeof(int32_t)
#define RECORD_SIZE (COUNT_SIZE + 1)

static int write_repeated(unsigned char character, int32_t count)
{
    char block[8192];
    size_t left = (size_t)count;

    memset(block, character, left < sizeof(block) ? left : sizeof(block));
    while (left > 0) {
        size_t length = left < sizeof(block) ? left : sizeof(block);

        if (fwrite(block, 1, length, stdout) != length) {
            fprintf(stderr, "my-unzip: write error: %s\n", strerror(errno));
            return -1;
        }
        left -= length;
    }
    return 0;
}

static int decompress_file(FILE *input)
{
    unsigned char record[RECORD_SIZE];
    size_t length;

    /* Luetaan viiden tavun tietue, jotta vajaa tietue havaitaan. */
    while ((length = fread(record, 1, RECORD_SIZE, input)) == RECORD_SIZE) {
        int32_t count;

        /* memcpy välttää kohdistus- ja aliasointiongelmat. */
        memcpy(&count, record, COUNT_SIZE);
        if (count < 1) {
            fprintf(stderr, "my-unzip: corrupt input\n");
            return -1;
        }
        if (write_repeated(record[COUNT_SIZE], count) != 0) {
            return -1;
        }
    }

    if (ferror(input)) {
        fprintf(stderr, "my-unzip: read error: %s\n", strerror(errno));
        return -1;
    }

    if (length != 0) {
        fprintf(stderr, "my-unzip: corrupt input\n");
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("my-unzip: file1 [file2 ...]\n");
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        FILE *input = fopen(argv[i], "r");
        int result;

        if (input == NULL) {

            fprintf(stderr, "my-unzip: cannot open file\n");
            return 1;
        }
        result = decompress_file(input);
        fclose(input);
        if (result != 0) {
            return 1;
        }
    }

    if (fflush(stdout) != 0) {
        fprintf(stderr, "my-unzip: write error: %s\n", strerror(errno));
        return 1;
    }
    return 0;
}
