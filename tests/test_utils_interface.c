#include <stdio.h>
#include "../include/utils_interface.h"

static int failures = 0;

static void check(int condition, const char *name)
{
    if (condition)
        printf("[OK]   %s\n", name);
    else
    {
        printf("[FAIL] %s\n", name);
        failures++;
    }
}

static void test_is_inside(void)
{
    SDL_Rect r = { 10, 20, 100, 50 };

    check(is_inside(&r, 10, 20) == 1,   "is_inside: coin haut-gauche (inclus)");
    check(is_inside(&r, 50, 40) == 1,   "is_inside: point au milieu");
    check(is_inside(&r, 109, 69) == 1,  "is_inside: dernier pixel inclus");
    check(is_inside(&r, 110, 40) == 0,  "is_inside: x = x + w (exclu)");
    check(is_inside(&r, 50, 70) == 0,   "is_inside: y = y + h (exclu)");
    check(is_inside(&r, 9, 40) == 0,    "is_inside: a gauche");
    check(is_inside(&r, 50, 19) == 0,   "is_inside: au-dessus");
}

static Uint32 get_pixel(SDL_Surface *s, int x, int y)
{
    Uint32 *pixels = s->pixels;
    return pixels[y * (s->pitch / 4) + x];
}

static void test_draw_button(void)
{
    // Surface en memoire + renderer logiciel : pas besoin de fenetre
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
            0, 200, 100, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface == NULL)
    {
        check(0, "draw_button: creation de la surface");
        return;
    }
    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    if (renderer == NULL)
    {
        check(0, "draw_button: creation du renderer");
        SDL_FreeSurface(surface);
        return;
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    struct button b = { { 10, 10, 100, 50 }, "QUIT" };
    draw_button(renderer, &b);

    Uint32 orange = SDL_MapRGBA(surface->format, 255, 110, 0, 255);
    Uint32 black  = SDL_MapRGBA(surface->format, 0, 0, 0, 255);

    // (12, 12) est dans le bouton, loin du texte centre
    check(get_pixel(surface, 12, 12) == orange,
          "draw_button: le fond du bouton est orange");
    // (150, 80) est en dehors du bouton
    check(get_pixel(surface, 150, 80) == black,
          "draw_button: l'exterieur n'est pas modifie");

    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
}

int main(void)
{
    test_is_inside();
    test_draw_button();

    if (failures == 0)
        printf("\nAll tests passed\n");
    else
        printf("\n%d test(s) failed\n", failures);

    return failures != 0;
}
