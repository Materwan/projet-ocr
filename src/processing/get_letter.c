#include <processing/get_letter.h>

static size_t flood_fill(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect *rect)
{
    if (x >= height|| y >= width || !pixels[width * x + y].black ) return 0;

    pixels[width * x + y].black = 0; // Change the black pixel in white
    size_t size = 1;

    // Take the minimum size for the rect to fit all the composent
    if (y < rect->y) rect->y = y;
    else if (y > rect->h) rect->h = y;
    if (x > rect->w) rect->w = x;

    // Look for all connecting pixel
    if (y)
    {
        if (x)
        {
            size += flood_fill(pixels,
                x - 1,
                y - 1,
                height,
                width,
                rect);
        }
        size += flood_fill(pixels, x, y - 1, height, width, rect)
             + flood_fill(pixels, x + 1, y - 1, height, width, rect);
    }

    if (x) size += flood_fill(pixels, x - 1, y, height, width, rect)
                + flood_fill(pixels, x - 1, y + 1, height, width, rect);

    size += flood_fill(pixels, x, y + 1, height, width, rect)
         + flood_fill(pixels, x + 1, y, height, width, rect)
         + flood_fill(pixels, x + 1, y + 1, height, width, rect);

    return size;
}

size_t component_bbox(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect **rect)
{

    // Initialisation of the rect
    * rect = malloc(sizeof(Rect));

    (*rect)->x = x;
    (*rect)->y = y;
    (*rect)->w = x;
    (*rect)->h = y;

    size_t size = flood_fill(pixels, x, y, height, width, *rect);

    // Calculation of witdh and height
    (*rect)->w = (*rect)->w - (*rect)->x;
    (*rect)->h = (*rect)->h - (*rect)->y;

    Rect r = **rect;
    (*rect)->x = r.y;
    (*rect)->y = r.x;
    (*rect)->w = r.h;
    (*rect)->h = r.w;

    return size;
}

Letter * find_letters(Image * image, size_t * size)
{
    if (!size || !image || !image->binary_pixels) return NULL;

    size_t size_image = image->height * image->width;
    Letter * letters = malloc(sizeof(Letter) * (size_image / 2 + 1));
    if (!letters) return NULL;

    // Copie of all the pixel to modifie them later
    BinaryPixel * pixels = malloc(sizeof(BinaryPixel) * size_image);
    if (!pixels) {free(letters); return NULL;}
    memcpy(pixels, image->binary_pixels, sizeof(BinaryPixel) * size_image);

    size_t count = 0;
    Rect *rect;
    size_t nb_black;

    // Do for each line
    for (size_t x = 0; x < image->height; x++)
    {
        // Search black composent in the line
        for (size_t y = 0; y < image->width; y++)
        {
            // Create a rect for each new composent
            if (pixels[image->width * x + y].black &&
                (nb_black = component_bbox(pixels,
                    x,
                    y,
                    image->height,
                    image->width,
                    &rect)))
            {
                letters[count].size = nb_black;
                letters[count].rectangle = rect;
                count++;
            }
        }
    }

    free(pixels);
    *size = count;

    // Resize the list of composent
    if (count)
    {
        Letter * tmp = realloc(letters, sizeof(Letter) * count);
        if (tmp) letters = tmp;
    }
    return letters;
}

static int comp_rect(const void *a, const void *b)
{
    Letter * a_bis = (Letter *)a;
    Letter * b_bis = (Letter *)b;

    // Compare the height of two composents
    if (a_bis->rectangle->h > b_bis->rectangle->h)
        return 1;
    if (a_bis->rectangle->h < b_bis->rectangle->h)
        return -1;
    return 0;
}

void sort_by_area(Letter * letters, size_t size)
{
    if (!letters || !size) return;

    qsort(letters, size, sizeof(Letter), comp_rect); // Sort by height
}

