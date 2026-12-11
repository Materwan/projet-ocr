#include <processing/letter_grid.h>

Grid *build_grid(Letter_Groups *groups, size_t grid_index, size_t nb_letter)
{
    // Go to the group that represents the grid
    for (size_t i = 0; groups && i < grid_index; i++)
        groups = groups->next;
    if (!groups || !groups->group || !nb_letter) return NULL;

    // The width is the number of letters before x stops increasing
    size_t width = 1;
    for (List_letters *l = groups->group;
         l->next && l->letter.rectangle->x < l->next->letter.rectangle->x;
         l = l->next)
        width++;

    Grid *grid = calloc(1, sizeof(Grid));
    if (!grid) return NULL;
    grid->width = width;
    grid->height = nb_letter / width;

    // One row of rectangles per line (the rows are NULL until allocated,
    // so free_letter_grid can free a partial grid)
    grid->rectangles = calloc(grid->height, sizeof(Rect *));
    if (!grid->rectangles)
    {
        free(grid);
        return NULL;
    }
    for (size_t row = 0; row < grid->height; row++)
    {
        grid->rectangles[row] = malloc(sizeof(Rect) * grid->width);
        if (!grid->rectangles[row])
        {
            free_letter_grid(grid);
            return NULL;
        }
    }

    List_letters *list = groups->group;
    for (size_t row = 0; row < grid->height; row++)
    {
        for (size_t col = 0; col < grid->width; col++)
        {
            grid->rectangles[row][col] = *(list->letter.rectangle);
            list = list->next;
        }
    }
    return grid;
}

void free_letter_grid(Grid *grid)
{
    if (!grid) return;
    for (size_t row = 0; row < grid->height; row++)
        free(grid->rectangles[row]);
    free(grid->rectangles);
    free(grid);
}

// Copy the letters of the line starting at *current into word, and move
// *current past them. Returns the number of letters copied
static size_t regroup_word_by_line(List_letters **current,
    Rect *word,
    size_t max_len,
    size_t margin_line)
{
    size_t current_y = (*current)->letter.rectangle->y + margin_line;
    size_t len = 0;

    // Add letters in the list while it is on the same line
    while (*current
        && (*current)->letter.rectangle->y <= current_y
        && len < max_len)
    {
        word[len++] = *((*current)->letter.rectangle);
        *current = (*current)->next;
    }
    return len;
}

Words_to_Search *build_words_to_search(Letter_Groups *groups,
    size_t grid_index,
    size_t max_len,
    size_t margin_line)
{
    if (!groups || max_len <= 1) return NULL;

    Words_to_Search *words = calloc(1, sizeof(Words_to_Search));
    if (!words) return NULL;

    // Every word has at least one letter, so there are at most as many
    // words as letters outside the grid
    size_t capacity = 0;
    size_t index_group = 0;
    for (Letter_Groups *g = groups; g; g = g->next, index_group++)
        if (index_group != grid_index) capacity += count_letters(g->group);
    if (!capacity) return words;

    words->nb_words = capacity;
    words->len_word = malloc(sizeof(size_t) * capacity);
    words->rectangles = calloc(capacity, sizeof(Rect *));
    if (!words->len_word || !words->rectangles)
    {
        free_words_to_search(words);
        return NULL;
    }

    // Each group but the grid is a list of words, one word per line
    size_t count = 0;
    index_group = 0;
    for (Letter_Groups *g = groups; g; g = g->next, index_group++)
    {
        if (index_group == grid_index) continue;

        List_letters *current = g->group;
        while (current)
        {
            words->rectangles[count] = malloc(sizeof(Rect) * max_len);
            if (!words->rectangles[count])
            {
                free_words_to_search(words);
                return NULL;
            }
            words->len_word[count] = regroup_word_by_line(&current,
                words->rectangles[count], max_len, margin_line);
            count++;
        }
    }

    words->nb_words = count;
    return words;
}

void free_words_to_search(Words_to_Search *words)
{
    if (!words) return;
    if (words->rectangles)
        for (size_t i = 0; i < words->nb_words; i++)
            free(words->rectangles[i]);
    free(words->rectangles);
    free(words->len_word);
    free(words);
}
