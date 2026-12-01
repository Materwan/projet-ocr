// tests/test_get_letter.c
#include <processing/get_letter.h>
#include "check.h"

#include <stdlib.h>
#include <string.h>

#define FIXTURE_SIZE 7

// Build a blank binary image (all white).
static Image *make_blank_image(size_t height, size_t width)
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
    return img;
}

// Build a binary image from lines of text: '#' = black.
static Image *make_image(const char **rows, size_t height, size_t width)
{
    Image *img = make_blank_image(height, width);
    if (!img)
        return NULL;
    for (size_t y = 0; y < height; y++)
        for (size_t x = 0; x < width; x++)
            img->binary_pixels[y * width + x].black = (rows[y][x] == '#');
    return img;
}

// Paint a black block of block_w x block_h pixels, top-left at (x0, y0).
static void fill_block(Image *img, size_t x0, size_t y0,
    size_t block_w, size_t block_h)
{
    for (size_t y = y0; y < y0 + block_h; y++)
        for (size_t x = x0; x < x0 + block_w; x++)
            img->binary_pixels[y * img->width + x].black = 1;
}

// Build a letter with an allocated rectangle.
static Letter make_letter_at(size_t x, size_t y, size_t w, size_t h)
{
    Letter l;
    l.size = 0;
    l.rectangle = malloc(sizeof(Rect));
    l.rectangle->x = x;
    l.rectangle->y = y;
    l.rectangle->w = w;
    l.rectangle->h = h;
    return l;
}

static Letter make_letter(size_t w, size_t h)
{
    return make_letter_at(0, 0, w, h);
}

static size_t area(Letter l)
{
    return l.rectangle->w * l.rectangle->h;
}

// Build an allocated array of letters from (x, y) positions, all 4 x 6.
static Letter *make_letters(const size_t pos[][2], size_t n)
{
    Letter *letters = malloc(sizeof(Letter) * n);
    if (!letters)
        return NULL;
    for (size_t i = 0; i < n; i++)
        letters[i] = make_letter_at(pos[i][0], pos[i][1], 4, 6);
    return letters;
}

// A stray letter on the left, then a grid of 3 columns x 2 lines far on
// its right, in reading order. Column pitch 10, line pitch 12.
static Letter *make_fixture(void)
{
    static const size_t pos[FIXTURE_SIZE][2] = {
        {0, 0},
        {100, 0}, {110, 0}, {120, 0},
        {100, 12}, {110, 12}, {120, 12},
    };
    return make_letters(pos, FIXTURE_SIZE);
}

static void check_order(Letter *letters, const size_t expected[][2],
    size_t n)
{
    for (size_t i = 0; i < n; i++)
    {
        CHECK_EQ(letters[i].rectangle->x, expected[i][0]);
        CHECK_EQ(letters[i].rectangle->y, expected[i][1]);
    }
}

static size_t count_list(List_letters *list)
{
    size_t count = 0;
    for (; list; list = list->next)
        count++;
    return count;
}

static void free_grid_rects(Grid *grid)
{
    for (size_t row = 0; row < grid->height; row++)
        free(grid->rectangles[row]);
    free(grid->rectangles);
    free(grid);
}

// ----------------------------------------------------------------------------
// get_letter / get_connect_rect
// ----------------------------------------------------------------------------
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
        // Order: line-by-line scan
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
    Letter *letters = get_letter(img, &n);
    CHECK_EQ(n, 9);

    destroy_letters(letters, n);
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

// ----------------------------------------------------------------------------
// order_by_rect / clean_by_rect
// ----------------------------------------------------------------------------
int test_order_by_rect(void) {
    Letter *letters = malloc(sizeof(Letter) * 5);
    letters[0] = make_letter(1, 8);   // 8
    letters[1] = make_letter(4, 1);   // 4
    letters[2] = make_letter(2, 3);   // 6
    letters[3] = make_letter(5, 5);   // 25
    letters[4] = make_letter(1, 1);   // 1

    order_by_rect(letters, 5);

    size_t expected[] = { 1, 4, 6, 8, 25 };
    for (size_t i = 0; i < 5; i++)
        CHECK_EQ(area(letters[i]), expected[i]);

    destroy_letters(letters, 5);
    return 0;
}

