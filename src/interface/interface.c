#define _POSIX_C_SOURCE 200809L

#include <interface/interface.h>
#include <interface/utils_interface.h>
#include <pipeline/pipeline.h>
#include <solver/search_word.h>

#include <stdio.h>
#include <sys/stat.h>

#define EXAMPLE_PATH "images/level_1_image_1.png"

// Text of the info screen: the font only has letters and the apostrophe
static const char *INFO[] = {
    "COMMENT CA MARCHE",
    "",
    "EXEMPLE     CHARGE UNE GRILLE D'EXEMPLE",
    "PARCOURIR   CHOISIT UNE IMAGE",
    "OUVRIR      AFFICHE L'IMAGE CHOISIE",
    "RESOUDRE    BARRE LES MOTS SUR L'IMAGE",
    "SAUVEGARDER ENREGISTRE LE RESULTAT",
    "            DANS LE DOSSIER RESULTATS",
    "",
    "TU PEUX AUSSI GLISSER UNE IMAGE",
    "SUR LA FENETRE",
};

// Draw a red line, 5 pixels thick, between the centers of two cells
static void draw_line(Image *image, Rect a, Rect b)
{
    int x0 = a.x + a.w / 2, y0 = a.y + a.h / 2;
    int x1 = b.x + b.w / 2, y1 = b.y + b.h / 2;
    int steps = SDL_max(SDL_max(abs(x1 - x0), abs(y1 - y0)), 1);

    for (int i = 0; i <= steps; i++)
    {
        int x = x0 + (x1 - x0) * i / steps;
        int y = y0 + (y1 - y0) * i / steps;
        for (int py = y - 2; py <= y + 2; py++)
            for (int px = x - 2; px <= x + 2; px++)
                if (px >= 0 && py >= 0 && px < (int)image->width
                    && py < (int)image->height)
                    image->color_pixels[py * image->width + px] =
                        (ColoredPixel){ 255, 0, 0, 255 };
    }
}

// Detect the grid of the current image, cross out each word on the annotated
// copy and print its coordinates. Return 1 on success, 0 otherwise
static int solve_current(SDL_Renderer *renderer, struct loaded *cur,
    Detection *d)
{
    free_detection(d);
    if (detect(cur->path, d))
    {
        printf("No grid found in %s\n", cur->path);
        return 0;
    }

    for (size_t i = 0; i < d->nb_words; i++)
    {
        Search_result r = search_word(d->grid, d->rows, d->words[i]);
        Coordinates c = r.coordinates;
        if (r.status == STATUS_FOUND)
        {
            draw_line(d->annotated, d->cells[c.y_0 * d->cols + c.x_0],
                d->cells[c.y_1 * d->cols + c.x_1]);
            printf("%s (%d,%d)(%d,%d)\n", d->words[i],
                c.x_0, c.y_0, c.x_1, c.y_1);
        }
        else
            printf("%s Not found\n", d->words[i]);
    }

    SDL_Texture *texture = image_to_texture(renderer, d->annotated);
    if (texture != NULL)
    {
        if (cur->texture != NULL)
            SDL_DestroyTexture(cur->texture);
        cur->texture = texture;
    }
    return 1;
}

