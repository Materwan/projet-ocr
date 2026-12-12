#include <interface/interface.h>
#include <interface/utils_interface.h>
#include <pipeline/pipeline.h>
#include <solver/search_word.h>

#define EXAMPLE_PATH "images/level_1_image_1.png"

// Detect the grid of the current image, show the annotated copy and print
// the coordinates of each word
static void solve_current(SDL_Renderer *renderer, struct loaded *cur)
{
    if (cur->image == NULL)
        return;

    Detection d;
    if (detect(cur->path, &d))
    {
        printf("No grid found in %s\n", cur->path);
        return;
    }

    SDL_Texture *texture = image_to_texture(renderer, d.annotated);
    if (texture != NULL)
    {
        if (cur->texture != NULL)
            SDL_DestroyTexture(cur->texture);
        cur->texture = texture;
    }

    for (size_t i = 0; i < d.nb_words; i++)
    {
        Search_result r = search_word(d.grid, d.rows, d.words[i]);
        if (r.status == STATUS_FOUND)
            printf("%s (%d,%d)(%d,%d)\n", d.words[i],
                r.coordinates.x_0, r.coordinates.y_0,
                r.coordinates.x_1, r.coordinates.y_1);
        else
            printf("%s Not found\n", d.words[i]);
    }

    free_detection(&d);
}

int interface(void)
{
    // The model is loaded once, before the window opens
    if (pipeline_init("./model"))
        errx(EXIT_FAILURE, "Model not loaded");

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        errx(EXIT_FAILURE, "SDL_Init: %s", SDL_GetError());
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);

    SDL_Window *window = SDL_CreateWindow("OCR Word Search Solver",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, 0);
    if (window == NULL)
    {
        // Copy the message before SDL_Quit() invalidates it
        char msg[256];
        SDL_snprintf(msg, sizeof(msg), "%s", SDL_GetError());
        IMG_Quit();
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
        IMG_Quit();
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

    struct loaded cur = { NULL, NULL, "", 0 };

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

            // A file dropped on the window
            if (event.type == SDL_DROPFILE)
            {
                set_image(renderer, &cur, event.drop.file);
                SDL_free(event.drop.file);
            }

            if (event.type == SDL_MOUSEBUTTONDOWN)
            {
                int x = event.button.x;
                int y = event.button.y;

                // Quit is at the same place on both screens
                if (is_inside(&quit.rect, x, y))
                    running = 0;
                else if (screen == 0 && is_inside(&exemple.rect, x, y))
                    set_image(renderer, &cur, EXAMPLE_PATH);
                else if (screen == 0 && is_inside(&parcourir.rect, x, y))
                {
                    char path[PATH_MAX_LEN];
                    if (browse(path, sizeof(path)))
                        set_image(renderer, &cur, path);
                }
                else if (screen == 0 && is_inside(&ouvrir.rect, x, y))
                {
                    if (cur.image != NULL)  // needs an image to go further
                        screen = 1;
                }
                else if (screen == 1 && is_inside(&resoudre.rect, x, y))
                    solve_current(renderer, &cur);
                else if (screen == 1 && is_inside(&retour.rect, x, y))
                    screen = 0;
            }
        }

        // Drawing: background first, then the current screen
        SDL_SetRenderDrawColor(renderer, 30, 30, 46, 255);
        SDL_RenderClear(renderer);

        if (screen == 0)
        {
            draw_picture(renderer, &image_area, &cur, "APERCU DE L'IMAGE");
            draw_button(renderer, &exemple);
            draw_button(renderer, &parcourir);
            draw_button(renderer, &ouvrir);
            draw_button(renderer, &quit);
        }
        else
        {
            draw_picture(renderer, &image_area, &cur, "IMAGE");
            draw_button(renderer, &resoudre);
            draw_button(renderer, &retour);
            draw_button(renderer, &quit);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);  // ~60 frames per second
    }

    // Free all resources (reverse order of creation)
    if (cur.texture != NULL)
        SDL_DestroyTexture(cur.texture);
    if (cur.image != NULL)
        free_image(cur.image);
    pipeline_free();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
    return 0;
}
