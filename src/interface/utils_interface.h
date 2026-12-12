#ifndef UTILS_INTERFACE_H
#define UTILS_INTERFACE_H

#include <image/image.h>

#include <string.h>
#include <SDL2/SDL.h>

#define PATH_MAX_LEN 1024

// Small 5x7 font: every letter = 7 lines of 5 bits
// (bit 4 = leftmost column, bit 0 = rightmost column)
// FONT_GLYPHS[i] is the glyph of FONT_LETTERS[i]
#define FONT_LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZ'0123456789-."
#define FONT_GLYPHS \
{ \
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* A */ \
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}, /* B */ \
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* C */ \
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}, /* D */ \
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* E */ \
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}, /* F */ \
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, /* G */ \
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* H */ \
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* I */ \
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}, /* J */ \
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, /* K */ \
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}, /* L */ \
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* M */ \
    {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}, /* N */ \
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* O */ \
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, /* P */ \
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, /* Q */ \
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, /* R */ \
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, /* S */ \
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, /* T */ \
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* U */ \
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, /* V */ \
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, /* W */ \
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}, /* X */ \
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, /* Y */ \
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}, /* Z */ \
    {0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}, /* ' */ \
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, /* 0 */ \
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* 1 */ \
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, /* 2 */ \
    {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}, /* 3 */ \
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, /* 4 */ \
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, /* 5 */ \
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, /* 6 */ \
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, /* 7 */ \
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, /* 8 */ \
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}, /* 9 */ \
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}, /* - */ \
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}  /* . */ \
}

// One button = one rectangle + one text
struct button
{
    SDL_Rect rect;
    const char *label;
};

// Everything related to the image currently displayed
struct loaded
{
    Image *image;
    SDL_Texture *texture;
    char path[PATH_MAX_LEN];    // load_image keeps the pointer: stays here
    int error;                  // 1 if the last loading failed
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

/*
 *
 *      Function image_to_texture
 *
 *      Description: Create an SDL texture from the color pixels of an image.
 *
 *      Arguments:
 *          renderer: the SDL renderer that will draw the texture
 *          image: the image (color_pixels must be set)
 *
 *      Return:
 *          SDL_Texture*: if success (to free with SDL_DestroyTexture)
 *          NULL: if fail
 *
 */
SDL_Texture *image_to_texture(SDL_Renderer *renderer, Image *image);

/*
 *
 *      Function draw_texture_fit
 *
 *      Description: Draw a texture centered in an area, scaled down or up
 *                   to fit inside it while keeping its aspect ratio.
 *
 *      Arguments:
 *          renderer: the SDL renderer to draw on
 *          texture: the texture to draw
 *          area: the rectangle in which the texture must fit
 *          w: width of the original image
 *          h: height of the original image
 *
 *      Return:
 *          None
 *
 */
void draw_texture_fit(SDL_Renderer *renderer, SDL_Texture *texture,
    SDL_Rect *area, size_t w, size_t h);

/*
 *
 *      Function set_image
 *
 *      Description: Load path and replace the current image.
 *                   On failure the previous image is kept and
 *                   cur->error is set to 1.
 *
 *      Arguments:
 *          renderer: the SDL renderer used to create the texture
 *          cur: the currently displayed image
 *          path: path of the image file
 *
 *      Return:
 *          None
 *
 */
void set_image(SDL_Renderer *renderer, struct loaded *cur, const char *path);

/*
 *
 *      Function browse
 *
 *      Description: Ask a file to the user with zenity.
 *
 *      Arguments:
 *          path: buffer that receives the chosen path
 *          size: size of the buffer
 *
 *      Return:
 *          1: a path was chosen
 *          0: otherwise
 *
 */
int browse(char *path, size_t size);

/*
 *
 *      Function draw_picture
 *
 *      Description: Draw the image area: the image if there is one,
 *                   a frame with a label otherwise ("ERREUR" after a
 *                   failed loading).
 *
 *      Arguments:
 *          renderer: the SDL renderer to draw on
 *          area: the rectangle of the image area
 *          cur: the currently displayed image
 *          empty_label: the label shown when there is no image
 *
 *      Return:
 *          None
 *
 */
void draw_picture(SDL_Renderer *renderer, SDL_Rect *area,
    struct loaded *cur, const char *empty_label);

#endif
