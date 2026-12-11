#ifndef GET_LETTER_H
#define GET_LETTER_H

#include <common/array.h>
#include <image/image.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>


typedef struct { size_t x, y, w, h; } Rect;


typedef struct {
    size_t width;       // Number of columns
    size_t height;      // Number of rows
    Rect **rectangles;  // The list of rectangle of lettrers
    Image **images;     // The list of images of letters
} Grid;

typedef struct {
    size_t size;        // Number of black pixel
    Rect *rectangle;    // The rectangle of letter
} Letter;

typedef struct List_letters {
    Letter letter;              // A letter in the list
    struct List_letters *next;  // The next letter in the list
    struct List_letters *last;  // The last letter in the list
} List_letters;

typedef struct Letter_Groups {
    List_letters *group;        // A list of group
    struct Letter_Groups *next; // The next list
} Letter_Groups;

typedef struct Words_to_Search {
    size_t nb_words;
    size_t *len_word;
    Rect **rectangles;
} Words_to_Search;

// Returns 1 on success, 0 on error. On success *grid and *words are set
// (free them with free_word_to_search and the grid's rectangles)
int workflow(Image * image,
    Grid ** grid,
    Words_to_Search ** words,
    size_t margin_filter,
    size_t margin_line,
    size_t percent_distance,
    size_t *nb_letter);
// Letter_Groups *test(Image * image, size_t *size);

/*
 *
 *      Function component_bbox
 *
 *      Description: find the connected component of black pixels starting
 *                   at (x, y) (8-connectivity), erase it from pixels and
 *                   compute its bounding rectangle
 *
 *      Arguments:
 *          BinaryPixel * pixels: the binary pixels (modified: the
 *                                component is set to white)
 *          size_t x: the row of the starting pixel
 *          size_t y: the column of the starting pixel
 *          size_t height: the number of rows of the image
 *          size_t width: the number of columns of the image
 *          Rect ** rect: output, the bounding rectangle (allocated)
 *
 *      Return:
 *          0: no black pixel at (x, y) or error
 *          size_t: the number of black pixels in the component
 *
 */
size_t component_bbox(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect **rect);


/*
 *
 *      Function find_letters
 *
 *      Description: extract all the letters (connected components of
 *                   black pixels) of an image. The image is not modified.
 *                   The letters are in line-by-line scan order.
 *
 *      Arguments:
 *          Image * image: the binarized image
 *          size_t * size: output, the number of letters found
 *
 *      Return:
 *          NULL: error
 *          Letter *: the list of letters (to free with free_letters)
 *
 */
Letter *find_letters(Image *image, size_t *size);


/*
 *
 *      Function sort_by_area
 *
 *      Description: sort the letters by the height (rectangle->h) of their
 *                   rectangle, in ascending order
 *
 *      Arguments:
 *          Letter * letters: the list of letters (modified)
 *          size_t size: the number of letters
 *
 */
void sort_by_area(Letter *letters, size_t size);


/*
 *
 *      Function filter_by_area
 *
 *      Description: sort the letters by rectangle height, then delete
 *                   all the letters whose height is not in
 *                   [median - margin, median + margin]. The median is the
 *                   letter at index size / 2 after the sort
 *
 *      Arguments:
 *          Letter ** letters: the list of letters (modified, may be
 *                             reallocated)
 *          size_t * size: the number of letters (updated)
 *          size_t margin: margin of error on the height
 *
 */
void filter_by_area(Letter **letters, size_t *size, size_t margin);


/*
 *
 *      Function order_by_position
 *
 *      Description: sort the letters by position: letters whose y
 *                   differ by at most margin are on the same line and
 *                   are sorted by descending x. Lines are sorted by
 *                   descending y
 *
 *      Arguments:
 *          Letter * letters: the list of letters (modified)
 *          size_t size: the number of letters
 *          size_t margin: margin of error on y to be on the same line
 *
 */
void order_by_position(Letter *letters, size_t size, size_t margin);


/*
 *
 *      Function add_to_group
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
List_letters *add_to_group(List_letters *list, Letter letter);


/*
 *
 *      Function get_groups_letters
 *
 *      Description: regroup the letters. The letters are sorted with
 *                   order_by_position. A letter is added to a group if it
 *                   is close enough to a letter of the group, otherwise
 *                   it creates a new group. The maximal distance is the
 *                   biggest side (height or width) of the median letter
 *                   (index size / 2 before the sort), increased by
 *                   percent
 *
 *      Arguments:
 *          Letter * letters: the list of letters, sorted by area
 *                            (modified)
 *          size_t size: the number of letters
 *          size_t margin: margin of error on y to be on the same line
 *          size_t percent: the percentage added to the size of the median
 *                          letter to get the maximal distance
 *
 *      Return:
 *          NULL: error (groups and letters are freed, except when the
 *                first group cannot be allocated)
 *          Letter_Groups *: the list of groups (to free with
 *                           free_groups)
 *
 */
Letter_Groups *get_groups_letters(Letter *letters,
    size_t size,
    size_t margin,
    size_t percent);


/*
 *
 *      Function get_group_max_size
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
size_t get_group_max_size(Letter_Groups *groups, size_t *nb_letter);


Words_to_Search * get_words_to_search(Letter_Groups * groups,
    size_t grid_index,
    size_t max_len,
    size_t margin_line);

void free_word_to_search(Words_to_Search * words);


/*
 *
 *      Function get_grid
 *
 *      Description: extract the grid from a group of letters. The width
 *                   of the grid is the number of letters at the start of
 *                   the group whose x is strictly increasing, and the
 *                   height is nb_letter / width. The rectangles are
 *                   copied, so the grid does not depend on the groups.
 *                   grid->images is set to NULL
 *
 *      Arguments:
 *          Letter_Groups * groups: the groups of letters
 *          size_t grid_index: the index of the group that is the grid
 *                             (see get_group_max_size)
 *          size_t nb_letter: the number of letters in that group
 *
 *      Return:
 *          NULL: error
 *          Grid *: the grid
 *
 */
Grid *get_grid(Letter_Groups *groups, size_t grid_index, size_t nb_letter);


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


/*
 *
 *      Function free_letters
 *
 *      Description: free a list of letters and their rectangles
 *
 *      Arguments:
 *          Letter * letter: the list of letters
 *          size_t size: the number of letters
 *
 */
void free_letters(Letter *letter, size_t size);

#endif // GET_LETTER_H