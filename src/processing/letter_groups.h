#ifndef LETTER_GROUPS_H
#define LETTER_GROUPS_H

#include <processing/get_letter.h>

// Reading order and groups of letters.

typedef struct List_letters {
    Letter letter;              // A letter in the list
    struct List_letters *next;  // The next letter in the list
    struct List_letters *last;  // The last letter (only valid on the head)
} List_letters;

typedef struct Letter_Groups {
    List_letters *group;        // The letters of the group
    struct Letter_Groups *next; // The next group
} Letter_Groups;


/*
 *
 *      Function sort_reading_order
 *
 *      Description: sort the letters in reading order. Letters whose y
 *                   differ by at most margin from the previous one (in
 *                   ascending y) are on the same line. The lines are sorted
 *                   by ascending y and the letters of a line by ascending x
 *
 *      Arguments:
 *          Letter * letters: the list of letters (modified)
 *          size_t size: the number of letters
 *          size_t margin: margin of error on y to be on the same line
 *
 */
void sort_reading_order(Letter *letters, size_t size, size_t margin);


/*
 *
 *      Function append_letter
 *
 *      Description: add a letter at the end of a list of letters
 *
 *      Arguments:
 *          List_letters * list: the list (NULL to create a new one)
 *          Letter letter: the letter to add
 *
 *      Return:
 *          NULL: error (the list is left unchanged)
 *          List_letters *: the head of the list
 *
 */
List_letters *append_letter(List_letters *list, Letter letter);


/*
 *
 *      Function count_letters
 *
 *      Return: the number of letters in the list
 *
 */
size_t count_letters(const List_letters *list);


/*
 *
 *      Function group_letters
 *
 *      Description: regroup the letters. The letters are sorted with
 *                   sort_reading_order. A letter is added to the first
 *                   group that has a letter close enough to it, otherwise
 *                   it creates a new group. The maximal distance is the
 *                   biggest side (height or width) of the median letter
 *                   (index size / 2 before the sort), increased by
 *                   percent
 *
 *      Arguments:
 *          Letter * letters: the list of letters, sorted by height
 *                            (modified)
 *          size_t size: the number of letters
 *          size_t margin: margin of error on y to be on the same line
 *          size_t percent: the percentage added to the size of the median
 *                          letter to get the maximal distance
 *
 *      Return:
 *          NULL: size is 0, or error (the groups are freed and so are
 *                the letters, except when size is 0)
 *          Letter_Groups *: the list of groups (to free with
 *                           free_groups)
 *
 */
Letter_Groups *group_letters(Letter *letters,
    size_t size,
    size_t margin,
    size_t percent);


/*
 *
 *      Function find_largest_group
 *
 *      Description: search the group with the most letters
 *
 *      Arguments:
 *          Letter_Groups * groups: the groups of letters
 *          size_t * nb_letter: output, the number of letters in the
 *                              biggest group
 *
 *      Return:
 *          size_t: the index of the biggest group (0 if there is none)
 *
 */
size_t find_largest_group(Letter_Groups *groups, size_t *nb_letter);


/*
 *
 *      Function free_groups
 *
 *      Description: free the groups, their lists, and also the letters
 *                   (with free_letters)
 *
 *      Arguments:
 *          Letter_Groups * groups: the groups to free
 *          Letter * letter: the list of letters
 *          size_t size: the number of letters
 *
 */
void free_groups(Letter_Groups *groups, Letter *letter, size_t size);

#endif // LETTER_GROUPS_H
