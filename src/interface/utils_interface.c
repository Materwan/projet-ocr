#define _POSIX_C_SOURCE 200809L

#include <interface/utils_interface.h>

#include <stdio.h>

static const char LETTERS[] = FONT_LETTERS;
static const unsigned char FONT[][7] = FONT_GLYPHS;

void draw_text(SDL_Renderer *renderer,
const char *text, int x, int y, int size){
    SDL_SetRenderDrawColor(renderer, 30, 30, 46, 255);
    for(int i = 0; text[i] != '\0'; i++){
        // Search the letter in LETTERS
        const char *found = strchr(LETTERS, text[i]);
        if (found == NULL)
            continue;
        int index = found - LETTERS;
        for (int row = 0; row < 7; row++)
        {
            for (int col = 0; col < 5; col++)
            {
                // Test the bit of this column: draw a "pixel" if it is set
                if (FONT[index][row] & (1 << (4 - col)))
                {
                    // 6 = 5 columns of the letter + 1 column of spacing
                    SDL_Rect pixel = { .x = x + (i * 6 + col) * size,
                                       .y = y + row * size,
                                       .w = size, .h = size };
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
    }
}

void draw_button(SDL_Renderer *renderer, struct button *b)
{
    SDL_SetRenderDrawColor(renderer, 255, 110, 0, 255); // fluorescent orange
    SDL_RenderFillRect(renderer, &b->rect);

    // Size of the text in pixels (the last letter has no spacing after it)
    int size = 3;
    int text_w = strlen(b->label) * 6 * size - size;
    int text_h = 7 * size;
    draw_text(renderer, b->label,
              b->rect.x + (b->rect.w - text_w) / 2,
              b->rect.y + (b->rect.h - text_h) / 2,
              size);
}

void draw_image_area(SDL_Renderer *renderer, SDL_Rect *area, const char *label)
{
    // Grey background
    SDL_SetRenderDrawColor(renderer, 60, 60, 80, 255);
    SDL_RenderFillRect(renderer, area);
    // Orange border
    SDL_SetRenderDrawColor(renderer, 255, 110, 0, 255);
    SDL_RenderDrawRect(renderer, area);

    // Label centered in the area
    int size = 2;
    int text_w = strlen(label) * 6 * size - size;
    int text_h = 7 * size;
    draw_text(renderer, label,
              area->x + (area->w - text_w) / 2,
              area->y + (area->h - text_h) / 2,
              size);
}



int is_inside(SDL_Rect *rect, int x, int y)
{
    return x >= rect->x && x < rect->x + rect->w
        && y >= rect->y && y < rect->y + rect->h;
}

SDL_Texture *image_to_texture(SDL_Renderer *renderer, Image *image)
{
    if (renderer == NULL || image == NULL || image->color_pixels == NULL)
        return NULL;

    SDL_Texture *texture = SDL_CreateTexture(renderer,
        SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
        (int)image->width, (int)image->height);
    if (texture == NULL)
        return NULL;

    // ColoredPixel is r, g, b, a: same memory layout as RGBA32
    if (SDL_UpdateTexture(texture, NULL, image->color_pixels,
        (int)(image->width * sizeof(ColoredPixel))) != 0)
    {
        SDL_DestroyTexture(texture);
        return NULL;
    }
    return texture;
}

void draw_texture_fit(SDL_Renderer *renderer, SDL_Texture *texture,
    SDL_Rect *area, size_t w, size_t h)
{
    if (texture == NULL || w == 0 || h == 0)
        return;

    double scale_x = (double)area->w / (double)w;
    double scale_y = (double)area->h / (double)h;
    double scale = scale_x < scale_y ? scale_x : scale_y;

    int dst_w = (int)(w * scale);
    int dst_h = (int)(h * scale);
    if (dst_w < 1) dst_w = 1;
    if (dst_h < 1) dst_h = 1;

    SDL_Rect dst = { .x = area->x + (area->w - dst_w) / 2,
                     .y = area->y + (area->h - dst_h) / 2,
                     .w = dst_w, .h = dst_h };
    SDL_RenderCopy(renderer, texture, NULL, &dst);
}

void set_image(SDL_Renderer *renderer, struct loaded *cur, const char *path)
{
    char new_path[PATH_MAX_LEN];
    snprintf(new_path, sizeof(new_path), "%s", path);

    Image *image = load_image(new_path);
    SDL_Texture *texture = image_to_texture(renderer, image);
    if (image == NULL || texture == NULL)
    {
        if (image != NULL)
            free_image(image);
        cur->error = 1;
        return;
    }

    if (cur->texture != NULL)
        SDL_DestroyTexture(cur->texture);
    if (cur->image != NULL)
        free_image(cur->image);

    snprintf(cur->path, sizeof(cur->path), "%s", new_path);
    image->filename = cur->path;
    cur->image = image;
    cur->texture = texture;
    cur->error = 0;
}

int browse(char *path, size_t size)
{
    FILE *p = popen("zenity --file-selection 2>/dev/null", "r");
    if (p == NULL)
        return 0;
    char *res = fgets(path, (int)size, p);
    pclose(p);
    if (res == NULL)
        return 0;
    path[strcspn(path, "\r\n")] = '\0';
    return path[0] != '\0';
}

void draw_picture(SDL_Renderer *renderer, SDL_Rect *area,
    struct loaded *cur, const char *empty_label)
{
    if (cur->image != NULL)
    {
        draw_image_area(renderer, area, "");
        int w = 0, h = 0;
        SDL_QueryTexture(cur->texture, NULL, NULL, &w, &h);
        draw_texture_fit(renderer, cur->texture, area, w, h);
    }
    else
        draw_image_area(renderer, area, cur->error ? "ERREUR" : empty_label);
}