void filter_by_area(Letter ** letters, size_t *size, size_t margin)
{
    if (!letters || !*letters || !size || !(*size)) return;

    sort_by_area(*letters, *size);

    // Calculation of the max and min of the acceptation between two rect
    size_t new_size = *size;
    size_t median = (*letters)[*size/2].rectangle->h;

    size_t max = median + margin;
    size_t mini = 3;
    if (margin + 3 < median) mini = median - margin;

    size_t ind_min = 0;
    size_t ind_max = *size - 1;

    // Delete the letters with a height to
    // different to the height of the letter median
    while ((*letters)[ind_min].rectangle->h < mini)
        ind_min++;

    while ((*letters)[ind_max].rectangle->h > max)
        ind_max--;

    new_size = ind_max - ind_min + 1;

    for (size_t i = 0; i < ind_min; i++)
        free((*letters)[i].rectangle);

    for (size_t i = ind_max + 1; i < *size; i++)
        free((*letters)[i].rectangle);

    for (size_t i = 0; i < new_size; i++)
        (*letters)[i] = (*letters)[i + ind_min];

    // Resize the list of letters
    if (new_size)
    {
        Letter * tmp = realloc((*letters), sizeof(Letter) * new_size);
        if (tmp) (*letters) = tmp;
        *size = new_size;
    }
}

static size_t sort_margin; // A margin of acceptation

static int comp_position(const void *a, const void *b)
{
    Letter *a_bis = (Letter *)a;
    Letter *b_bis = (Letter *)b;

    // Compare the distance of two letters, the y is more impotant than the x
    size_t distance = a_bis->rectangle->y - b_bis->rectangle->y;
    if (a_bis->rectangle->y < b_bis->rectangle->y)
        distance = b_bis->rectangle->y - a_bis->rectangle->y;
    if (distance > sort_margin)
    {
        if (a_bis->rectangle->y < b_bis->rectangle->y)
            return -1;
        return 1;
    }
    if (a_bis->rectangle->x < b_bis->rectangle->x)
        return -1;
    if (a_bis->rectangle->x > b_bis->rectangle->x)
        return 1;
    return 0;
}

void order_by_position(Letter * letters, size_t size, size_t margin)
{
    if (!letters || !size) return;
    sort_margin = margin;// A margin of acceptation
    qsort(letters, size, sizeof(Letter), comp_position); // Sort by position
}

List_letters * add_to_group(List_letters *list, Letter letter)
{
    // Create a new element of the list
    List_letters *new = malloc(sizeof(List_letters));
    if (!new) return NULL;
    new->letter = letter;
    new->next = NULL;
    new->last = new;

    // The new element is place at the tail of the list
    if (!list) return new;

    list->last->next = new;
    list->last = new;
    return list; // Return the new list, because the head can move
}

static int is_close(Letter a,
    Letter b,
    size_t distance_max)
{
    // Verifie if a letter is close to
    // the right/down/down right of another letter
    size_t max_coord = b.rectangle->h;
    if (b.rectangle->h < b.rectangle->w)
        max_coord = b.rectangle->w;
    if (a.rectangle->x + distance_max
        >= b.rectangle->x && a.rectangle->y
        + distance_max >= b.rectangle->y
        && a.rectangle->x <= b.rectangle->x + max_coord
        && a.rectangle->y <= b.rectangle->y + max_coord)
        return 1;
    return 0;
}

Letter_Groups * get_groups_letters(Letter * letters,
    size_t size,
    size_t margin,
    size_t percent)
{
    if (!letters || !size) return NULL;

    // Initialisation of a acceptation distance between two letters
    size_t distance_max = (letters[size/2].rectangle->h
        * (100 + percent)) / 100 + 1;

    if (distance_max < (letters[size/2].rectangle->w
        * (100 + percent)) / 100 + 1)
        distance_max = (letters[size/2].rectangle->w
        * (100 + percent)) / 100 + 1;

    order_by_position(letters, size, margin);

    // Initialisation of the first group with the first letter
    Letter_Groups *head = malloc(sizeof(Letter_Groups));
    if (!head) return NULL;
    head->group = add_to_group(NULL, *letters);
    head->next = NULL;
    if (!head->group)
    {
        free_groups(head, letters, size);
        return NULL;
    }

    size_t count = 1;
    Letter_Groups *search;
    Letter_Groups *tail;
    List_letters *temp;

    // Add all letters to a group
    while (count < size)
    {
        search = head;
        temp = NULL;

        // Search in which group the letter will be put
        while (search && !temp)
        {
            temp = search->group;

            // Search if the letter is close to an other one in the group
            while (temp && !is_close(temp->letter,
                letters[count],
                distance_max))
                temp = temp->next;
            if (!temp)
            {
                tail = search;
                search = search->next;
            }
        }

        // Add the letter to the current group if the letter is close to it
        if (search)
        {
            temp = add_to_group(search->group, letters[count]);
            if (!temp)
            {
                free_groups(head, letters, size);
                return NULL;
            }
            search->group = temp;
        }

        // Create an other group if the letter is not close to any groups
        else
        {
            tail->next = malloc(sizeof(Letter_Groups));
            if (!tail->next)
            {
                free_groups(head, letters, size);
                return NULL;
            }
            tail->next->group = add_to_group(NULL, letters[count]);
            tail->next->next = NULL;
            if (!tail->next->group)
            {
                free_groups(head, letters, size);
                return NULL;
            }
        }
        count++;
    }
    return head;
}

