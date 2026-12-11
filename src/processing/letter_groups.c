#include <processing/letter_groups.h>

static int compare_y(const void *a, const void *b)
{
    const Letter *letter_a = a;
    const Letter *letter_b = b;

    if (letter_a->rectangle->y > letter_b->rectangle->y)
        return 1;
    if (letter_a->rectangle->y < letter_b->rectangle->y)
        return -1;
    return 0;
}

static int compare_x(const void *a, const void *b)
{
    const Letter *letter_a = a;
    const Letter *letter_b = b;

    if (letter_a->rectangle->x > letter_b->rectangle->x)
        return 1;
    if (letter_a->rectangle->x < letter_b->rectangle->x)
        return -1;
    return 0;
}

void sort_reading_order(Letter *letters, size_t size, size_t margin)
{
    if (!letters || !size) return;

    qsort(letters, size, sizeof(Letter), compare_y);

    // Cut the letters into lines: a letter is on the same line as the
    // previous one if their y differ by at most margin. Then sort each
    // line by x
    size_t start = 0;
    for (size_t i = 1; i <= size; i++)
    {
        if (i == size
            || letters[i].rectangle->y - letters[i - 1].rectangle->y > margin)
        {
            qsort(letters + start, i - start, sizeof(Letter), compare_x);
            start = i;
        }
    }
}

List_letters *append_letter(List_letters *list, Letter letter)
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

static size_t max_side(const Rect *rect)
{
    return rect->h > rect->w ? rect->h : rect->w;
}

// Is b on the right of / below / on the down right of a, at most
// distance_max away from it?
static int is_close(const Rect *a, const Rect *b, size_t distance_max)
{
    size_t reach = max_side(b);

    return a->x + distance_max >= b->x
        && a->y + distance_max >= b->y
        && a->x <= b->x + reach
        && a->y <= b->y + reach;
}

static int is_close_to_group(const List_letters *group,
    const Letter *letter,
    size_t distance_max)
{
    for (; group; group = group->next)
        if (is_close(group->letter.rectangle,
                letter->rectangle,
                distance_max))
            return 1;
    return 0;
}

// Put the letter in the first group that has a letter close to it, or in
// a new group at the tail. Returns 0 on allocation error
static int place_letter(Letter_Groups **head,
    Letter_Groups **tail,
    Letter letter,
    size_t distance_max)
{
    Letter_Groups *group = *head;
    while (group && !is_close_to_group(group->group, &letter, distance_max))
        group = group->next;

    if (!group)
    {
        group = calloc(1, sizeof(Letter_Groups));
        if (!group) return 0;
        if (*tail) (*tail)->next = group;
        else *head = group;
        *tail = group;
    }

    List_letters *list = append_letter(group->group, letter);
    if (!list) return 0;
    group->group = list;
    return 1;
}

Letter_Groups *group_letters(Letter *letters,
    size_t size,
    size_t margin,
    size_t percent)
{
    if (!letters || !size) return NULL;

    // Maximal distance between two letters of a group
    size_t distance_max = max_side(letters[size / 2].rectangle)
        * (100 + percent) / 100 + 1;

    sort_reading_order(letters, size, margin);

    Letter_Groups *head = NULL;
    Letter_Groups *tail = NULL;
    for (size_t i = 0; i < size; i++)
    {
        if (!place_letter(&head, &tail, letters[i], distance_max))
        {
            free_groups(head, letters, size);
            return NULL;
        }
    }
    return head;
}

size_t count_letters(const List_letters *list)
{
    size_t count = 0;
    for (; list; list = list->next)
        count++;
    return count;
}

size_t find_largest_group(Letter_Groups *groups, size_t *nb_letter)
{
    size_t best_index = 0;
    size_t index = 0;
    *nb_letter = 0;

    for (; groups; groups = groups->next, index++)
    {
        size_t count = count_letters(groups->group);
        if (count > *nb_letter)
        {
            *nb_letter = count;
            best_index = index;
        }
    }
    return best_index;
}

static void free_list(List_letters *list)
{
    while (list)
    {
        List_letters *next = list->next;
        free(list);
        list = next;
    }
}

void free_groups(Letter_Groups *groups, Letter *letter, size_t size)
{
    while (groups)
    {
        Letter_Groups *next = groups->next;
        free_list(groups->group);
        free(groups);
        groups = next;
    }
    free_letters(letter, size);
}