// Write the solved image and the positions of the words in resultats/
// Return 1 on success, 0 otherwise
static int save_results(Detection *d, const char *path)
{
    mkdir("resultats", 0755);   // fails without harm if it already exists

    // File name without its folder
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;

    if (strlen(name) >= PATH_MAX_LEN)
        return 0;

    char out[PATH_MAX_LEN + 32];
    snprintf(out, sizeof(out), "resultats/%.*s_resolu.png",
        PATH_MAX_LEN - 1, name);
    if (save_image(d->annotated, out, COLOR))
        return 0;

    snprintf(out, sizeof(out), "resultats/%.*s_mots.txt",
        PATH_MAX_LEN - 1, name);
    FILE *f = fopen(out, "w");
    if (f == NULL)
        return 0;
    for (size_t i = 0; i < d->nb_words; i++)
    {
        Search_result r = search_word(d->grid, d->rows, d->words[i]);
        Coordinates c = r.coordinates;
        if (r.status == STATUS_FOUND)
            fprintf(f, "%s (%d,%d)(%d,%d)\n", d->words[i],
                c.x_0, c.y_0, c.x_1, c.y_1);
        else
            fprintf(f, "%s Not found\n", d->words[i]);
    }
    return fclose(f) == 0;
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
    struct button sauver    = { { 480, 220, 260, 100 }, "SAUVEGARDER" };
    struct button retour    = { { 480, 500, 120,  60 }, "RETOUR" };

    // Bottom left button of screens 0 and 1
    struct button info      = { {  40, 500, 120, 60 }, "INFO" };

    struct loaded cur = { NULL, NULL, "", 0 };

    Detection detection = { 0 };
    int solved = 0;     // 1 if detection holds the current image's solution

    // current screen: 0 = menu, 1 = solver, 2 = info
    int screen = 0;
    int previous = 0;   // screen to go back to from info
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
                if (!cur.error)
                    solved = 0;
            }

            if (event.type == SDL_MOUSEBUTTONDOWN)
            {
                int x = event.button.x;
                int y = event.button.y;

                // Quit is at the same place on every screen
                if (is_inside(&quit.rect, x, y))
                    running = 0;
                else if (screen == 2)
                {
                    if (is_inside(&retour.rect, x, y))
                        screen = previous;
                }
                else if (is_inside(&info.rect, x, y))
                {
                    previous = screen;
                    screen = 2;
                }
                else if (screen == 0 && is_inside(&exemple.rect, x, y))
                {
                    set_image(renderer, &cur, EXAMPLE_PATH);
                    if (!cur.error)
                        solved = 0;
                }
                else if (screen == 0 && is_inside(&parcourir.rect, x, y))
                {
                    char path[PATH_MAX_LEN];
                    if (browse(path, sizeof(path)))
                    {
                        set_image(renderer, &cur, path);
                        if (!cur.error)
                            solved = 0;
                    }
                }
                else if (screen == 0 && is_inside(&ouvrir.rect, x, y))
                {
                    if (cur.image != NULL)  // needs an image to go further
                    {
                        screen = 1;
                        resoudre.label = "RESOUDRE";
                        sauver.label = "SAUVEGARDER";
                    }
                }
                else if (screen == 1 && is_inside(&resoudre.rect, x, y))
                {
                    solved = solve_current(renderer, &cur, &detection);
                    resoudre.label = solved ? "RESOUDRE" : "ECHEC";
                    sauver.label = "SAUVEGARDER";
                }
                else if (screen == 1 && is_inside(&sauver.rect, x, y)
                    && solved)
                    sauver.label = save_results(&detection, cur.path)
                        ? "SAUVE" : "ECHEC";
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
        else if (screen == 1)
        {
            draw_picture(renderer, &image_area, &cur, "IMAGE");
            draw_button(renderer, &resoudre);
            draw_button(renderer, &sauver);
            draw_button(renderer, &retour);
            draw_button(renderer, &quit);
        }
        else
        {
            // Light background: draw_text writes in dark
            SDL_Rect page = { 40, 40, 700, 420 };
            SDL_SetRenderDrawColor(renderer, 235, 235, 245, 255);
            SDL_RenderFillRect(renderer, &page);
            for (size_t i = 0; i < sizeof(INFO) / sizeof(INFO[0]); i++)
                draw_text(renderer, INFO[i], 60, 60 + (int)i * 30, 2);
            draw_button(renderer, &retour);
            draw_button(renderer, &quit);
        }
        if (screen != 2)
            draw_button(renderer, &info);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);  // ~60 frames per second
    }

    // Free all resources (reverse order of creation)
    free_detection(&detection);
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
