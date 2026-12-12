// tests/test_workflow.c: the whole chain, from the image to the words
#include <processing/workflow.h>
#include "check.h"
#include "letter_fixtures.h"

// 3 columns x 2 lines of 6 x 10 blocks (pitch 12 and 18), and two blocks far
// on the right: the first word.
static Image *make_workflow_image(int with_word) {
    Image *img = make_blank_image(36, 160);
    if (!img)
        return NULL;
    for (size_t line = 0; line < 2; line++)
        for (size_t col = 0; col < 3; col++)
            fill_block(img, col * 12, line * 18, 6, 10);
    if (with_word)
    {
        fill_block(img, 120, 0, 6, 10);
        fill_block(img, 132, 0, 6, 10);
    }
    return img;
}

int test_workflow_grid(void) {
    Image *img = make_workflow_image(0);
    CHECK(img);
    if (!img)
        return 1;

    Grid *grid;
    Words_to_Search *words;
    size_t nb_letter = 0;
    CHECK_EQ(workflow(img, &grid, &words, 4, 200, &nb_letter), 1);
    CHECK_EQ(nb_letter, 6);
    if (grid && words)
    {
        CHECK_EQ(grid->width, 3);
        CHECK_EQ(grid->height, 2);
        CHECK_EQ(grid->rectangles[1][2].x, 24);
        CHECK_EQ(grid->rectangles[1][2].y, 18);
        CHECK_EQ(words->nb_words, 0);
    }

    free_letter_grid(grid);
    free_words_to_search(words);
    free_image(img);
    return 0;
}

int test_workflow_words(void) {
    Image *img = make_workflow_image(1);
    CHECK(img);
    if (!img)
        return 1;

    Grid *grid;
    Words_to_Search *words;
    size_t nb_letter = 0;
    CHECK_EQ(workflow(img, &grid, &words, 4, 200, &nb_letter), 1);
    CHECK_EQ(nb_letter, 6);
    if (grid && words)
    {
        CHECK_EQ(grid->width, 3);
        CHECK_EQ(grid->height, 2);
        CHECK_EQ(words->nb_words, 1);
        if (words->nb_words == 1)
        {
            CHECK_EQ(words->len_word[0], 2);
            CHECK_EQ(words->rectangles[0][0].x, 120);
            CHECK_EQ(words->rectangles[0][1].x, 132);
        }
    }

    free_letter_grid(grid);
    free_words_to_search(words);
    free_image(img);
    return 0;
}

int test_workflow_fail(void) {
    Grid *grid;
    Words_to_Search *words;
    size_t nb_letter = 0;

    CHECK_EQ(workflow(NULL, &grid, &words, 4, 200, &nb_letter), 0);
    CHECK(!grid);
    CHECK(!words);

    // nothing to find in a blank image
    Image *img = make_blank_image(10, 10);
    CHECK(img);
    if (img)
    {
        CHECK_EQ(workflow(img, &grid, &words, 4, 200, &nb_letter), 0);
        CHECK(!grid);
        CHECK(!words);
        free_image(img);
    }
    return 0;
}

int main(void) {
    test_workflow_grid();
    test_workflow_words();
    test_workflow_fail();
    printf(check_failures ? "workflow tests FAILED\n"
                          : "workflow tests passed\n");
    return CHECK_SUMMARY();
}
