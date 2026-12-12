#include <interface/utils_interface.h>
#include "check.h"

static void test_is_inside(void) {
    SDL_Rect r = { 10, 20, 100, 50 };

    CHECK_EQ(is_inside(&r, 10, 20), 1);   // top-left corner (included)
    CHECK_EQ(is_inside(&r, 50, 40), 1);   // point in the middle
    CHECK_EQ(is_inside(&r, 109, 69), 1);  // last included pixel
    CHECK_EQ(is_inside(&r, 110, 40), 0);  // x = x + w (excluded)
    CHECK_EQ(is_inside(&r, 50, 70), 0);   // y = y + h (excluded)
    CHECK_EQ(is_inside(&r, 9, 40), 0);    // on the left
    CHECK_EQ(is_inside(&r, 50, 19), 0);   // above
}

static Uint32 get_pixel(SDL_Surface *s, int x, int y) {
    Uint32 *pixels = s->pixels;
    return pixels[y * (s->pitch / 4) + x];
}

static void test_draw_button(void) {
    // Surface in memory + software renderer: no window needed
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
            0, 200, 100, 32, SDL_PIXELFORMAT_RGBA32);
    CHECK(surface);
    if (!surface) return;

    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    if (!renderer) {
        SDL_FreeSurface(surface);
        return;
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    struct button b = { { 10, 10, 100, 50 }, "QUIT" };
    draw_button(renderer, &b);

    Uint32 orange = SDL_MapRGBA(surface->format, 255, 110, 0, 255);
    Uint32 black  = SDL_MapRGBA(surface->format, 0, 0, 0, 255);

    // (12, 12) is in the button, away from the centered text
    CHECK_EQ(get_pixel(surface, 12, 12), orange);
    // (150, 80) is outside the button
    CHECK_EQ(get_pixel(surface, 150, 80), black);

    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
}

int main(void) {
    test_is_inside();
    test_draw_button();
    printf(check_failures ? "utils_interface tests FAILED\n"
                          : "All utils_interface tests passed\n");
    return CHECK_SUMMARY();
}
