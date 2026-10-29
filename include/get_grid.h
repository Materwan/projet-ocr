#ifndef GET_GRID_H
#define GET_GRID_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "array.h"
#include "image.h"


typedef struct { size_t x, y, w, h; } Rect;


typedef struct {
    size_t width;       // Number of columns
    size_t height;      // Number of rows
    Rect **rectangles;  // The list of rectangle of lettrers
    Image **images;     // The list of images of letters
} Grid;

/*
 *
 *      Function get_number_black_pixel_per_line
 *
 *      Description: count sum of black pixel per line
 * 
 *      Arguments:
 *          struct array* image: a image binary black and white in 2 dimension
 *          
 *      Return:
 *          NULL: error
 *          size_t *: sum of black pixel per line
 * 
 */
size_t * get_number_black_pixel_per_line(array * image);

/*
 *
 *      Function get_number_black_pixel_per_column
 *
 *      Description: count sum of black pixel per column
 * 
 *      Arguments:
 *          struct array* image: a image binary black and white in 2 dimension
 *          
 *      Return:
 *          NULL: error
 *          size_t *: sum of black pixel per column
 * 
 */
size_t * get_number_black_pixel_per_column(array * image);

/*
 *
 *      Function detect_line_column
 *
 *      Description: get all the line/column 
 *                   where the value is >= percent * size
 * 
 *      Arguments:
 *          size_t * sum: the list of value
 *          size_t size: the size of the sum
 *          size_t * grid: the list already malloc 
 *                      with the position of line/column in result
 *          double percent: a percentage to maque value >= percent * size
 *          
 *      Return:
 *          0: error or don't have line/column
 *          size_t : size of grid
 * 
 */
size_t detect_line_column(size_t * sum,
    size_t size,
    size_t * grid,
    double percent);

/*
 *
 *      Function regroup
 *
 *      Description: regroup the line/column consecutive
 * 
 *      Arguments:
 *          size_t * grid: the list already malloc 
 *                      with the new position of line/column in result
 *          size_t size: the size of the grid
 *          
 *      Return:
 *          0: error or don't have line/column
 *          size_t : size of the new grid
 * 
 */
size_t regroup(size_t * grid, size_t size);

/*
 *
 *      Function get_distance
 *
 *      Description: get the distance between the values of grid
 * 
 *      Arguments:
 *          size_t * grid: the list of position of line/column
 *          size_t size: the size of the grid
 *          
 *      Return:
 *          NULL: error or have one or less line/column
 *          size_t * : the list of distance, size = size grid -1
 * 
 */
size_t * get_distance(size_t * grid, size_t size);

/*
 *
 *      Function occurence
 *
 *      Description: get the distance with the most occurence
 * 
 *      Arguments:
 *          size_t * distance: the list of distance of between values in grid
 *          size_t size: the size of distance
 *          size_t margin: margin of error
 *          
 *      Return:
 *          0: error
 *          size_t: the distance with the most occurence
 * 
 */
size_t occurence(size_t * distance, size_t size, size_t margin);

/*
 *
 *      Function delete_in_grid
 *
 *      Description: delete the element at a index and update the distance
 * 
 *      Arguments:
 *          size_t * grid: the list of position of line/column
 *          size_t size: the size of the grid
 *          size_t * distance: the list of distance of between values in grid
 *          size_t index: the index of the element to delete
 *          
 *      Return:
 *          size: error or index of bound or grid have only one element
 *          size - 1: the new size of grid
 * 
 */
size_t delete_in_grid(size_t * grid,
    size_t size,
    size_t * distance,
    size_t index);

/*
 *
 *      Function all_equal
 *
 *      Description: detect if all the element in distance are equal to elt
 * 
 *      Arguments:
 *          size_t * distance: the list of distance of between values in grid
 *          size_t size: the size of distance
 *          size_t elt: the comparative value (with a margin error)
 *          size_t margin: margin of error
 *          
 *      Return:
 *          size: all the element are equal to elt
 *          size_t: the first index of the element not equal to elt
 * 
 */
size_t all_equal(size_t * distance, size_t size, size_t elt, size_t margin);

/*
 *
 *      Function clean
 *
 *      Description: 
 * 
 *      Arguments:
 *          size_t * distance: the list of distance of between values in grid
 *          size_t size: the size of distance
 *          size_t elt: the comparative value (with a margin error)
 *          size_t margin: margin of error
 *          
 *      Return:
 *          size: all the element are equal to elt
 *          size_t: the first index of the element not equal to elt
 * 
 */
size_t clean(size_t * grid, size_t size, size_t margin);

/*
 *
 *      Function get_grid
 *
 *      Description: extract the grid from an image
 * 
 *      Arguments:
 *          array * image: te image
 *          
 *      Return:
 *          NULL: error
 *          Grid *: the grid
 * 
 */
Grid *get_grid(array *image);

#endif // GET_GRID_H