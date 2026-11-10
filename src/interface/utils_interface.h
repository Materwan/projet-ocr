#ifndef UTILS_INTERFACE_H
#define UTILS_INTERFACE_H

#include <SDL2/SDL.h>

// One bouton = one rectangle + one text
struct button
{
    SDL_Rect rect;
    const char *label;
};

// Write text in Maj
void draw_text(SDL_Renderer *renderer, 
const char *text, int x, int y, int size);

// Draw fluo rectangle in the center
void draw_button(SDL_Renderer *renderer, struct button *b);

// Deraw image zone
void draw_image_area(SDL_Renderer *renderer, SDL_Rect *area, const char *label);

// Returne 1 if point in the rectangle, else 0
int is_inside(SDL_Rect *rect, int x, int y);

#endif
