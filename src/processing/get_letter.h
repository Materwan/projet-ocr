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



Letter_Groups *test(Image * image, size_t *size);

/*
 *
 *      Function get_connect_rect
 *
 *      Description: find the connected component of black pixels starting
 *                   at (x, y), erase it from pixels and compute its
 *                   bounding rectangle
 *
 *      Arguments:
 *          BinaryPixel * pixels: the binary pixels (modified: the
 *                                component is set to 0)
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
size_t get_connect_rect(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect **rect);


/*
 *
 *      Function get_letter
 *
 *      Description: extract all the letters (connected components of
 *                   black pixels) of an image
 *
 *      Arguments:
 *          Image * image: the binarized image
 *          size_t * size: output, the number of letters found
 *
 *      Return:
 *          NULL: error
 *          Letter *: the list of letters (to free with destroy_letters)
 *
 */
Letter *get_letter(Image *image, size_t *size);


/*
 *
 *      Function order_by_rect
 *
 *      Description: sort the letters by the area of their rectangle
 *                   (w * h), in ascending order
 *
 *      Arguments:
 *          Letter * letters: the list of letters (modified)
 *          size_t size: the number of letters
 *
 */
void order_by_rect(Letter *letters, size_t size);


/*
 *
 *      Function clean_by_rect
 *
 *      Description: sort the letters by rectangle area, then delete
 *                   all the letters whose area is not in
 *                   [median - margin, median + margin]
 *
 *      Arguments:
 *          Letter ** letters: the list of letters (modified, may be
 *                             reallocated)
 *          size_t * size: the number of letters (updated)
 *          size_t margin: margin of error on the area
 *
 */
void clean_by_rect(Letter **letters, size_t *size, size_t margin);


/*
 *
 *      Function order_by_position
 *
 *      Description: sort the letters in reading order: letters whose y
 *                   differ by less than margin are on the same line,
 *                   and are sorted by ascending x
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
 *      Description: regroup the letters by line. The letters are sorted
 *                   with order_by_position. A letter is added to a group
 *                   if it is close enough to the last letter of the group
 *                   (the distance is the size of the median letter
 *                   increased by percent)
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
 *          NULL: error (groups and letters are freed)
 *          Letter_Groups *: the list of groups (to free with
 *                           destroy_groups)
 *
 */
Letter_Groups *get_groups_letters(Letter *letters,
    size_t size,
    size_t margin,
    size_t percent);


/*
 *
 *      Function get_grid
 *
 *      Description: extract the grid from the groups of letters: the
 *                   biggest group gives the first line, which gives the
 *                   width of the grid. The rectangles are copied, so the
 *                   grid does not depend on the groups. grid->images is
 *                   set to NULL
 *
 *      Arguments:
 *          Letter_Groups * groups: the groups of letters
 *          size_t * max_index: output, the index of the biggest group
 *
 *      Return:
 *          NULL: error
 *          Grid *: the grid
 *
 */
Grid *get_grid(Letter_Groups *groups, size_t *max_index);


/*
 *
 *      Function destroy_groups
 *
 *      Description: free the groups, their lists, and also the letters
 *                   (with destroy_letters)
 *
 *      Arguments:
 *          Letter_Groups * groups: the groups to free
 *          Letter * letter: the list of letters
 *          size_t size: the number of letters
 *
 */
void destroy_groups(Letter_Groups *groups, Letter *letter, size_t size);


/*
 *
 *      Function destroy_letters
 *
 *      Description: free a list of letters and their rectangles
 *
 *      Arguments:
 *          Letter * letter: the list of letters
 *          size_t size: the number of letters
 *
 */
void destroy_letters(Letter *letter, size_t size);

Grid * workflow(Image * image, size_t margin, size_t percent);

#endif // GET_LETTER_H