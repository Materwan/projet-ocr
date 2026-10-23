#ifndef UTILS_INTERFACE_H
#define UTILS_INTERFACE_H

#include <SDL2/SDL.h>

// Un bouton = un rectangle + un texte
struct button
{
    SDL_Rect rect;
    const char *label;
};

// Ecrit un texte en majuscules (x, y = coin haut-gauche, size = taille d'un "pixel")
void draw_text(SDL_Renderer *renderer, const char *text, int x, int y, int size);

// Dessine un bouton orange fluo avec son texte centre
void draw_button(SDL_Renderer *renderer, struct button *b);

// Dessine la zone image (cadre + texte centre)
void draw_image_area(SDL_Renderer *renderer, SDL_Rect *area, const char *label);

// Retourne 1 si le point (x, y) est dans le rectangle, 0 sinon
int is_inside(SDL_Rect *rect, int x, int y);

#endif
