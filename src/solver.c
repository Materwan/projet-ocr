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
 *          grid_size: Size of the grid
 * 
 *      Return:
 *          None
 */

void free_grid(char **grid, size_t grid_size)
{
    for (size_t i = 0; i < grid_size; i++)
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
 *          3: file does not contain only capital letters
 *          4: file does not exist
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
    size_t grid_size = 0;
    grid = malloc(sizeof(char *) * 1);
    if (grid == NULL)
    {
        // Memory allocation failed
        printf("error: malloc failed\n");
        fclose(file);
        return 9;
    }
    grid[grid_size] = NULL;
    grid_size++;
    char *line = NULL;
    size_t len = 0;
    ssize_t line_len = 0;
    while ((line_len = getline(&line, &len, file)) != -1)
    {
        if (line_len > 0 && line[line_len - 1] == '\n')
        {
            line[line_len -1] = '\0';
        }
        if (strlen(line) == 0)
        {
            continue;
        }
        char **temp = realloc(grid, (grid_size + 1) * sizeof(char *));
        if (temp == NULL)
        {
            // Memory allocation failed
            printf("error: realloc failed\n");
            free(line);
            fclose(file);
            free_grid(grid, grid_size);
            return 9;
        }
        grid = temp;
		grid[grid_size - 1] = strdup(line);
        if (grid[grid_size - 1] == NULL)
        {
            // Memory allocation failed
            printf("error: strdup failed\n");
            free(line);
            fclose(file);
            free_grid(grid, grid_size - 1);
            return 9;
        }
        grid[grid_size] = NULL;
        grid_size++;
    }
    // for (size_t i = 0; i < grid_size - 1; i++)
    // {
    //     printf("'%s'\n", grid[i]);
    // }
    // Call of the search_word function
    Search_result res = search_word(grid, grid_size, argv[2]);
    if (res.status == STATUS_NOT_FOUND || res.status == STATUS_ERROR)
    {
        printf("Not found\n");
    }
    else
    {
        printf("(%d,%d)", res.coordinates.x_0, res.coordinates.y_0);
		printf("(%d,%d)\n", res.coordinates.x_1, res.coordinates.y_1);
    }
    free_grid(grid, grid_size - 1);
    free(line);
    fclose(file);
    return 0;
}