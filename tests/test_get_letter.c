// tests/test_get_letter.c: connected components, sort and filter of the letters
#include <processing/get_letter.h>
#include "check.h"
#include "letter_fixtures.h"

// ----------------------------------------------------------------------------
// find_letters / component_bounding_box
// ----------------------------------------------------------------------------
int test_invalid(void) {
    size_t n = 42;

    CHECK(!find_letters(NULL, &n));

    const char *rows[] = { "#.", ".#" };
    Image *img = make_image(rows, 2, 2);
    CHECK(img);

    CHECK(!find_letters(img, NULL));

    free(img->binary_pixels);
    img->binary_pixels = NULL;
    CHECK(!find_letters(img, &n));

    free_image(img);
    return 0;
}

int test_empty(void) {
    const char *rows[] = { ".....", ".....", ".....", ".....", "....." };
    Image *img = make_image(rows, 5, 5);
    CHECK(img);

    size_t n = 42;
    Letter *letters = find_letters(img, &n);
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
    Letter *letters = find_letters(img, &n);
    CHECK(letters);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 1);
        CHECK(letters[0].rectangle);
        CHECK_EQ(letters[0].rectangle->x, 3);
        CHECK_EQ(letters[0].rectangle->y, 2);
        CHECK_EQ(letters[0].rectangle->w, 1);
        CHECK_EQ(letters[0].rectangle->h, 1);
    }

    free_letters(letters, n);
    free_image(img);
    return 0;
}

int test_one_letter(void) {
    // An "L": 5 pixels, rows 1-3, columns 1-3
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
    Letter *letters = find_letters(img, &n);
    CHECK(letters);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 5);
        CHECK_EQ(letters[0].rectangle->x, 1);
        CHECK_EQ(letters[0].rectangle->y, 1);
        CHECK_EQ(letters[0].rectangle->w, 3);
        CHECK_EQ(letters[0].rectangle->h, 3);
    }

    free_letters(letters, n);
    free_image(img);
    return 0;
}

int test_diagonal(void) {
    // 8-connectivity: downward diagonal to the left
    const char *rows[] = { "...#", "..#.", ".#..", "...." };
    Image *img = make_image(rows, 4, 4);
    CHECK(img);

    size_t n = 0;
    Letter *letters = find_letters(img, &n);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 3);
        CHECK_EQ(letters[0].rectangle->x, 1);
        CHECK_EQ(letters[0].rectangle->y, 0);
        CHECK_EQ(letters[0].rectangle->w, 3);
        CHECK_EQ(letters[0].rectangle->h, 3);
    }

    free_letters(letters, n);
    free_image(img);
    return 0;
}

int test_diagonal_right(void) {
    // 8-connectivity: downward diagonal to the right
    const char *rows[] = { "#...", ".#..", "..#.", "...." };
    Image *img = make_image(rows, 4, 4);
    CHECK(img);

    size_t n = 0;
    Letter *letters = find_letters(img, &n);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 3);
        CHECK_EQ(letters[0].rectangle->x, 0);
        CHECK_EQ(letters[0].rectangle->y, 0);
        CHECK_EQ(letters[0].rectangle->w, 3);
        CHECK_EQ(letters[0].rectangle->h, 3);
    }

    free_letters(letters, n);
    free_image(img);
    return 0;
}

int test_u_shape(void) {
    // The fill goes down, then right, then back up: it has to look at the
    // pixels above the current one.
    const char *rows[] = {
        "#...#",
        "#...#",
        "#####",
    };
    Image *img = make_image(rows, 3, 5);
    CHECK(img);

    size_t n = 0;
    Letter *letters = find_letters(img, &n);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 9);
        CHECK_EQ(letters[0].rectangle->x, 0);
        CHECK_EQ(letters[0].rectangle->y, 0);
        CHECK_EQ(letters[0].rectangle->w, 5);
        CHECK_EQ(letters[0].rectangle->h, 3);
    }

    free_letters(letters, n);
    free_image(img);
    return 0;
}

