#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/search_word.h"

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

void free_grid(char **grid, size_t row_count)
{
    for (size_t i = 0; i < row_count; i++)
    {
        free(grid[i]);
    }
    free(grid);
}

/*
 *
 *      Function main
 *
 *      Description: Main function for the solver
 *
 *      Arguments:
 *          argc: Number of command-line arguments
 *          argv: Array of command-line arguments
 *
 *      Return:
 *          0: ok
 *          1: word not found
 *          2: missing argument(s)
 *          3: file is empty
 *          4: file does not exist
 *          5: invalid grid or word
 *          9: memory allocation failed
 *
 */

int main(int argc, char **argv)
{
    // Missing argument(s)
    if (argc < 3)
    {
        printf("error: missing argument(s). %s <file> <word>\n", argv[0]);
        return 2;
    }
    FILE *file = fopen(argv[1], "r");
    // File does not exist
    if (file == NULL)
    {
        printf("error: file does not exist: %s\n", argv[1]);
        return 4;
    }
    char **grid = NULL;
    size_t row_count = 0;
    char *line = NULL;
    size_t len = 0;
    ssize_t line_len = 0;
    while ((line_len = getline(&line, &len, file)) != -1)
    {
        if (line_len > 0 && line[line_len - 1] == '\n')
            line[--line_len] = '\0';
        if (line_len > 0 && line[line_len - 1] == '\r')
            line[--line_len] = '\0';
        if (strlen(line) == 0)
            continue;
        char **temp = realloc(grid, (row_count + 1) * sizeof(char *));
        if (temp == NULL)
        {
            // Memory allocation failed
            printf("error: realloc failed\n");
            free(line);
            fclose(file);
            free_grid(grid, row_count);
            return 9;
        }
        grid = temp;
        grid[row_count] = strdup(line);
        if (grid[row_count] == NULL)
        {
            // Memory allocation failed
            printf("error: strdup failed\n");
            free(line);
            fclose(file);
            free_grid(grid, row_count);
            return 9;
        }
        row_count++;
    }
    free(line);
    fclose(file);
    // File is empty
    if (grid == NULL)
    {
        printf("error: file is empty\n");
        free_grid(grid, row_count);
        return 3;
    }
    // Call of the search_word function
    Search_result res = search_word(grid, row_count, argv[2]);
    if (res.status == STATUS_ERROR)
    {
        printf("error: %s\n", res.error_message);
        free_grid(grid, row_count);
        return 5;
    }
    if (res.status == STATUS_NOT_FOUND)
    {
        printf("Not found\n");
        free_grid(grid, row_count);
        return 1;
    }
    printf("(%d,%d)", res.coordinates.x_0, res.coordinates.y_0);
    printf("(%d,%d)\n", res.coordinates.x_1, res.coordinates.y_1);
    free_grid(grid, row_count);
    return 0;
}
