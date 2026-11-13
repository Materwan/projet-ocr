#include <interface/utils_interface.h>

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