int test_order_edge(void) {
    // a single letter: nothing changes, no crash
    Letter *one = malloc(sizeof(Letter));
    one[0] = make_letter(3, 3);
    order_by_rect(one, 1);
    CHECK_EQ(area(one[0]), 9);
    destroy_letters(one, 1);

    // size 0 (size - 1 wraps around for size_t): no crash
    order_by_rect(NULL, 0);
    return 0;
}

int test_clean_by_rect(void) {
    // sorted array, median = letters[2] -> area 4
    // margin 2: keep the areas within [2, 6] -> 3 letters
    Letter *letters = malloc(sizeof(Letter) * 5);
    letters[0] = make_letter(1, 1);     // 1   (removed)
    letters[1] = make_letter(2, 2);     // 4
    letters[2] = make_letter(2, 2);     // 4
    letters[3] = make_letter(1, 4);     // 4
    letters[4] = make_letter(10, 10);   // 100 (removed)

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
    // all areas are within the margin: nothing is removed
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

// ----------------------------------------------------------------------------
// order_by_position
// ----------------------------------------------------------------------------
int test_order_by_position_lines(void) {
    // Letters already grouped by line, scrambled inside each line:
    // expected reading order (lines top to bottom, left to right).
    static const size_t pos[6][2] = {
        {20, 0}, {0, 0}, {10, 0}, {10, 10}, {0, 10}, {20, 10},
    };
    static const size_t expected[6][2] = {
        {0, 0}, {10, 0}, {20, 0}, {0, 10}, {10, 10}, {20, 10},
    };
    Letter *letters = make_letters(pos, 6);
    CHECK(letters);

    order_by_position(letters, 6, 2);
    check_order(letters, expected, 6);

    destroy_letters(letters, 6);
    return 0;
}

int test_order_by_position_scrambled(void) {
    // Same letters, but the lines are mixed (this is what clean_by_rect
    // gives, since it sorts by area). Expected to FAIL for now: the
    // result depends on which letter comes first in the array.
    static const size_t pos[6][2] = {
        {20, 10}, {0, 0}, {10, 10}, {20, 0}, {0, 10}, {10, 0},
    };
    static const size_t expected[6][2] = {
        {0, 0}, {10, 0}, {20, 0}, {0, 10}, {10, 10}, {20, 10},
    };
    Letter *letters = make_letters(pos, 6);
    CHECK(letters);

    order_by_position(letters, 6, 2);
    check_order(letters, expected, 6);

    destroy_letters(letters, 6);
    return 0;
}

int test_order_by_position_edge(void) {
    order_by_position(NULL, 0, 5);

    Letter *one = malloc(sizeof(Letter));
    one[0] = make_letter_at(7, 8, 1, 1);
    order_by_position(one, 1, 5);
    CHECK_EQ(one[0].rectangle->x, 7);
    CHECK_EQ(one[0].rectangle->y, 8);
    destroy_letters(one, 1);
    return 0;
}

// ----------------------------------------------------------------------------
// add_to_group
// ----------------------------------------------------------------------------
int test_add_to_group(void) {
    Letter a = make_letter_at(0, 0, 1, 1);
    Letter b = make_letter_at(5, 0, 1, 1);
    Letter c = make_letter_at(9, 0, 1, 1);

    List_letters *list = add_to_group(NULL, a);
    CHECK(list);
    if (!list)
        return 1;
    CHECK(list->letter.rectangle == a.rectangle);
    CHECK(!list->next);
    CHECK(list->last == list);

    // adding keeps the same head and moves the tail
    CHECK(add_to_group(list, b) == list);
    CHECK(add_to_group(list, c) == list);
    CHECK_EQ(count_list(list), 3);
    CHECK(list->next->letter.rectangle == b.rectangle);
    CHECK(list->last->letter.rectangle == c.rectangle);
    CHECK(!list->last->next);

    while (list)
    {
        List_letters *next = list->next;
        free(list);
        list = next;
    }
    free(a.rectangle);
    free(b.rectangle);
    free(c.rectangle);
    return 0;
}

// ----------------------------------------------------------------------------
// get_groups_letters
// ----------------------------------------------------------------------------
int test_groups(void) {
    CHECK(!get_groups_letters(NULL, 3, 3, 150));

    Letter *letters = make_fixture();
    CHECK(letters);
    if (!letters)
        return 1;
    CHECK(!get_groups_letters(letters, 0, 3, 150));

    // 4 x 6 letters, percent 150: max gap 11 in x and 16 in y, so the
    // grid letters (pitch 10 / 12) join, the stray one stays alone.
    Letter_Groups *groups = get_groups_letters(letters, FIXTURE_SIZE, 3, 150);
    CHECK(groups);
    if (!groups)
    {
        destroy_letters(letters, FIXTURE_SIZE);
        return 1;
    }

    CHECK_EQ(count_list(groups->group), 1);
    CHECK_EQ(groups->group->letter.rectangle->x, 0);
    CHECK(groups->next);
    if (groups->next)
    {
        CHECK_EQ(count_list(groups->next->group), 6);
        CHECK_EQ(groups->next->group->letter.rectangle->x, 100);
        CHECK(!groups->next->next);
    }

    destroy_groups(groups, letters, FIXTURE_SIZE);
    return 0;
}

// ----------------------------------------------------------------------------
// get_grid
// ----------------------------------------------------------------------------
int test_grid(void) {
    size_t max_index = 42;
    CHECK(!get_grid(NULL, &max_index));

    Letter *letters = make_fixture();
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = get_groups_letters(letters, FIXTURE_SIZE, 3, 150);
    CHECK(groups);
    if (!groups)
    {
        destroy_letters(letters, FIXTURE_SIZE);
        return 1;
    }

    CHECK(!get_grid(groups, NULL));

    Grid *grid = get_grid(groups, &max_index);
    CHECK(grid);
    if (grid)
    {
        // the biggest group is the second one: the grid, not the stray
        CHECK_EQ(max_index, 1);
        CHECK_EQ(grid->width, 3);
        CHECK_EQ(grid->height, 2);
        CHECK(!grid->images);
        if (grid->width == 3 && grid->height == 2)
        {
            CHECK_EQ(grid->rectangles[0][0].x, 100);
            CHECK_EQ(grid->rectangles[0][0].y, 0);
            CHECK_EQ(grid->rectangles[0][2].x, 120);
            CHECK_EQ(grid->rectangles[1][0].x, 100);
            CHECK_EQ(grid->rectangles[1][0].y, 12);
            CHECK_EQ(grid->rectangles[1][2].x, 120);
            CHECK_EQ(grid->rectangles[1][2].y, 12);
        }
        free_grid_rects(grid);
    }

    destroy_groups(groups, letters, FIXTURE_SIZE);
    return 0;
}

// ----------------------------------------------------------------------------
// Full chain on a real image: get_letter -> clean -> groups -> grid
// ----------------------------------------------------------------------------
int test_pipeline(void) {
    // 3 columns x 2 lines of 3 x 5 blocks, pitch 6 (x) and 9 (y)
    Image *img = make_blank_image(18, 18);
    CHECK(img);
    if (!img)
        return 1;
    for (size_t line = 0; line < 2; line++)
        for (size_t col = 0; col < 3; col++)
            fill_block(img, col * 6, line * 9, 3, 5);

    size_t n = 0;
    Letter *letters = get_letter(img, &n);
    CHECK_EQ(n, 6);
    if (n != 6)
    {
        destroy_letters(letters, n);
        free_image(img);
        return 1;
    }

    clean_by_rect(&letters, &n, 4);
    CHECK_EQ(n, 6);

    Letter_Groups *groups = get_groups_letters(letters, n, 2, 200);
    CHECK(groups);
    if (!groups)
    {
        destroy_letters(letters, n);
        free_image(img);
        return 1;
    }

    size_t max_index = 0;
    Grid *grid = get_grid(groups, &max_index);
    CHECK(grid);
    if (grid)
    {
        // Expected to FAIL for now: see the x / y convention below.
        CHECK_EQ(grid->width, 3);
        CHECK_EQ(grid->height, 2);
        free_grid_rects(grid);
    }

    destroy_groups(groups, letters, n);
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
    test_connect_rect();
    test_order_by_rect();
    test_order_edge();
    test_clean_by_rect();
    test_clean_by_rect_keep_all();
    test_clean_by_rect_invalid();
    test_order_by_position_lines();
    test_order_by_position_scrambled();
    test_order_by_position_edge();
    test_add_to_group();
    test_groups();
    test_grid();
    test_pipeline();
    printf(check_failures ? "get_letter tests FAILED\n"
                          : "get_letter tests passed\n");
    return CHECK_SUMMARY();
}