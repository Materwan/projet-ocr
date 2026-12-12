#define _POSIX_C_SOURCE 200809L

#include <interface/interface.h>
#include <interface/utils_interface.h>
#include <image/rotate.h>
#include <pipeline/pipeline.h>
#include <solver/search_word.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#define EXAMPLE_PATH "images/level_1_image_1.png"

// Text of the info screen: the font only has letters and the apostrophe
static const char *INFO[] = {
    "COMMENT CA MARCHE",
    "",
    "EXEMPLE     CHARGE UNE GRILLE D'EXEMPLE",
    "PARCOURIR   CHOISIT UNE IMAGE",
    "OUVRIR      AFFICHE L'IMAGE CHOISIE",
    "PIVOTER     TOURNE DE L'ANGLE TAPE",
    "REDRESSER   TOURNE AUTOMATIQUEMENT",
    "CONTRASTE   ET  NETTOYER  CORRIGENT",
    "ANNULER     REVIENT A L'IMAGE D'ORIGINE",
    "RESOUDRE    ENTOURE LES MOTS SUR L'IMAGE",
    "SAUVEGARDER ENREGISTRE LE RESULTAT",
    "            DANS LE DOSSIER RESULTATS",
    "TU PEUX AUSSI GLISSER UNE IMAGE",
};

// Circle a word: red outline, 3 pixels thick, at distance radius of the
// segment joining the centers of its first and last cells
static void circle_word(Image *image, Rect a, Rect b, double radius)
{
    double x0 = a.x + a.w / 2.0, y0 = a.y + a.h / 2.0;
    double dx = b.x + b.w / 2.0 - x0, dy = b.y + b.h / 2.0 - y0;
    double len2 = dx * dx + dy * dy;

    for (size_t py = 0; py < image->height; py++)
        for (size_t px = 0; px < image->width; px++)
        {
            // t: closest point of the segment, 0 = first cell, 1 = last
            double t = len2 > 0 ? ((px - x0) * dx + (py - y0) * dy) / len2 : 0;
            t = SDL_clamp(t, 0.0, 1.0);
            double dist = hypot(px - x0 - t * dx, py - y0 - t * dy);
            if (fabs(dist - radius) <= 1.5)
                image->color_pixels[py * image->width + px] =
                    (ColoredPixel){ 255, 0, 0, 255 };
        }
}

// Radius of the outlines: a bit less than half the space between two letters
static double word_radius(const Detection *d)
{
    Rect first = d->cells[0];
    Rect right = d->cells[d->cols - 1];
    Rect bottom = d->cells[(d->rows - 1) * d->cols];
    double step_x = (right.x + right.w / 2.0 - first.x - first.w / 2.0)
        / (d->cols - 1);
    double step_y = (bottom.y + bottom.h / 2.0 - first.y - first.h / 2.0)
        / (d->rows - 1);
    return 0.45 * SDL_min(step_x, step_y);
}

enum correction { ROTATE, DESKEW, CONTRAST, CLEAN };

// Apply a correction to the current image and display the result
// angle is only used by ROTATE. Return 1 on success, 0 otherwise
static int correct_current(SDL_Renderer *renderer, struct loaded *cur,
    enum correction kind, const char *angle)
{
    int failed = 1;
    char *end;
    float degrees;

    switch (kind)
    {
    case ROTATE:
        degrees = strtof(angle, &end);
        failed = end == angle || *end != '\0' || !isfinite(degrees)
            || rotate_image(cur->image, degrees);
        break;
    case DESKEW:
        failed = deskew_image(cur->image, NULL);
        break;
    case CONTRAST:
        failed = stretch_contrast(cur->image);
        break;
    case CLEAN:
        failed = clean_image(cur->image);
        break;
    }
    if (failed)
        return 0;

    SDL_Texture *texture = image_to_texture(renderer, cur->image);
    if (texture == NULL)
        return 0;
    SDL_DestroyTexture(cur->texture);
    cur->texture = texture;
    return 1;
}

// Keep in angle only what can be a number: digits, sign, decimal point
static void type_angle(char *angle, size_t size, const char *text)
{
    for (; *text != '\0'; text++)
    {
        size_t len = strlen(angle);
        char c = *text == ',' ? '.' : *text;
        if (len + 1 < size && strchr("0123456789-.", c) != NULL)
        {
            angle[len] = c;
            angle[len + 1] = '\0';
        }
    }
}