int test_border(void) {
    // A pixel in the last row and the last column: no read out of bounds
    const char *rows[] = { "....", "....", "...#" };
    Image *img = make_image(rows, 3, 4);
    CHECK(img);

    size_t n = 0;
    Letter *letters = find_letters(img, &n);
    CHECK_EQ(n, 1);
    if (n == 1)
    {
        CHECK_EQ(letters[0].size, 1);
        CHECK_EQ(letters[0].rectangle->x, 3);
        CHECK_EQ(letters[0].rectangle->y, 2);
        CHECK_EQ(letters[0].rectangle->w, 1);
        CHECK_EQ(letters[0].rectangle->h, 1);
    }

    free_letters(letters, n);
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
    Letter *letters = find_letters(img, &n);
    CHECK_EQ(n, 2);
    if (n == 2)
    {
        // Order: line-by-line scan
        CHECK_EQ(letters[0].size, 3);
        CHECK_EQ(letters[0].rectangle->x, 0);
        CHECK_EQ(letters[0].rectangle->y, 0);
        CHECK_EQ(letters[0].rectangle->w, 2);
        CHECK_EQ(letters[0].rectangle->h, 2);

        CHECK_EQ(letters[1].size, 4);
        CHECK_EQ(letters[1].rectangle->x, 4);
        CHECK_EQ(letters[1].rectangle->y, 0);
        CHECK_EQ(letters[1].rectangle->w, 2);
        CHECK_EQ(letters[1].rectangle->h, 3);
    }

    free_letters(letters, n);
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
    Letter *letters = find_letters(img, &n);
    CHECK(memcmp(copy, img->binary_pixels, sizeof(copy)) == 0);

    free_letters(letters, n);
    free_image(img);
    return 0;
}

int test_many_components(void) {
    // 9 isolated pixels in a 6x6 image: more components than size / 9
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
    Letter *letters = find_letters(img, &n);
    CHECK_EQ(n, 9);

    free_letters(letters, n);
    free_image(img);
    return 0;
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
    // first black pixel of the line-by-line scan: (x=1, y=1)
    size_t n = component_bounding_box(img->binary_pixels, 1, 1, 5, 6, &rect);
    CHECK_EQ(n, 5);
    CHECK(rect);
    if (rect)
    {
        CHECK_EQ(rect->x, 1);
        CHECK_EQ(rect->y, 1);
        CHECK_EQ(rect->w, 3);
        CHECK_EQ(rect->h, 3);
    }
    free(rect);

    // the visited pixels are erased
    for (size_t i = 0; i < 30; i++)
        CHECK(!img->binary_pixels[i].black);

    // starting on a white pixel: 0 pixels
    rect = NULL;
    n = component_bounding_box(img->binary_pixels, 0, 0, 5, 6, &rect);
    CHECK_EQ(n, 0);
    free(rect);

    free_image(img);
    return 0;
}

// ----------------------------------------------------------------------------
// sort_by_height / filter_by_height (both work on the height of the rectangle)
// ----------------------------------------------------------------------------
int test_sort_by_height(void) {
    Letter *letters = malloc(sizeof(Letter) * 5);
    letters[0] = make_letter(9, 8);   // height 8
    letters[1] = make_letter(1, 4);   // height 4
    letters[2] = make_letter(7, 3);   // height 3
    letters[3] = make_letter(2, 25);  // height 25
    letters[4] = make_letter(5, 1);   // height 1

    sort_by_height(letters, 5);

    size_t expected_h[] = { 1, 3, 4, 8, 25 };
    size_t expected_w[] = { 5, 7, 1, 9, 2 };
    for (size_t i = 0; i < 5; i++)
    {
        CHECK_EQ(height_of(letters[i]), expected_h[i]);
        // the rectangle moves with its letter
        CHECK_EQ(letters[i].rectangle->w, expected_w[i]);
    }

    free_letters(letters, 5);
    return 0;
}

int test_order_edge(void) {
    // a single letter: nothing changes, no crash
    Letter *one = malloc(sizeof(Letter));
    one[0] = make_letter(3, 3);
    sort_by_height(one, 1);
    CHECK_EQ(height_of(one[0]), 3);
    free_letters(one, 1);

    // size 0 or no letters: no crash
    sort_by_height(NULL, 0);
    return 0;
}

