#ifndef SEARCH_WORD_H
#define SEARCH_WORD_H
#include <stddef.h>

typedef enum {STATUS_FOUND, STATUS_NOT_FOUND, STATUS_ERROR} Status;

typedef struct {
        int x_0, y_0;
        int x_1, y_1;
} Coordinates;

typedef struct {
        Status status;
        char *method;
        Coordinates coordinates;
} Search_result;

Search_result search_word(char **grid, int grid_size, char *word);

#endif // SEARCH_WORD_H