#include "../include/image.h"

int main(int argc, char **argv)
{
    // Missing argument(s)
    if (argc < 3)
    {
        printf("error: missing argument(s). %s <file> <degree>\n", argv[0]);
        return 0;
    }

    double degree = atof(argv[2]);
    char path[256];

    Image *image = load_image(argv[1]);
    if (image == NULL)
        return 1;

    if (rotate_image(image, degree) != 0)
    {
        free_image(image);
        return 1;
    }

    snprintf(path, sizeof(path), "%s_%s_rotated.png", argv[1], argv[2]);
    if (save_image(image, path, COLOR) != 0)
    {
        free_image(image);
        return 1;
    }

    image_to_gray(image);
    snprintf(path, sizeof(path), "%s_%s_grey.png", argv[1], argv[2]);
    if (save_image(image, path, GRAY) != 0)
    {
        free_image(image);
        return 1;
    }

    gray_image_to_binary(image);
    snprintf(path, sizeof(path), "%s_%s_binary.png", argv[1], argv[2]);
    if (save_image(image, path, BINARY) != 0)
    {
        free_image(image);
        return 1;
    }

    free_image(image);
    return 0;
}
