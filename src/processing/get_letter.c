#include <processing/get_letter.h>

static size_t _get_connect_rect(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect *rect)
{
    if (x >= height|| y >= width || !pixels[width * x + y].black ) return 0;

    pixels[width * x + y].black = 0;
    size_t size = 1;

    if (y < rect->y) rect->y = y;
    else if (y > rect->h) rect->h = y;
    if (x > rect->w) rect->w = x;

    if (y)
    {
        if (x)
        {
            size += _get_connect_rect(pixels,
                x - 1,
                y - 1,
                height,
                width,
                rect);
        }
        size += _get_connect_rect(pixels, x, y - 1, height, width, rect)
             + _get_connect_rect(pixels, x + 1, y - 1, height, width, rect);
    }

    if (x) size += _get_connect_rect(pixels, x - 1, y, height, width, rect)
                + _get_connect_rect(pixels, x - 1, y + 1, height, width, rect);

    size += _get_connect_rect(pixels, x, y + 1, height, width, rect)
         + _get_connect_rect(pixels, x + 1, y, height, width, rect)
         + _get_connect_rect(pixels, x + 1, y + 1, height, width, rect);

    return size;
}

size_t get_connect_rect(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect **rect)
{

    * rect = malloc(sizeof(Rect));

    (*rect)->x = x;
    (*rect)->y = y;
    (*rect)->w = x;
    (*rect)->h = y;

    size_t size = _get_connect_rect(pixels, x, y, height, width, *rect);

    (*rect)->w = (*rect)->w - (*rect)->x;
    (*rect)->h = (*rect)->h - (*rect)->y;

    return size;
}

