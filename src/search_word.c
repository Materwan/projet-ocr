#include "../include/search_word.h"
#include <stdbool.h>
#include <string.h>
#include <ctype.h>

typedef struct {
    int dx;
    int dy;
} Direction;

static const Direction directions[] = {
    {-1, -1}, {-1, 0}, {-1, 1},
    { 0, -1},          { 0, 1},
    { 1, -1}, { 1, 0}, { 1, 1},
};

#define DIRECTION_COUNT (sizeof(directions) / sizeof(directions[0]))

// Returns true if any row has a different length than the first one
static bool has_uneven_rows(char **grid, size_t row_count)
{
    for (size_t i = 1; i < row_count; i++)
    {
        if (strlen(grid[i]) != strlen(grid[0]))
            return true;
    }
    return false;
}

// Returns the uppercase version of c
static char to_upper(char c)
{
    return (char) toupper((unsigned char) c);
}

Search_result search_word(char **grid, size_t row_count, char *word)
{
    if (grid == NULL || row_count == 0 || word == NULL || strlen(word) == 0)
        return (Search_result){STATUS_ERROR, "invalid_arguments", {0, 0, 0, 0}};
    if (has_uneven_rows(grid, row_count))
        return (Search_result){STATUS_ERROR, "uneven_rows", {0, 0, 0, 0}};
    size_t column_count = strlen(grid[0]);
    size_t word_len = strlen(word);
    long rows = (long) row_count;
    long cols = (long) column_count;
    for (size_t i = 0; i < row_count; i++)
    {
        for (size_t j = 0; j < column_count; j++)
        {
            if (to_upper(grid[i][j]) == to_upper(word[0]))
            {
                for (size_t z = 0; z < DIRECTION_COUNT; z++)
                {
                    size_t word_pos = 1;
                    // Current position while walking in direction z
                    long ii = i;
                    long jj = j;
                    while (word_pos < word_len)
                    {
                        ii += directions[z].dy;
                        jj += directions[z].dx;
                        if (ii < 0 || jj < 0 || ii >= rows || jj >= cols)
                            break;
                        if (to_upper(grid[ii][jj]) != to_upper(word[word_pos]))
                            break;
                        word_pos++;
                    }
                    if (word_pos == word_len)
                        return (Search_result){STATUS_FOUND, NULL,
                            {j, i, jj, ii}};
                }
            }
        }
    }
    return (Search_result){STATUS_NOT_FOUND, NULL, {0, 0, 0, 0}};
}
