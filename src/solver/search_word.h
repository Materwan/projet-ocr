#ifndef SEARCH_WORD_H
#define SEARCH_WORD_H

#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>

typedef enum {STATUS_FOUND, STATUS_NOT_FOUND, STATUS_ERROR} Status;

typedef struct {
        int x_0, y_0;
        int x_1, y_1;
} Coordinates;

typedef struct {
        Status status;
        // error_message is NULL unless status is STATUS_ERROR
        const char *error_message;
        Coordinates coordinates;
} Search_result;

/*
 *
 *      Function search_word
 *
 *      Description: Search for a word in the grid
 *
 *      Arguments:
 *          grid: Pointer to the grid
 *          row_count: Number of rows in the grid
 *          word: The word to search for
 *
 *      Return:
 *         Search_result: The result of the search
 *
 */
Search_result search_word(char **grid, size_t row_count, char *word);

#endif // SEARCH_WORD_H
