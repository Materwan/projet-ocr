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

int main(void)
{
    test_binary();

    printf(check_failures ? "Test binary FAILED\n" : "Test binary passed\n");
    return CHECK_SUMMARY();
}
