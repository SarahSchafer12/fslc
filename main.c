#include <stdio.h>
#include <stdlib.h>

/* Read an entire file into a newly allocated string.
   Returns NULL if the file can't be opened. Caller must free(). */
char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }

    /* Find the file's size: jump to the end, ask where we are, jump back. */
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    /* One extra byte for the '\0' that ends every C string. */
    char *buffer = malloc(size + 1);
    if (buffer == NULL) {
        fclose(f);
        return NULL;
    }

    fread(buffer, 1, size, f);
    buffer[size] = '\0';

    fclose(f);
    return buffer;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: fslc FILE.fsl\n");
        return 1;
    }

    char *source = read_file(argv[1]);
    if (source == NULL) {
        fprintf(stderr, "fslc: cannot read %s\n", argv[1]);
        return 1;
    }

    printf("read %s\n", argv[1]);
    printf("---\n%s---\n", source);

    free(source);
    return 0;
}