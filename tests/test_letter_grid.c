// tests/test_letter_grid.c: grid and words to search
#include <processing/letter_grid.h>
#include "check.h"
#include "letter_fixtures.h"

// ----------------------------------------------------------------------------
// build_grid
// ----------------------------------------------------------------------------
int test_grid_invalid(void) {
    CHECK(!build_grid(NULL, 0, 0));

    // a group node without any letter
    Letter_Groups *empty = calloc(1, sizeof(Letter_Groups));
    CHECK(empty);
    if (empty)
    {
        CHECK(!build_grid(empty, 0, 0));
        free(empty);
    }

    // the index of the group is out of range
    static const size_t pos[2][2] = { {0, 0}, {10, 0} };
    static const size_t sizes[1] = { 2 };
    Letter *letters = make_letters(pos, 2);
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 1);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, 2);
        return 1;
    }
    CHECK(!build_grid(groups, 3, 2));

    free_groups(groups, letters, 2);
    return 0;
}

int test_grid(void) {
    // the stray letter is alone in the first group, the grid is the second
    static const size_t sizes[2] = { 1, 6 };
    Letter *letters = make_fixture();
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 2);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, FIXTURE_SIZE);
        return 1;
    }

    size_t nb = 0;
    size_t index = find_largest_group(groups, &nb);
    CHECK_EQ(index, 1);
    CHECK_EQ(nb, 6);

    Grid *grid = build_grid(groups, index, nb);

    // the rectangles are copied: the grid survives the groups
    free_groups(groups, letters, FIXTURE_SIZE);

    CHECK(grid);
    if (grid)
    {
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
        free_letter_grid(grid);
    }
    return 0;
}

int test_grid_single_letter(void) {
    static const size_t pos[1][2] = { {3, 4} };
    static const size_t sizes[1] = { 1 };
    Letter *letters = make_letters(pos, 1);
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 1);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, 1);
        return 1;
    }

    Grid *grid = build_grid(groups, 0, 1);
    CHECK(grid);
    if (grid)
    {
        CHECK_EQ(grid->width, 1);
        CHECK_EQ(grid->height, 1);
        CHECK_EQ(grid->rectangles[0][0].x, 3);
        CHECK_EQ(grid->rectangles[0][0].y, 4);
        free_letter_grid(grid);
    }

    free_groups(groups, letters, 1);
    return 0;
}

int test_grid_single_column(void) {
    // same x everywhere: x never increases, so the width is 1
    static const size_t pos[3][2] = { {5, 0}, {5, 12}, {5, 24} };
    static const size_t sizes[1] = { 3 };
    Letter *letters = make_letters(pos, 3);
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 1);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, 3);
        return 1;
    }

    Grid *grid = build_grid(groups, 0, 3);
    CHECK(grid);
    if (grid)
    {
        CHECK_EQ(grid->width, 1);
        CHECK_EQ(grid->height, 3);
        if (grid->width == 1 && grid->height == 3)
            CHECK_EQ(grid->rectangles[2][0].y, 24);
        free_letter_grid(grid);
    }

    free_groups(groups, letters, 3);
    return 0;
}

int test_grid_incomplete_line(void) {
    // 7 letters for a width of 3: the last line is not complete, the
    // extra letter is ignored (height = 7 / 3 = 2)
    static const size_t pos[7][2] = {
        {100, 0}, {110, 0}, {120, 0},
        {100, 12}, {110, 12}, {120, 12},
        {100, 24},
    };
    static const size_t sizes[1] = { 7 };
    Letter *letters = make_letters(pos, 7);
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 1);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, 7);
        return 1;
    }

    Grid *grid = build_grid(groups, 0, 7);
    CHECK(grid);
    if (grid)
    {
        CHECK_EQ(grid->width, 3);
        CHECK_EQ(grid->height, 2);
        free_letter_grid(grid);
    }

    free_groups(groups, letters, 7);
    return 0;
}

int test_free_grid_null(void) {
    free_letter_grid(NULL);
    free_words_to_search(NULL);
    return 0;
}

