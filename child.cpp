#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>

bool gl(unsigned char c) {
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    return c == 'a' || c == 'e' || c == 'i' ||
           c == 'o' || c == 'u' || c == 'y';
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        write(2, "usage: child <filename>\n", 24);
        return 1;
    }

    int f = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f == -1) {
        write(2, "open failed\n", 12);
        return 1;
    }

    char in[4096];
    char out[4096];
    ssize_t n;

    while ((n = read(0, in, sizeof(in))) > 0) {
        int k = 0;
        for (ssize_t i = 0; i < n; ++i) {
            if (!gl(in[i])) {
                out[k++] = in[i];
            }
        }
        if (k > 0) {
            if (write(f, out, k) != k) {
                write(2, "write file failed\n", 18);
                close(f);
                return 1;
            }
            if (write(1, out, k) != k) {
                write(2, "write stdout failed\n", 20);
                close(f);
                return 1;
            }
        }
    }

    if (n < 0) {
        write(2, "read failed\n", 12);
        close(f);
        return 1;
    }

    close(f);
    return 0;
}