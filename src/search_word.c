#include "../include/search_word.h"

/*
 *
 *      Function search_word
 * 
 *      Description: Search for a word in the grid
 *
 *      Arguments:
 *          grid: Pointer to the grid
 *          grid_size: Size of the grid
 *          word: The word to search for
 * 
 *      Return:
 *         Search_result: The result of the search  
 *          
 */

Search_result search_word(char **grid, int grid_size, char *word)
{
    if (grid == NULL || grid_size <= 0 || word == NULL)
    {
        return (Search_result){STATUS_ERROR, "error", {0, 0, 0, 0}};
    }
    return (Search_result){STATUS_NOT_FOUND, "search_word", {0, 0, 0, 0}};
}