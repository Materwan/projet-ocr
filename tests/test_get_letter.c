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

// Filter letters of the given {w, h} and check the heights that are left
static void check_filter(const size_t dims[][2], size_t n,
    const size_t *expected, size_t nb_expected)
{
    Letter *letters = malloc(sizeof(Letter) * n);
    for (size_t i = 0; i < n; i++)
        letters[i] = make_letter(dims[i][0], dims[i][1]);

    size_t size = n;
    filter_by_height(&letters, &size);

    CHECK_EQ(size, nb_expected);
    if (size == nb_expected)
        for (size_t i = 0; i < size; i++)
            CHECK_EQ(height_of(letters[i]), expected[i]);

    free_letters(letters, size);
}

int test_filter_by_height(void) {
    // median 30: keep the heights within [20, 45]
    static const size_t dims[][2] = {
        {10, 19}, {10, 20}, {10, 30}, {10, 30}, {10, 45}, {10, 46},
    };
    static const size_t expected[] = { 20, 30, 30, 45 };
    check_filter(dims, 6, expected, 4);
    return 0;
}

int test_filter_by_height_debris(void) {
    // too short, too flat, too thin: the debris is more numerous than the
    // letters but does not change the median. {80, 30} is several letters
    // that touch each other
    static const size_t dims[][2] = {
        {5, 9}, {5, 9}, {5, 9}, {41, 10}, {2, 30}, {20, 30}, {4, 30},
        {80, 30},
    };
    static const size_t expected[] = { 30, 30, 30 };
    check_filter(dims, 8, expected, 3);
    return 0;
}

int test_filter_by_height_hollow_and_light(void) {
    // letters 0 and 1 are kept, 2 is almost empty, 3 is much lighter
    Letter *letters = malloc(sizeof(Letter) * 4);
    for (size_t i = 0; i < 4; i++)
    {
        letters[i] = make_letter(20, 30);
        letters[i].gray = 50;
    }
    letters[2].size = 20 * 30 / 20;
    letters[3].gray = 200;

    size_t size = 4;
    filter_by_height(&letters, &size);
    CHECK_EQ(size, 2);

    free_letters(letters, size);
    return 0;
}

int test_filter_by_height_only_debris(void) {
    // nothing is left: the list is freed
    Letter *letters = malloc(sizeof(Letter));
    letters[0] = make_letter(3, 3);
    size_t size = 1;
    filter_by_height(&letters, &size);
    CHECK_EQ(size, 0);
    CHECK(!letters);
    return 0;
}

int test_filter_by_height_invalid(void) {
    size_t size = 3;
    filter_by_height(NULL, &size);
    CHECK_EQ(size, 3);

    Letter *letters = malloc(sizeof(Letter));
    letters[0] = make_letter(1, 1);
    filter_by_height(&letters, NULL);

    size_t zero = 0;
    filter_by_height(&letters, &zero);
    CHECK_EQ(zero, 0);

    free_letters(letters, 1);
    return 0;
}

// Split the only letter of an image and check the {x, w} of the pieces
static void check_split(const char **rows, size_t height, size_t width,
    const size_t expected[][2], size_t n)
{
    Image *img = make_image(rows, height, width);
    CHECK(img);
    if (!img)
        return;
    size_t size = 0;
    Letter *letters = find_letters(img, &size);
    CHECK_EQ(size, 1);
    CHECK_EQ(split_touching_letters(img, &letters, &size), 0);
    CHECK_EQ(size, n);

    // every piece is there, whatever the order
    for (size_t i = 0; i < n; i++)
    {
        int found = 0;
        for (size_t j = 0; j < size; j++)
            found |= letters[j].rectangle->x == expected[i][0]
                && letters[j].rectangle->w == expected[i][1];
        CHECK(found);
    }

    free_letters(letters, size);
    free_image(img);
}

int test_split_linked_letters(void) {
    // three letters joined by one pixel thick links
    const char *rows[] = {
        "###..###..###",
        "#.#..#.#..#.#",
        "#.#..#.#..#.#",
        "#.#..#.#..#.#",
        "#############",
    };
    static const size_t expected[][2] = { {0, 3}, {3, 5}, {8, 5} };
    check_split(rows, 5, 13, expected, 3);
    return 0;
}

int test_split_keeps_wide_letter(void) {
    // wide, but every column crosses a stroke thicker than a fifth of it
    const char *rows[] = {
        "#########",
        "#########",
        "##..#..##",
        "##..#..##",
        "##..#..##",
    };
    static const size_t expected[][2] = { {0, 9} };
    check_split(rows, 5, 9, expected, 1);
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
    test_filter_by_height_debris();
    test_filter_by_height_hollow_and_light();
    test_filter_by_height_only_debris();
    test_filter_by_height_invalid();
    test_split_linked_letters();
    test_split_keeps_wide_letter();
    test_free_letters_null();
    printf(check_failures ? "get_letter tests FAILED\n"
                          : "get_letter tests passed\n");
    return CHECK_SUMMARY();
}
