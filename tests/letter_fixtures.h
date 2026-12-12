// tests/letter_fixtures.h: helpers shared by the get_letter, letter_groups,
// letter_grid and workflow tests
#ifndef LETTER_FIXTURES_H
#define LETTER_FIXTURES_H

#include <processing/letter_grid.h>

#include <stdlib.h>
#include <string.h>

#define FIXTURE_SIZE 7

// A Rect uses image coordinates (x = column, y = row). The pixel at row r
// and column c is stored at binary_pixels[width * r + c].

// Build a blank binary image (all white).
static inline Image *make_blank_image(size_t height, size_t width)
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
static inline Image *make_image(const char **rows, size_t height, size_t width)
{
    Image *img = make_blank_image(height, width);
    if (!img)
        return NULL;
    for (size_t y = 0; y < height; y++)
        for (size_t x = 0; x < width; x++)
            img->binary_pixels[y * width + x].black = (rows[y][x] == '#');
    return img;
}

// Paint a black block of block_w x block_h pixels. The top-left corner is
// at column x0 and row y0.
static inline void fill_block(Image *img, size_t x0, size_t y0,
    size_t block_w, size_t block_h)
{
    for (size_t y = y0; y < y0 + block_h; y++)
        for (size_t x = x0; x < x0 + block_w; x++)
            img->binary_pixels[y * img->width + x].black = 1;
}

// Build a letter with an allocated rectangle.
static inline Letter make_letter_at(size_t x, size_t y, size_t w, size_t h)
{
    Letter l;
    l.size = w * h;     // a solid black block
    l.gray = 0;
    l.rectangle = malloc(sizeof(Rect));
    l.rectangle->x = x;
    l.rectangle->y = y;
    l.rectangle->w = w;
    l.rectangle->h = h;
    return l;
}

static inline Letter make_letter(size_t w, size_t h)
{
    return make_letter_at(0, 0, w, h);
}

// The letters are sorted and filtered on the height of their rectangle.
static inline size_t height_of(Letter l)
{
    return l.rectangle->h;
}

// Build an allocated array of letters from (x, y) positions, all 4 x 6.
static inline Letter *make_letters(const size_t pos[][2], size_t n)
{
    Letter *letters = malloc(sizeof(Letter) * n);
    if (!letters)
        return NULL;
    for (size_t i = 0; i < n; i++)
        letters[i] = make_letter_at(pos[i][0], pos[i][1], 4, 6);
    return letters;
}

// A stray letter, then a grid of 3 x 2 letters far from it, in reading
// order. The pitch is 10 in x and 12 in y.
static inline Letter *make_fixture(void)
{
    static const size_t pos[FIXTURE_SIZE][2] = {
        {0, 0},
        {100, 0}, {110, 0}, {120, 0},
        {100, 12}, {110, 12}, {120, 12},
    };
    return make_letters(pos, FIXTURE_SIZE);
}

// Build groups by hand, without group_letters: the first sizes[0]
// letters go in the first group, the next sizes[1] in the second, etc.
// The letters are shared with the groups (free them with free_groups).
static inline Letter_Groups *build_groups(Letter *letters,
    const size_t *sizes, size_t nb_groups)
{
    Letter_Groups *head = NULL;
    Letter_Groups *tail = NULL;
    size_t next = 0;
    for (size_t g = 0; g < nb_groups; g++)
    {
        Letter_Groups *node = calloc(1, sizeof(Letter_Groups));
        if (!node)
            return NULL;
        for (size_t i = 0; i < sizes[g]; i++)
            node->group = append_letter(node->group, letters[next++]);
        if (tail)
            tail->next = node;
        else
            head = node;
        tail = node;
    }
    return head;
}

static inline void check_order(Letter *letters, const size_t expected[][2],
    size_t n)
{
    for (size_t i = 0; i < n; i++)
    {
        CHECK_EQ(letters[i].rectangle->x, expected[i][0]);
        CHECK_EQ(letters[i].rectangle->y, expected[i][1]);
    }
}

static inline size_t count_list(List_letters *list)
{
    size_t count = 0;
    for (; list; list = list->next)
        count++;
    return count;
}

static inline size_t count_all(Letter_Groups *groups)
{
    size_t count = 0;
    for (; groups; groups = groups->next)
        count += count_list(groups->group);
    return count;
}

#endif // LETTER_FIXTURES_H
