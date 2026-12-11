#ifndef WORKFLOW_H
#define WORKFLOW_H

#include <processing/letter_grid.h>

// The whole chain: letters -> groups -> grid and words.


/*
 *
 *      Function workflow
 *
 *      Description: find the grid and the words to search in an image
 *
 *      Arguments:
 *          Image * image: the binarized image
 *          Grid ** grid: output, the grid (free it with free_letter_grid)
 *          Words_to_Search ** words: output, the words (free it with
 *                                    free_words_to_search)
 *          size_t margin_filter: margin on the height of the letters
 *                                (see filter_by_height)
 *          size_t margin_line: margin on y to be on the same line
 *          size_t percent_distance: see group_letters
 *          size_t * nb_letter: output, the number of letters of the grid
 *
 *      Return:
 *          1: success, *grid and *words are set
 *          0: error, *grid and *words are NULL
 *
 */
int workflow(Image *image,
    Grid **grid,
    Words_to_Search **words,
    size_t margin_filter,
    size_t margin_line,
    size_t percent_distance,
    size_t *nb_letter);

#endif // WORKFLOW_H