Letter * get_letter(Image * image, size_t * size)
{
    if (!size || !image || !image->binary_pixels) return NULL;

    size_t size_image = image->height * image->width;
    Letter * letters = malloc(sizeof(Letter) * (size_image / 2 + 1));
    if (!letters) return NULL;

    BinaryPixel * pixels = malloc(sizeof(BinaryPixel) * size_image);
    if (!pixels) {free(letters); return NULL;}
    memcpy(pixels, image->binary_pixels, sizeof(BinaryPixel) * size_image);

    size_t count = 0;
    Rect *rect;
    size_t nb_black;

    for (size_t x = 0; x < image->height; x++)
    {
        for (size_t y = 0; y < image->width; y++)
        {
            if (pixels[image->width * x + y].black &&
                (nb_black = get_connect_rect(pixels,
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
    if (count)
    {
        Letter * tmp = realloc(letters, sizeof(Letter) * count);
        if (tmp) letters = tmp;
    }
    return letters;
}

void order_by_rect(Letter * letters, size_t size)
{
    if (!letters || !size) return;

    size_t size_min;
    size_t ind_min;
    Letter letter_save;

    for (size_t i = 0; i < size - 1; i++)
    {
        ind_min = i;
        size_min = letters[i].rectangle->h; //* letters[i].rectangle->w;
        for (size_t index = i; index < size; index++)
        {
            if (size_min > letters[index].rectangle->h)
                //* [index].rectangle->w)
            {
                ind_min = index;
                size_min = letters[index].rectangle->h;
                //* letters[index].rectangle->w;
            }
        }
        letter_save = letters[i];
        letters[i] = letters[ind_min];
        letters[ind_min] = letter_save;
    }
}

void clean_by_rect(Letter ** letters, size_t *size, size_t margin)
{
    if (!letters || !*letters || !size || !(*size)) return;

    order_by_rect(*letters, *size);

    size_t new_size = *size;
    size_t median = (*letters)[*size/2].rectangle->h;
                    //* (*letters)[*size/2].rectangle->w;

    size_t max = median + margin;
    size_t mini = 0;
    if (margin < median) mini = median - margin;

    size_t ind_min = 0;
    size_t ind_max = *size - 1;

    while ((*letters)[ind_min].rectangle->h < mini)
            //* (*letters)[ind_min].rectangle->w < mini)
        ind_min++;

    while ((*letters)[ind_max].rectangle->h > max)
            //* (*letters)[ind_max].rectangle->w > max)
        ind_max--;

    new_size = ind_max - ind_min + 1;

    for (size_t i = 0; i < ind_min; i++)
        free((*letters)[i].rectangle);

    for (size_t i = ind_max + 1; i < *size; i++)
        free((*letters)[i].rectangle);

    for (size_t i = 0; i < new_size; i++)
        (*letters)[i] = (*letters)[i + ind_min];

    if (new_size)
    {
        Letter * tmp = realloc((*letters), sizeof(Letter) * new_size);
        if (tmp) (*letters) = tmp;
        *size = new_size;
    }
}

static int comp(Letter a, Letter b, size_t margin)
{
    size_t distance = a.rectangle->y - b.rectangle->y;
    if (a.rectangle->y < b.rectangle->y)
        distance = b.rectangle->y - a.rectangle->y;
    if (distance > margin)
    {
        if (a.rectangle->y < b.rectangle->y)
            return 1;
        return -1;
    }
    if (a.rectangle->x < b.rectangle->x)
        return 1;
    if (a.rectangle->x > b.rectangle->x)
        return -1;
    return 0;
}

void order_by_position(Letter * letters, size_t size, size_t margin)
{
if (!letters || !size) return;

    size_t ind_min;
    Letter letter_save;

    for (size_t i = 0; i < size - 1; i++)
    {
        ind_min = i;
        for (size_t index = i; index < size; index++)
        {
            if (comp(letters[index], letters[ind_min], margin) == 1)
                ind_min = index;
        }
        letter_save = letters[i];
        letters[i] = letters[ind_min];
        letters[ind_min] = letter_save;
    }
}

List_letters * add_to_group(List_letters *list, Letter letter)
{
    List_letters *new = malloc(sizeof(List_letters));
    if (!new) return NULL;
    new->letter = letter;
    new->next = NULL;
    new->last = new;

    if (!list) return new;

    list->last->next = new;
    list->last = new;
    return list;
}

static int is_close(Letter a,
    Letter b,
    size_t distance_max_w,
    size_t distance_max_h)
{
    size_t max_distance = distance_max_w;
    if (distance_max_w < distance_max_h)
        max_distance = distance_max_h;
    size_t max_coord = b.rectangle->h;
    if (b.rectangle->h < b.rectangle->w)
        max_coord = b.rectangle->w;
    if (a.rectangle->x + max_distance
        >= b.rectangle->x && a.rectangle->y
        + max_distance >= b.rectangle->y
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

    size_t distance_max_h = (letters[size/2].rectangle->h
        * (100 + percent)) / 100 + 1;
    size_t distance_max_w = (letters[size/2].rectangle->w
        * (100 + percent)) / 100 + 1;

    order_by_position(letters, size, margin);

    Letter_Groups *groups = malloc(sizeof(Letter_Groups));
    if (!groups) return NULL;
    groups->group = add_to_group(NULL, *letters);
    groups->next = NULL;
    if (!groups->group)
    {
        destroy_groups(groups, letters, size);
        return NULL;
    }
    size_t test = 0;
    size_t count = 1;
    Letter_Groups *search;
    Letter_Groups *save;
    List_letters *temp;

    while (count < size)
    {
        search = groups;
        temp = NULL;

        while (search && !temp)
            /* &&
            (search->group->last->letter.rectangle->x + distance_max_w
            < letters[count].rectangle->x
            || search->group->last->letter.rectangle->y + distance_max_h
            < letters[count].rectangle->y))*/
        {
            temp = search->group;
            while (temp && !is_close(temp->letter,
                letters[count],
                distance_max_w,
                distance_max_h))
                temp = temp->next;
            if (!temp)
            {
                save = search;
                search = search->next;
            }
        }
        if (search)
        {
            temp = add_to_group(search->group, letters[count]);
            if (!temp)
            {
                destroy_groups(groups, letters, size);
                return NULL;
            }
            search->group = temp;
        }
        else
        {
            test++;
            save->next = malloc(sizeof(Letter_Groups));
            if (!save->next)
            {
                destroy_groups(groups, letters, size);
                return NULL;
            }
            save->next->group = add_to_group(NULL, letters[count]);
            save->next->next = NULL;
            if (!save->next->group)
            {
                destroy_groups(groups, letters, size);
                return NULL;
            }
        }
        count++;
    }
    printf("%ld\n",test);
    return groups;
}

Grid * get_grid(Letter_Groups * groups, size_t * max_index)
{
    if (!groups || !groups->group || !max_index) return NULL;

    Grid *grid = malloc(sizeof(Grid));
    if (!grid) return NULL;

    grid->images = NULL;
    size_t count_index = 0;
    size_t count;
    size_t max = 0;
    *max_index = 0;
    Letter_Groups *parcour = groups;
    List_letters *list;
    List_letters *list2;

    while (parcour)
    {
        count = 0;
        list = parcour->group;
        while (list)
        {
            count++;
            list = list->next;
        }
        if (max < count)
        {
            max = count;
            *max_index = count_index;
        }
        count_index++;
        parcour = parcour->next;
    }
    for (size_t i = 0; i < *max_index; i++)
        groups = groups->next;

    count = 1;
    list = groups->group;
    list2 = list->next;
    while (list2 && list->letter.rectangle->x < list2->letter.rectangle->x)
    {
        list = list2;
        list2 = list2->next;
        count++;
    }

    grid->width = count;
    grid->height = max / grid->width;

    grid->rectangles = malloc(sizeof(Rect *) * grid->height);
    if (!grid->rectangles)
    {
        free(grid);
        return NULL;
    }
    for (size_t i = 0; i < grid->height; i++)
    {
        grid->rectangles[i] = malloc(sizeof(Rect) * count);
        if (!grid->rectangles[i])
        {
            for (size_t bis = 0; bis < i ;bis++)
                free(grid->rectangles[bis]);
            free(grid->rectangles);
            free(grid);
            return NULL;
        }
    }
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

Letter_Groups *test(Image * image, size_t *size) {
    *size = 0;
    // size_t index = 0;
    Letter * letters = get_letter(image, size);
    if (!letters) return NULL;
    order_by_rect(letters, *size);
    clean_by_rect(&letters, size, 250);

    Letter_Groups * groups = get_groups_letters(letters,
        *size,
        10,
        170);

    return groups;
}

Grid * workflow(Image * image, size_t margin, size_t percent)
{
    size_t size = 0;
    size_t index = 0;
    Letter * letters = get_letter(image, &size);
    if (!letters) return NULL;
    order_by_rect(letters, size);
    for (size_t i = 0; i < size; i++)
        printf("%ld\n", letters[i].rectangle->w * letters[i].rectangle->h);
    clean_by_rect(&letters, &size, 1000);

    Letter_Groups * groups = get_groups_letters(letters,
        size,
        margin,
        percent);
    if (!groups) return NULL;

    Grid * grid = get_grid(groups, &index);
    destroy_groups(groups, letters, size);
    if (!grid)
        return NULL;
    return grid;
}

void destroy_groups(Letter_Groups *groups, Letter * letter, size_t size)
{
    if (!groups) return;
    Letter_Groups *groups_save = groups->next;
    List_letters *list;
    List_letters *list_save;

    while (groups_save)
    {
        list = groups->group;
        if (list)
        {
            list_save = groups->group->next;

            while (list_save)
            {
                free(list);
                list = list_save;
                list_save = list_save->next;
            }
            free(list);
        }
        free(groups);
        groups = groups_save;
        groups_save = groups_save->next;
    }
    list = groups->group;
    if (list)
    {
        list_save = groups->group->next;

        while (list_save)
        {
            free(list);
            list = list_save;
            list_save = list_save->next;
        }

        free(list);
    }
    free(groups);
    destroy_letters(letter, size);
}

void destroy_letters(Letter * letter, size_t size)
{
    if (!letter || !size) return;
    for (size_t i = 0; i < size; i++)
    {
        free(letter[i].rectangle);
    }
    free(letter);
    return;
}