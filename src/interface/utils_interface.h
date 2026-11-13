#ifndef UTILS_INTERFACE_H
#define UTILS_INTERFACE_H

#include <string.h>
#include <SDL2/SDL.h>

// Small 5x7 font: every letter = 7 lines of 5 bits
// (bit 4 = leftmost column, bit 0 = rightmost column)
// FONT_GLYPHS[i] is the glyph of FONT_LETTERS[i]
#define FONT_LETTERS "ACDEGILMOPQRSTUVX'"
#define FONT_GLYPHS \
{ \
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* A */ \
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* C */ \
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}, /* D */ \
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* E */ \
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, /* G */ \
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* I */ \
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}, /* L */ \
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* M */ \
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* O */ \
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, /* P */ \
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, /* Q */ \
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, /* R */ \
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, /* S */ \
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, /* T */ \
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* U */ \
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, /* V */ \
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}, /* X */ \
    {0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}  /* ' */ \
}

// One bouton = one rectangle + one text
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
 *                   The text is drawn with the dark background color.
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
void draw_text(SDL_Renderer *renderer,
const char *text, int x, int y, int size);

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
int is_inside(SDL_Rect *rect, int x, int y);

#endif