size_t get_group_max_size(Letter_Groups * groups, size_t *nb_letter)
{
    size_t count_index = 0;
    size_t count;
    *nb_letter = 0;
    size_t grid_index = 0;
    Letter_Groups *parcour = groups;
    List_letters *list;

    // Search for the groups with the most of element
    while (parcour)
    {
        count = 0;
        list = parcour->group;
        while (list)
        {
            count++;
            list = list->next;
        }
        if (*nb_letter < count)
        {
            *nb_letter = count;
            grid_index = count_index;
        }
        count_index++;
        parcour = parcour->next;
    }
    return grid_index;
}

Grid * get_grid(Letter_Groups * groups, size_t grid_index, size_t nb_letter)
{
    if (!groups || !groups->group) return NULL;

    // Go to the group that represent the grid
    for (size_t i = 0; i < grid_index; i++)
    {
        groups = groups->next;
        if (!groups) return NULL;
    }

    Grid *grid = malloc(sizeof(Grid));
    if (!grid) return NULL;

    grid->images = NULL;
    size_t count = 1;
    List_letters *list = groups->group;
    List_letters *list_tmp = list->next;

    // Count the number of column
    while (list_tmp && list->letter.rectangle->x
           < list_tmp->letter.rectangle->x)
    {
        list = list_tmp;
        list_tmp = list_tmp->next;
        count++;
    }

    grid->width = count;
    grid->height = nb_letter / grid->width; // Calculate the number of line

    // Allocation of all rect in the grid
    grid->rectangles = malloc(sizeof(Rect *) * grid->height);
    if (!grid->rectangles)
    {
        free(grid);
        return NULL;
    }
    for (size_t i = 0; i < grid->height; i++)
    {
        grid->rectangles[i] = malloc(sizeof(Rect) * grid->width);
        if (!grid->rectangles[i])
        {
            for (size_t bis = 0; bis < i ;bis++)
                free(grid->rectangles[bis]);
            free(grid->rectangles);
            free(grid);
            return NULL;
        }
    }

    // Fill the grid rect
    list = groups->group;
    for (size_t y = 0; y < grid->height; y++)
    {
        for (size_t x = 0; x < grid->width; x++)
        {
            grid->rectangles[y][x] = *(list->letter.rectangle);
            list = list->next;
        }
    }
    return grid;
}

static size_t regroup_word_by_line(Words_to_Search *words,
    List_letters **current,
    size_t count,
    size_t current_y,
    size_t max_len)
{
    // Create a new list of letter
    words->rectangles[count] = malloc(sizeof(Rect) * max_len);
    if (!words->rectangles[count]) {free_word_to_search(words); return NULL;}
    size_t len = 0;

    // Add letters in the list while it is on the same line
    while (*current
        && *(current)->letter->rectangle.y <= current_y
        && len < max_len)
    {
        words->rectangles[count][len] = *(*(current)->letter->rectangle);
        *current = *(current)->next;
        len++;
    }
    return len;
}

