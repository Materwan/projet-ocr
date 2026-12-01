#ifndef SOLVER_H
#define SOLVER_H

#include <solver/search_word.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 *
 *      Function free_grid
 *
 *      Description: Free the memory allocated for the grid
 *
 *      Arguments:
 *          grid: Pointer to the grid
 *          row_count: Number of rows in the grid
 *
 *      Return:
 *          None
 */
void free_grid(char **grid, size_t row_count);

/*
 *
 *      Function solver
 *
 *      Description: Search for a word in the grid stored in a file
 *                   and print its coordinates
 *
 *      Arguments:
 *          file_path: Path to the file containing the grid
 *          word: The word to search for
 *
 *      Return:
 *          0: ok
 *          1: word not found
 *          3: file is empty
 *          4: file does not exist
 *          5: invalid grid or word
 *          9: memory allocation failed
 *
 */
int solver(char *file_path, char *word);

#endif