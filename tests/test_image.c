#include <image/rotate.h>

int main(int argc, char **argv)
{
    // Missing argument
    if (argc < 2)
    {
        printf("error: missing argument. %s <file>\n", argv[0]);
        return 0;
    }

    char path[256];
    float angle = 0.0f;

    Image *image = load_image(argv[1]);
    if (image == NULL)
        return 1;

    // automatic deskew, no angle given by the user
    if (deskew_image(image, &angle) != 0)
    {
        free_image(image);
        return 1;
    }
    if (fabsf(angle) >= 0.05f)
        printf("skew detected: %.2f, correcting\n", angle);
    else
        printf("image straight\n");

    snprintf(path, sizeof(path), "%s_rotated.png", argv[1]);
    if (save_image(image, path, COLOR) != 0)
    {
        free_image(image);
        return 1;
    }

    image_to_gray(image);
    snprintf(path, sizeof(path), "%s_grey.png", argv[1]);
    if (save_image(image, path, GRAY) != 0)
    {
        free_image(image);
        return 1;
    }

    gray_image_to_binary(image);
    snprintf(path, sizeof(path), "%s_binary.png", argv[1]);
    if (save_image(image, path, BINARY) != 0)
    {
        free_image(image);
        return 1;
    }

    free_image(image);
    return 0;
}
