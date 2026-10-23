#ifndef UTILS_INTERFACE_H
#define UTILS_INTERFACE_H

#include <SDL2/SDL.h>

/*
 *
 *      Struct button
 *
 *      Description: A button is a rectangle with a text label.
 *
 *      Fields:
 *          rect: position and size of the button (x, y, w, h)
 *          label: the text displayed in the button (uppercase)
 *
 */

struct button
{
    SDL_Rect rect;
    const char *label;
};

/*
 *
 *      Function draw_text
 *
 *      Description: Draw a text in uppercase with a 5x7 pixel font.
 *                   Characters that are not in the font (like spaces)
 *                   are skipped but still take their place.
 *
 *      Arguments:
 *          renderer: the SDL renderer to draw on
 *          text: the null-terminated text to draw
 *          x: x position of the top-left corner of the text
 *          y: y position of the top-left corner of the text
 *          size: the size of one font "pixel" on the screen
 *
 *      Return:
 *          None
 *
 */

void draw_text(SDL_Renderer *renderer, const char *text, int x, int y,
               int size);

/*
 *
 *      Function draw_button
 *
 *      Description: Draw a fluorescent orange button with its label
 *                   centered inside.
 *
 *      Arguments:
 *          renderer: the SDL renderer to draw on
 *          b: the button to draw
 *
 *      Return:
 *          None
 *
 */

void draw_button(SDL_Renderer *renderer, struct button *b);

/*
 *
 *      Function draw_image_area
 *
 *      Description: Draw the image area (a filled frame with an orange
 *                   border) with a label centered inside.
 *
 *      Arguments:
 *          renderer: the SDL renderer to draw on
 *          area: the rectangle of the image area
 *          label: the text displayed in the center of the area
 *
 *      Return:
 *          None
 *
 */

void draw_image_area(SDL_Renderer *renderer, SDL_Rect *area, const char *label);

/*
 *
 *      Function is_inside
 *
 *      Description: Check if a point is inside a rectangle.
 *
 *      Arguments:
 *          rect: the rectangle
 *          x: x position of the point
 *          y: y position of the point
 *
 *      Return:
 *          1: the point is inside the rectangle
 *          0: otherwise
 *
 */

void interface(void);

int is_inside(SDL_Rect *rect, int x, int y);

#endif
