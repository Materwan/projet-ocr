#include <processing/processing.h>


int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input image> <output image>\n", argv[0]);
        return 1;
    }
    size_t size = 0;
    int status = process_image(argv[1], argv[2], &size);
    if (!status) printf("%zu letters detected, saved at %s\n", size, argv[2]);
    return status;
}
