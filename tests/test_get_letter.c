#include <processing/get_letter.h>
#include "check.h"

#include <stdlib.h>
#include <string.h>

// Constructs a binary image from lines of text: '#' = black.
static Image *make_image(const char **rows, size_t height, size_t width)
{
    Image *img = calloc(1, sizeof(Image));
    if (!img)
        return NULL;
    img->height = height;
    img->width = width;
    img->binary_pixels = calloc(height * width, sizeof(BinaryPixel));
    if (!img->binary_pixels)
    {
        free(img);
        return NULL;
    }
    for (size_t y = 0; y < height; y++)
        for (size_t x = 0; x < width; x++)
            img->binary_pixels[y * width + x].black = (rows[y][x] == '#');
    return img;
}

int test_invalid(void) {
    size_t n = 42;

    CHECK(!get_letter(NULL, &n));

    const char *rows[] = { "#.", ".#" };
    Image *img = make_image(rows, 2, 2);
    CHECK(img);

    CHECK(!get_letter(img, NULL));

    free(img->binary_pixels);
    img->binary_pixels = NULL;
    CHECK(!get_letter(img, &n));

    free_image(img);
    return 0;
}

int test_empty(void) {
    const char *rows[] = { ".....", ".....", ".....", ".....", "....." };
    Image *img = make_image(rows, 5, 5);
    CHECK(img);

    size_t n = 42;
    Letter *letters = get_letter(img, &n);
    CHECK_EQ(n, 0);
    free(letters);

    free_image(img);
    return 0;
}

int test_single_pixel(void) {
    const char *rows[] = { ".....", ".....", "...#.", ".....", "....." };
    Image *img = make_image(rows, 5, 5);
    CHECK(img);

    size_t n = 0;
    Letter *letters = get_letter(img, &n);
    CHECK(letters);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 1);
        CHECK(letters[0].rectangle);
        CHECK_EQ(letters[0].rectangle->x, 2);
        CHECK_EQ(letters[0].rectangle->y, 3);
        CHECK_EQ(letters[0].rectangle->w, 0);
        CHECK_EQ(letters[0].rectangle->h, 0);
    }

    destroy_letters(letters, n);
    free_image(img);
    return 0;
}

int test_one_letter(void) {
    // An "L": 5 pixels, rows 1–3, columns 1–3
    const char *rows[] = {
        "......",
        ".#....",
        ".#....",
        ".###..",
        "......",
    };
    Image *img = make_image(rows, 5, 6);
    CHECK(img);

    size_t n = 0;
    Letter *letters = get_letter(img, &n);
    CHECK(letters);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 5);
        CHECK_EQ(letters[0].rectangle->x, 1);
        CHECK_EQ(letters[0].rectangle->y, 1);
        CHECK_EQ(letters[0].rectangle->w, 2);
        CHECK_EQ(letters[0].rectangle->h, 2);
    }

    destroy_letters(letters, n);
    free_image(img);
    return 0;
}

int test_diagonal(void) {
    // 8-connectivity: downward diagonal to the left
    const char *rows[] = { "...#", "..#.", ".#..", "...." };
    Image *img = make_image(rows, 4, 4);
    CHECK(img);

    size_t n = 0;
    Letter *letters = get_letter(img, &n);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 3);
        CHECK_EQ(letters[0].rectangle->x, 0);
        CHECK_EQ(letters[0].rectangle->y, 1);
        CHECK_EQ(letters[0].rectangle->w, 2);
        CHECK_EQ(letters[0].rectangle->h, 2);
    }

    destroy_letters(letters, n);
    free_image(img);
    return 0;
}

int test_two_letters(void) {
    const char *rows[] = {
        "##..#.",
        "#...##",
        "....#.",
    };
    Image *img = make_image(rows, 3, 6);
    CHECK(img);

    size_t n = 0;
    Letter *letters = get_letter(img, &n);
    CHECK_EQ(n, 2);
    if (n == 2)
    {
        // Order: line-by-line traversal
        CHECK_EQ(letters[0].size, 3);
        CHECK_EQ(letters[0].rectangle->x, 0);
        CHECK_EQ(letters[0].rectangle->y, 0);
        CHECK_EQ(letters[0].rectangle->w, 1);
        CHECK_EQ(letters[0].rectangle->h, 1);

        CHECK_EQ(letters[1].size, 4);
        CHECK_EQ(letters[1].rectangle->x, 0);
        CHECK_EQ(letters[1].rectangle->y, 4);
        CHECK_EQ(letters[1].rectangle->w, 2);
        CHECK_EQ(letters[1].rectangle->h, 1);
    }

    destroy_letters(letters, n);
    free_image(img);
    return 0;
}

int test_input_unchanged(void) {
    const char *rows[] = { "##..", "#..#", "...#", "...." };
    Image *img = make_image(rows, 4, 4);
    CHECK(img);

    BinaryPixel copy[16];
    memcpy(copy, img->binary_pixels, sizeof(copy));

    size_t n = 0;
    Letter *letters = get_letter(img, &n);
    CHECK(memcmp(copy, img->binary_pixels, sizeof(copy)) == 0);

    destroy_letters(letters, n);
    free_image(img);
    return 0;
}

int test_many_components(void) {
    // 9 isolated pixels in a 6x6 image (36 / 9 = 4 slots,
    // provided the array is sized using size_image / 9)
    const char *rows[] = {
        "#.#.#.",
        "......",
        "#.#.#.",
        "......",
        "#.#.#.",
        "......",
    };
    Image *img = make_image(rows, 6, 6);
    CHECK(img);

    size_t n = 0;
    Letter *letters = get_letter(img, &n);
    CHECK_EQ(n, 9);

    destroy_letters(letters, n);
    free_image(img);
    return 0;
}

int main(void) {
    test_invalid();
    test_empty();
    test_single_pixel();
    test_one_letter();
    test_diagonal();
    test_two_letters();
    test_input_unchanged();
    test_many_components();
    printf(check_failures ? "get_letter tests FAILED\n"
                          : "get_letter tests passed\n");
    return CHECK_SUMMARY();
}