// Detect the grid of the current image, circle each word on the annotated
// copy and print its coordinates. Return 1 on success, 0 otherwise
static int solve_current(SDL_Renderer *renderer, struct loaded *cur,
    Detection *d)
{
    free_detection(d);
    if (detect_image(cur->image, d))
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
            circle_word(d->annotated, d->cells[c.y_0 * d->cols + c.x_0],
                d->cells[c.y_1 * d->cols + c.x_1], word_radius(d));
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
    struct button example   = { { 480,  60, 260, 60 }, "EXEMPLE" };
    struct button browse_b  = { { 480, 150, 260, 60 }, "PARCOURIR" };
    struct button open_b    = { { 480, 240, 260, 60 }, "OUVRIR" };
    struct button quit      = { { 620, 500, 120, 60 }, "QUIT" };

    // Buttons of screen 1 (solver)
    struct button rotate    = { { 480, 112, 260,  44 }, "PIVOTER" };
    struct button deskew    = { { 480, 164, 260,  44 }, "REDRESSER" };
    struct button contrast  = { { 480, 216, 260,  44 }, "CONTRASTE" };
    struct button clean     = { { 480, 268, 260,  44 }, "NETTOYER" };
    struct button undo      = { { 480, 320, 260,  44 }, "ANNULER" };
    struct button solve     = { { 480, 372, 260,  44 }, "RESOUDRE" };
    struct button save      = { { 480, 424, 260,  44 }, "SAUVEGARDER" };

    // Rotation angle typed on the keyboard, in degrees (clockwise)
    char angle[8] = "";
    SDL_Rect angle_area = { 480, 60, 260, 44 };
    struct button back      = { { 480, 500, 120,  60 }, "RETOUR" };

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

            if (screen == 1 && event.type == SDL_TEXTINPUT)
                type_angle(angle, sizeof(angle), event.text.text);
            if (screen == 1 && event.type == SDL_KEYDOWN
                && event.key.keysym.sym == SDLK_BACKSPACE && angle[0])
                angle[strlen(angle) - 1] = '\0';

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
                    if (is_inside(&back.rect, x, y))
                        screen = previous;
                }
                else if (is_inside(&info.rect, x, y))
                {
                    previous = screen;
                    screen = 2;
                }
                else if (screen == 0 && is_inside(&example.rect, x, y))
                {
                    set_image(renderer, &cur, EXAMPLE_PATH);
                    if (!cur.error)
                        solved = 0;
                }
                else if (screen == 0 && is_inside(&browse_b.rect, x, y))
                {
                    char path[PATH_MAX_LEN];
                    if (browse(path, sizeof(path)))
                    {
                        set_image(renderer, &cur, path);
                        if (!cur.error)
                            solved = 0;
                    }
                }
                else if (screen == 0 && is_inside(&open_b.rect, x, y))
                {
                    if (cur.image != NULL)  // needs an image to go further
                    {
                        screen = 1;
                        solve.label = "RESOUDRE";
                        save.label = "SAUVEGARDER";
                    }
                }
                else if (screen == 1 && (is_inside(&rotate.rect, x, y)
                    || is_inside(&deskew.rect, x, y)
                    || is_inside(&contrast.rect, x, y)
                    || is_inside(&clean.rect, x, y)))
                {
                    enum correction kind =
                        is_inside(&rotate.rect, x, y) ? ROTATE :
                        is_inside(&deskew.rect, x, y) ? DESKEW :
                        is_inside(&contrast.rect, x, y) ? CONTRAST : CLEAN;
                    if (correct_current(renderer, &cur, kind, angle))
                    {
                        solved = 0;
                        solve.label = "RESOUDRE";
                        save.label = "SAUVEGARDER";
                    }
                }
                else if (screen == 1 && is_inside(&undo.rect, x, y))
                {
                    set_image(renderer, &cur, cur.path);
                    solved = 0;
                    solve.label = "RESOUDRE";
                    save.label = "SAUVEGARDER";
                }
                else if (screen == 1 && is_inside(&solve.rect, x, y))
                {
                    solved = solve_current(renderer, &cur, &detection);
                    solve.label = solved ? "RESOUDRE" : "ECHEC";
                    save.label = "SAUVEGARDER";
                }
                else if (screen == 1 && is_inside(&save.rect, x, y)
                    && solved)
                    save.label = save_results(&detection, cur.path)
                        ? "SAUVE" : "ECHEC";
                else if (screen == 1 && is_inside(&back.rect, x, y))
                    screen = 0;
            }
        }

        // Drawing: background first, then the current screen
        SDL_SetRenderDrawColor(renderer, 30, 30, 46, 255);
        SDL_RenderClear(renderer);

        if (screen == 0)
        {
            draw_picture(renderer, &image_area, &cur, "APERCU DE L'IMAGE");
            draw_button(renderer, &example);
            draw_button(renderer, &browse_b);
            draw_button(renderer, &open_b);
            draw_button(renderer, &quit);
        }
        else if (screen == 1)
        {
            draw_picture(renderer, &image_area, &cur, "IMAGE");
            char field[sizeof(angle) + 6];
            snprintf(field, sizeof(field), "ANGLE %s", angle);
            SDL_SetRenderDrawColor(renderer, 235, 235, 245, 255);
            SDL_RenderFillRect(renderer, &angle_area);
            draw_text(renderer, field, angle_area.x + 12,
                angle_area.y + 12, 3);
            draw_button(renderer, &rotate);
            draw_button(renderer, &deskew);
            draw_button(renderer, &contrast);
            draw_button(renderer, &clean);
            draw_button(renderer, &undo);
            draw_button(renderer, &solve);
            draw_button(renderer, &save);
            draw_button(renderer, &back);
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
            draw_button(renderer, &back);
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