// Words are the letters outside the grid, one word per line:
// 3 letters at y = 0 and 2 letters at y = 30, then the grid of the fixture.
static Letter_Groups *make_words_groups(Letter **letters) {
    static const size_t pos[11][2] = {
        {0, 0}, {10, 0}, {20, 0}, {0, 30}, {10, 30},
        {100, 0}, {110, 0}, {120, 0}, {100, 12}, {110, 12}, {120, 12},
    };
    static const size_t sizes[2] = { 5, 6 };
    *letters = make_letters(pos, 11);
    if (!*letters)
        return NULL;
    Letter_Groups *groups = build_groups(*letters, sizes, 2);
    if (!groups)
        free_letters(*letters, 11);
    return groups;
}

int test_words(void) {
    Letter *letters;
    Letter_Groups *groups = make_words_groups(&letters);
    CHECK(groups);
    if (!groups)
        return 1;

    Words_to_Search *words = build_words_to_search(groups, 1, 3, 3);
    CHECK(words);
    if (words)
    {
        CHECK_EQ(words->nb_words, 2);
        if (words->nb_words == 2)
        {
            CHECK_EQ(words->len_word[0], 3);
            CHECK_EQ(words->len_word[1], 2);
            CHECK_EQ(words->rectangles[0][2].x, 20);
            CHECK_EQ(words->rectangles[1][1].x, 10);
            CHECK_EQ(words->rectangles[1][1].y, 30);
        }
        free_words_to_search(words);
    }

    free_groups(groups, letters, 11);
    return 0;
}

int test_words_cut(void) {
    // a line longer than max_len is cut: 3 + 2 letters -> 2 + 1 + 2
    Letter *letters;
    Letter_Groups *groups = make_words_groups(&letters);
    CHECK(groups);
    if (!groups)
        return 1;

    Words_to_Search *words = build_words_to_search(groups, 1, 2, 3);
    CHECK(words);
    if (words)
    {
        CHECK_EQ(words->nb_words, 3);
        if (words->nb_words == 3)
        {
            CHECK_EQ(words->len_word[0], 2);
            CHECK_EQ(words->len_word[1], 1);
            CHECK_EQ(words->len_word[2], 2);
        }
        free_words_to_search(words);
    }

    free_groups(groups, letters, 11);
    return 0;
}

int test_words_none(void) {
    // the grid is the only group: no word, but not an error
    static const size_t sizes[1] = { FIXTURE_SIZE };
    Letter *letters = make_fixture();
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 1);
    CHECK(groups);
    if (!groups)
    {
        free_letters(letters, FIXTURE_SIZE);
        return 1;
    }

    Words_to_Search *words = build_words_to_search(groups, 0, 3, 3);
    CHECK(words);
    if (words)
    {
        CHECK_EQ(words->nb_words, 0);
        free_words_to_search(words);
    }

    free_groups(groups, letters, FIXTURE_SIZE);
    return 0;
}

int test_words_invalid(void) {
    CHECK(!build_words_to_search(NULL, 0, 3, 3));

    static const size_t sizes[1] = { FIXTURE_SIZE };
    Letter *letters = make_fixture();
    CHECK(letters);
    if (!letters)
        return 1;
    Letter_Groups *groups = build_groups(letters, sizes, 1);
    CHECK(groups);
    if (groups)
    {
        // a word needs at least 2 letters of room
        CHECK(!build_words_to_search(groups, 0, 1, 3));
        free_groups(groups, letters, FIXTURE_SIZE);
    }
    else
        free_letters(letters, FIXTURE_SIZE);
    return 0;
}

int main(void) {
    test_grid_invalid();
    test_grid();
    test_grid_single_letter();
    test_grid_single_column();
    test_grid_incomplete_line();
    test_free_grid_null();
    test_words();
    test_words_cut();
    test_words_none();
    test_words_invalid();
    printf(check_failures ? "letter_grid tests FAILED\n"
                          : "letter_grid tests passed\n");
    return CHECK_SUMMARY();
}
