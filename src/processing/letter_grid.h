#ifndef LETTER_GRID_H
#define LETTER_GRID_H

#include <processing/letter_groups.h>

// The grid and the words to search, extracted from the groups of letters.

typedef struct {
    size_t width;       // Number of columns
    size_t height;      // Number of rows
    Rect **rectangles;  // The rectangles of the letters, by row then column
    Image **images;     // The images of the letters
} Grid;

typedef struct Words_to_Search {
    size_t nb_words;
    size_t *len_word;       // Number of letters of each word
    Rect **rectangles;      // The rectangles of the letters of each word
} Words_to_Search;


/*
 *
 *      Function build_grid
 *
 *      Description: extract the grid from a group of letters. The width
 *                   of the grid is the number of letters at the start of
 *                   the group whose x is strictly increasing, and the
 *                   height is nb_letter / width. The rectangles are
 *                   copied, so the grid does not depend on the groups.
 *                   grid->images is set to NULL
 *
 *      Arguments:
 *          Letter_Groups * groups: the groups of letters
 *          size_t grid_index: the index of the group that is the grid
 *                             (see find_largest_group)
 *          size_t nb_letter: the number of letters in that group
 *
 *      Return:
 *          NULL: error
 *          Grid *: the grid (to free with free_letter_grid)
 *
 */
Grid *build_grid(Letter_Groups *groups, size_t grid_index, size_t nb_letter);


/*
 *
 *      Function build_words_to_search
 *
 *      Description: extract the words from all the groups but the grid.
 *                   A word is a line of a group, cut after max_len
 *                   letters. The rectangles are copied
 *
 *      Arguments:
 *          Letter_Groups * groups: the groups of letters
 *          size_t grid_index: the index of the group that is the grid
 *          size_t max_len: the maximal length of a word (at least 2)
 *          size_t margin_line: margin of error on y to be on the same line
 *
 *      Return:
 *          NULL: error
 *          Words_to_Search *: the words (to free with
 *                             free_words_to_search)
 *
 */
Words_to_Search *build_words_to_search(Letter_Groups *groups,
    size_t grid_index,
    size_t max_len,
    size_t margin_line);


/*
 *
 *      Function free_words_to_search
 *
 *      Description: free the words and their rectangles (NULL is accepted)
 *
 */
void free_words_to_search(Words_to_Search *words);


/*
 *
 *      Function free_letter_grid
 *
 *      Description: free the grid and its rectangles, not its images
 *                   (NULL is accepted)
 *
 */
void free_letter_grid(Grid *grid);

#endif // LETTER_GRID_H
