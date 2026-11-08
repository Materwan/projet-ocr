#include <err.h>
#include <stdlib.h>
#include <SDL2/SDL.h>
#include <interface/interface.h>
#include <interface/utils_interface.h>

/*
 *
 *      Function interface
 *
 *      Description: Open the window and display the 2 screens
 *          screen 0: menu   (Exemple, Parcourir, Ouvrir, Quit)
 *          screen 1: solver (Resoudre, Retour, Quit)
 *          All SDL resources are freed before the function returns
 *          (or before exiting on an initialization error).
 *
 *      Arguments:
 *          None
 *
 *      Return:
 *          0 on normal closure (errors call errx and exit)
 *
 */

int interface(void)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        errx(EXIT_FAILURE, "SDL_Init: %s", SDL_GetError());

    SDL_Window *window = SDL_CreateWindow("OCR Word Search Solver",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, 0);
    if (window == NULL)
    {
        // Copy the message before SDL_Quit() invalidates it
        char msg[256];
        SDL_snprintf(msg, sizeof(msg), "%s", SDL_GetError());
        SDL_Quit();
        errx(EXIT_FAILURE, "SDL_CreateWindow: %s", msg);
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1,
            SDL_RENDERER_ACCELERATED);
    if (renderer == NULL)
    {
        char msg[256];
        SDL_snprintf(msg, sizeof(msg), "%s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        errx(EXIT_FAILURE, "SDL_CreateRenderer: %s", msg);
    }

    // Image area (shared by the 2 screens)
    SDL_Rect image_area = { .x = 40, .y = 60, .w = 400, .h = 400 };

    // Buttons of screen 0 (menu)
    struct button exemple   = { { 480,  60, 260, 60 }, "EXEMPLE" };
    struct button parcourir = { { 480, 150, 260, 60 }, "PARCOURIR" };
    struct button ouvrir    = { { 480, 240, 260, 60 }, "OUVRIR" };
    struct button quit      = { { 620, 500, 120, 60 }, "QUIT" };

    // Buttons of screen 1 (solver)
    struct button resoudre  = { { 480, 100, 260, 100 }, "RESOUDRE" };
    struct button retour    = { { 480, 480, 130,  60 }, "RETOUR" };

    int screen = 0;     // current screen: 0 = menu, 1 = solver
    int running = 1;    // main loop stops when it becomes 0
    SDL_Event event;

    while (running)
    {
        // Events
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
                running = 0;

            if (event.type == SDL_KEYDOWN
                && event.key.keysym.sym == SDLK_ESCAPE)
                running = 0;

            if (event.type == SDL_MOUSEBUTTONDOWN)
            {
                int x = event.button.x;
                int y = event.button.y;

                // Quit is at the same place on both screens
                if (is_inside(&quit.rect, x, y))
                    running = 0;
                else if (screen == 0 && is_inside(&ouvrir.rect, x, y))
                    screen = 1;     // does not open anything for now
                else if (screen == 1 && is_inside(&retour.rect, x, y))
                    screen = 0;
            }
        }

        // Drawing: background first, then the current screen
        SDL_SetRenderDrawColor(renderer, 30, 30, 46, 255);
        SDL_RenderClear(renderer);

        if (screen == 0)
        {
            draw_image_area(renderer, &image_area, "APERCU DE L'IMAGE");
            draw_button(renderer, &exemple);
            draw_button(renderer, &parcourir);
            draw_button(renderer, &ouvrir);
            draw_button(renderer, &quit);
        }
        else
        {
            draw_image_area(renderer, &image_area, "IMAGE");
            draw_button(renderer, &resoudre);
            draw_button(renderer, &retour);
            draw_button(renderer, &quit);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);  // ~60 frames per second
    }

    // Free all SDL resources (reverse order of creation)
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