int test_filter_by_height(void) {
    // sorted array, median = letters[2] -> height 4
    // margin 2: keep the heights within [2, 6] -> 3 letters
    Letter *letters = malloc(sizeof(Letter) * 5);
    letters[0] = make_letter(3, 1);     // 1   (removed)
    letters[1] = make_letter(1, 4);     // 4
    letters[2] = make_letter(2, 4);     // 4
    letters[3] = make_letter(5, 4);     // 4
    letters[4] = make_letter(1, 100);   // 100 (removed)

    size_t size = 5;
    filter_by_height(&letters, &size, 2);

    CHECK_EQ(size, 3);
    if (size == 3)
        for (size_t i = 0; i < size; i++)
            CHECK_EQ(height_of(letters[i]), 4);

    free_letters(letters, size);
    return 0;
}

int test_filter_by_height_keep_all(void) {
    // all heights are within the margin: nothing is removed
    Letter *letters = malloc(sizeof(Letter) * 3);
    letters[0] = make_letter(2, 2);
    letters[1] = make_letter(2, 2);
    letters[2] = make_letter(2, 3);

    size_t size = 3;
    filter_by_height(&letters, &size, 10);
    CHECK_EQ(size, 3);

    free_letters(letters, size);
    return 0;
}

int test_filter_by_height_too_big(void) {
    // only the biggest letter is out of [2, 4]
    Letter *letters = malloc(sizeof(Letter) * 4);
    letters[0] = make_letter(1, 3);
    letters[1] = make_letter(1, 3);
    letters[2] = make_letter(1, 3);
    letters[3] = make_letter(1, 50);

    size_t size = 4;
    filter_by_height(&letters, &size, 1);
    CHECK_EQ(size, 3);
    if (size == 3)
        for (size_t i = 0; i < size; i++)
            CHECK_EQ(height_of(letters[i]), 3);

    free_letters(letters, size);
    return 0;
}

int test_filter_by_height_too_small(void) {
    // only the smallest letter is out of [4, 6]
    Letter *letters = malloc(sizeof(Letter) * 4);
    letters[0] = make_letter(1, 1);
    letters[1] = make_letter(1, 5);
    letters[2] = make_letter(1, 5);
    letters[3] = make_letter(1, 5);

    size_t size = 4;
    filter_by_height(&letters, &size, 1);
    CHECK_EQ(size, 3);
    if (size == 3)
        for (size_t i = 0; i < size; i++)
            CHECK_EQ(height_of(letters[i]), 5);

    free_letters(letters, size);
    return 0;
}

int test_filter_by_height_invalid(void) {
    size_t size = 3;
    filter_by_height(NULL, &size, 5);
    CHECK_EQ(size, 3);

    Letter *letters = malloc(sizeof(Letter));
    letters[0] = make_letter(1, 1);
    filter_by_height(&letters, NULL, 5);

    size_t zero = 0;
    filter_by_height(&letters, &zero, 5);
    CHECK_EQ(zero, 0);

    free_letters(letters, 1);
    return 0;
}

int test_free_letters_null(void) {
    // nothing to free: no crash
    free_letters(NULL, 0);
    free_letters(NULL, 5);
    return 0;
}

int main(void) {
    test_invalid();
    test_empty();
    test_single_pixel();
    test_one_letter();
    test_diagonal();
    test_diagonal_right();
    test_u_shape();
    test_border();
    test_two_letters();
    test_input_unchanged();
    test_many_components();
    test_connect_rect();
    test_sort_by_height();
    test_order_edge();
    test_filter_by_height();
    test_filter_by_height_keep_all();
    test_filter_by_height_too_big();
    test_filter_by_height_too_small();
    test_filter_by_height_invalid();
    test_free_letters_null();
    printf(check_failures ? "get_letter tests FAILED\n"
                          : "get_letter tests passed\n");
    return CHECK_SUMMARY();
}
