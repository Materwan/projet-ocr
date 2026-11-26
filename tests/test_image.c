#include <image/image.h>
#include "check.h"

// A faint and a dark vertical line, and an isolated dark pixel
static void test_binary(void)
{
    GrayPixel gray[40 * 40];
    for (size_t i = 0; i < 40 * 40; i++)
        gray[i].gray = 200;
    for (size_t y = 5; y < 35; y++)
    {
        gray[y * 40 + 10].gray = 182;
        gray[y * 40 + 30].gray = 0;
    }
    gray[20 * 40 + 20].gray = 0;
    Image image = { .width = 40, .height = 40, .gray_pixels = gray };
    size_t faint = 20 * 40 + 10, noise = 20 * 40 + 20, dark = 20 * 40 + 30;

    CHECK_EQ(gray_image_to_binary_k(NULL, SAUVOLA_K), -1);

    // default k: only the dark line remains
    CHECK(!gray_image_to_binary(&image));
    if (!image.binary_pixels)
        return;
    CHECK(!image.binary_pixels[faint].black);
    CHECK(!image.binary_pixels[noise].black);
    CHECK(image.binary_pixels[dark].black);

    // lower k: the faint line is kept
    CHECK(!gray_image_to_binary_k(&image, 0.02));
    CHECK(image.binary_pixels[faint].black);
    CHECK(!image.binary_pixels[noise].black);
    CHECK(image.binary_pixels[dark].black);
    free(image.binary_pixels);
}

int main(int argc, char **argv)
{
    test_binary();

    // Missing argument(s)
    if (argc < 3)
    {
        printf("error: missing argument(s). %s <file> <degree>\n", argv[0]);
        return CHECK_SUMMARY();
    }

    float degree = atof(argv[2]);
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
    return CHECK_SUMMARY();
}
