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
    Letter letter;      // A letter in the list
    struct List_letters *next; // The next letter in the list
    struct List_letters *last; // The last letter in the list
} List_letters;

typedef struct Letter_Groups {
    List_letters *group;    // A list of group
    struct Letter_Groups *next;    // The next list
} Letter_Groups;

/*
 *
 *      Function get_grid
 *
 *      Description: extract the grid from an image
 *
 *      Arguments:
 *          array * image: the image
 *
 *      Return:
 *          NULL: error
 *          Grid *: the grid
 *
 */
Grid *get_grid(array *image);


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

void clean_by_rect(Letter ** letters, size_t *size, size_t margin);

void order_by_rect(Letter * letters, size_t size);

#endif // GET_LETTER_H