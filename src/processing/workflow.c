#include <processing/workflow.h>

int workflow(Image *image,
    Grid **grid,
    Words_to_Search **words,
    size_t margin_line,
    size_t percent_distance,
    size_t *nb_letter)
{
    *grid = NULL;
    *words = NULL;

    size_t size = 0;
    Letter *letters = find_letters(image, &size);
    if (!letters) return 0;
    filter_by_height(&letters, &size);
    if (split_touching_letters(image, &letters, &size))
    {
        free_letters(letters, size);
        return 0;
    }

    Letter_Groups *groups = group_letters(letters,
        size,
        margin_line,
        percent_distance);
    if (!groups) return 0;
    size_t grid_index = find_largest_group(groups, nb_letter);
    *grid = build_grid(groups, grid_index, *nb_letter);
    if (!*grid)
    {
        free_groups(groups, letters, size);
        return 0;
    }

    // A word fits in the grid, so it is at most as long as the grid's
    // largest side
    size_t max_len = (*grid)->width > (*grid)->height
        ? (*grid)->width : (*grid)->height;
    *words = build_words_to_search(groups, grid_index, max_len, margin_line);
    free_groups(groups, letters, size);
    if (!*words)
    {
        free_letter_grid(*grid);
        *grid = NULL;
        return 0;
    }
    return 1;
}