Words_to_Search * get_words_to_search(Letter_Groups * groups,
    size_t grid_index,
    size_t max_len,
    size_t margin_line)
{
    if (!groups || max_len <= 1) return NULL;

    // Initilisation maximum size
    Words_to_Search *words = malloc(sizeof(Words_to_Search));
    if (!words) return NULL;
    words->nb_words = max_len * max_len / 2;

    words->len_word = malloc(sizeof(size_t) * words->nb_words);
    if (!words->len_word) goto cleanup;

    words->rectangles = malloc(sizeof(Rect *) * words->nb_words);
    if (!words->rectangles) goto cleanup;

    size_t index_group = 0;
    size_t count = 0;
    List_letters *current = groups->group;

    // Process all groups before the grid_group
    while (index_group != grid_index)
    {
        // Add a word to search
        words->len_word[count] = regroup_word_by_line(words, &current, count,
            current->letter->rectangle.y + margin_line, max_len);

        // If the current group is finish change group
        if (!current)
        {
            groups = groups->next;
            index_group++;
            current = groups->group;
        }
        count++;
    }

    groups = groups->next; // Skip the grid_group
    if (groups) current = groups->group;

    // Process the last groups
    while (groups)
    {
        // Add a word to search
        words->len_word[count] = regroup_word_by_line(words, &current, count,
            current->letter->rectangle.y + margin_line, max_len);

        // If the current group is finish change group
        if (!current)
        {
            groups = groups->next;
            if (groups) current = groups->group;
        }
        count++;
    }

    // Resize all data
    Rect **tmp_rectangles = realloc(words->rectangles, sizeof(Rect *) * count);
    if (!tmp_rectangles) goto cleanup;
    words->rectangles = tmp_rectangles;

    size_t *tmp_lens = realloc(words->len_word, sizeof(size_t) * count);
    if (!tmp_lens) goto cleanup;
    words->len_word = tmp_lens;
    words->nb_words = count;

    Rect *tmp_rectangle;
    for (size_t i = 0; i < words->nb_words; i++)
    {
        tmp_rectangle = realloc(words->rectangles[i],
                                sizeof(Rect) * words->len_word[i]);
        if (!tmp_rectangle) goto cleanup;
        words->rectangles[i] = tmp_rectangle;
    }

    return words;

cleanup: // If Error
    free_word_to_search(words);
    return NULL;
}

Letter_Groups *test(Image * image, size_t *size) {
    *size = 0;
    // size_t index = 0;
    Letter * letters = find_letters(image, size);
    if (!letters) return NULL;
    sort_by_area(letters, *size);
    filter_by_area(&letters, size, 250);

    Letter_Groups * groups = get_groups_letters(letters,
        *size,
        10,
        170);

    return groups;
}


// TODO
int workflow(Image * image,
    Grid ** grid;
    Words_to_Search ** words;
    size_t margin_filter,
    size_t margin_line,
    size_t percent_distance,
    size_t *nb_letter)
{
    size_t size = 0;
    Letter * letters = find_letters(image, &size);
    if (!letters) return NULL;
    sort_by_area(letters, size);
    filter_by_area(&letters, &size, margin_filter);

    Letter_Groups * groups = get_groups_letters(letters,
        size,
        margin_line,
        percent_distance);
    if (!groups) return NULL;
    size_t grid_index =get_group_max_size(groups, nb_letter);
    Grid * grid = get_grid(groups,grid_index,*nb_letter);
    free_groups(groups, letters, size);
    if (!grid)
        return NULL;
    return grid;
}

static void free_list(List_letters *list)
{
    if (!list) return;
    List_letters *list_tmp = list->next;

    // Free all element in the list except the last one
    while (list_tmp)
    {
        free(list);
        list = list_tmp;
        list_tmp = list_tmp->next;
    }
    free(list); // Free the last element
}

void free_word_to_search(Words_to_Search * words)
{
    if (!words) return;
    if (!words->len_word) {free(words); return;}
    if (words->rectangles)
    {
        size_t i = 0;
        while (i < words->nb_words && words->rectangles[i])
        {
            free(words->rectangles[i]);
            i++;
        }
        free(words->rectangles);
    }
    free(words->len_word);
    free(words);
}

void free_groups(Letter_Groups *groups, Letter * letter, size_t size)
{
    if (!groups) return;

    Letter_Groups *groups_tmp = groups->next;

    // Free all groups except the last one
    while (groups_tmp)
    {
        free_list(groups->group);
        free(groups); // Free the group
        groups = groups_tmp;
        groups_tmp = groups_tmp->next;
    }
    free_list(groups->group);
    free(groups); // Free the last group
    free_letters(letter, size); // Free all the letters
}

void free_letters(Letter * letter, size_t size)
{
    if (!letter || !size) return;
    for (size_t i = 0; i < size; i++)
    {
        free(letter[i].rectangle);
    }
    free(letter);
}