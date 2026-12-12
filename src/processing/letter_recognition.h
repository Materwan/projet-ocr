#ifndef TRANSFORM_H
#define TRANSFORM_H

#include <processing/letter_grid.h>
#include <processing/crop.h>
#include <ai/model.h>


/*
 *
 *      Function load_general_model
 *
 *      Description: load the model use for letter recognition
 *
 *      Arguments:
 *          file_path: path to the file containing the model data
 *
 *      Return:
 *          0: if success
 *          -1: if the model is already defined
 *          1: if fail
 *
 */
int load_general_model(const char *file_path);

/*
 *
 *      Function free_general_model
 *
 *      Description: free the model use for letter recognition
 *
 */
void free_general_model(void);

/*
 *
 *      Function save_letters
 *
 *      Description: save every detected letter as an image in folder:
 *                   grid_<row>_<col>.png and word_<word>_<letter>.png
 *
 *      Arguments:
 *          image: the general image (binary_pixels must be set)
 *          grid: the grid of rectangles containing the letter
 *          words: the rectangles of the words to search
 *          folder: folder to write in, created if needed (its parent
 *                  must exist)
 *
 *      Return:
 *          0: on success
 *          1: on error
 *
 */
int save_letters(const Image *image, const Grid *grid,
    const Words_to_Search *words, const char *folder);

/*
 *
 *      Function letter_recognition
 *
 *      Description: recognize every letter on the grid and return as matrix
 *
 *      Arguments:
 *          image: the general image
 *          grid: the grid of rectangles containing the letter
 *          words: the rectangles of the words to search
 *          grid_letters: the grid to fill
 *          words_letters: the words to fill
 *
 *      Return:
 *          0: on success
 *          1: on error
 *
 */
int letter_recognition(
    Image *image,
    Grid *grid,
    Words_to_Search *words,
    char ***grid_letters,
    char ***words_letters
);

#endif