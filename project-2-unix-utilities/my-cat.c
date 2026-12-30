#include <errno.h>
#include <stdio.h>
#include <string.h>

/* Kopioidaan tavut muuttamatta sisältöä. */
static int print_file(FILE *input)
{
    char buffer[8192];
    size_t length;

    while ((length = fread(buffer, 1, sizeof(buffer), input)) > 0) {
        if (fwrite(buffer, 1, length, stdout) != length) {
            fprintf(stderr, "my-cat: write error: %s\n", strerror(errno));
            return -1;
        }
    }

    if (ferror(input)) {
        fprintf(stderr, "my-cat: read error: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[])
{

    for (int i = 1; i < argc; i++) {
        FILE *input = fopen(argv[i], "r");
        int result;

        if (input == NULL) {

            printf("my-cat: cannot open file\n");
            return 1;
        }
        result = print_file(input);
        fclose(input);
        if (result != 0) {
            return 1;
        }
    }

    /* Puskuroitu kirjoitusvirhe voi näkyä vasta fflush-kutsussa. */
    if (fflush(stdout) != 0) {
        fprintf(stderr, "my-cat: write error: %s\n", strerror(errno));
        return 1;
    }
    return 0;
}
