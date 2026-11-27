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

// Constructs a letter with an allocated rectangle (area = w * h)

static Letter make_letter(size_t w, size_t h)
{
    Letter l;
    l.size = 0;
    l.rectangle = malloc(sizeof(Rect));
    l.rectangle->x = 0;
    l.rectangle->y = 0;
    l.rectangle->w = w;
    l.rectangle->h = h;
    return l;
}

static size_t area(Letter l)
{
    return l.rectangle->w * l.rectangle->h;
}

int test_connect_rect(void) {
    const char *rows[] = {
        "......",
        ".##...",
        "..#...",
        "..##..",
        "......",
    };
    Image *img = make_image(rows, 5, 6);
    CHECK(img);

    Rect *rect = NULL;
    // first black pixel encountered when scanning line by line: (x=1, y=1)
    size_t n = get_connect_rect(img->binary_pixels, 1, 1, 5, 6, &rect);
    CHECK_EQ(n, 5);
    CHECK(rect);
    if (rect)
    {
        CHECK_EQ(rect->x, 1);
        CHECK_EQ(rect->y, 1);
        CHECK_EQ(rect->w, 2);
        CHECK_EQ(rect->h, 2);
    }
    free(rect);

    // the visited pixels are erased
    for (size_t i = 0; i < 30; i++)
        CHECK(!img->binary_pixels[i].black);

    // starting on a white pixel: 0 pixels
    rect = NULL;
    n = get_connect_rect(img->binary_pixels, 0, 0, 5, 6, &rect);
    CHECK_EQ(n, 0);
    free(rect);

    free_image(img);
    return 0;
}

/*int test_order(void) {
    // expected values ​​after sorting in ascending order: 1, 4, 6, 8, 25
    Letter *letters = malloc(sizeof(Letter) * 5);
    letters[0] = make_letter(1, 8);   // 8
    letters[1] = make_letter(4, 1);   // 4
    letters[2] = make_letter(2, 3);   // 6
    letters[3] = make_letter(5, 5);   // 25
    letters[4] = make_letter(1, 1);   // 1

    order(letters, 5);

    size_t expected[] = { 1, 4, 6, 8, 25 };
    for (size_t i = 0; i < 5; i++)
        CHECK_EQ(area(letters[i]), expected[i]);

    destroy_letters(letters, 5);
    return 0;
}*/

int test_order_edge(void) {
    // a single letter: must not change anything or cause a crash
    Letter *one = malloc(sizeof(Letter));
    one[0] = make_letter(3, 3);
    order_by_rect(one, 1);
    CHECK_EQ(area(one[0]), 9);
    destroy_letters(one, 1);

    // size 0: must not crash (size - 1 overflows/wraps around for size_t)
    order_by_rect(NULL, 0);
    return 0;
}

int test_clean_by_rect(void) {
    // array already sorted, median = letters[2] -> area 4
    // margin 2: keep the areas within [2, 6] -> 3 letters
    Letter *letters = malloc(sizeof(Letter) * 5);
    letters[0] = make_letter(1, 1);     // 1   (deleted)
    letters[1] = make_letter(2, 2);     // 4
    letters[2] = make_letter(2, 2);     // 4
    letters[3] = make_letter(1, 4);     // 4
    letters[4] = make_letter(10, 10);   // 100 (deleted)

    size_t size = 5;
    clean_by_rect(&letters, &size, 2);

    CHECK_EQ(size, 3);
    if (size == 3)
        for (size_t i = 0; i < size; i++)
            CHECK_EQ(area(letters[i]), 4);

    destroy_letters(letters, size);
    return 0;
}

int test_clean_by_rect_keep_all(void) {
    // all areas are within the margin: nothing is deleted
    Letter *letters = malloc(sizeof(Letter) * 3);
    letters[0] = make_letter(2, 2);
    letters[1] = make_letter(2, 2);
    letters[2] = make_letter(2, 3);

    size_t size = 3;
    clean_by_rect(&letters, &size, 10);
    CHECK_EQ(size, 3);

    destroy_letters(letters, size);
    return 0;
}

int test_clean_by_rect_invalid(void) {
    size_t size = 3;
    clean_by_rect(NULL, &size, 5);
    CHECK_EQ(size, 3);

    Letter *letters = malloc(sizeof(Letter));
    letters[0] = make_letter(1, 1);
    clean_by_rect(&letters, NULL, 5);

    size_t zero = 0;
    clean_by_rect(&letters, &zero, 5);
    CHECK_EQ(zero, 0);

    destroy_letters(letters, 1);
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
    test_connect_rect();
    //test_order();
    test_order_edge();
    test_clean_by_rect();
    test_clean_by_rect_keep_all();
    test_clean_by_rect_invalid();
    printf(check_failures ? "get_letter tests FAILED\n"
                          : "get_letter tests passed\n");
    return CHECK_SUMMARY();
}