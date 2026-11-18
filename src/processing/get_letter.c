#include <processing/get_letter.h>

static size_t _get_connect_rect(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect *rect)
{
    if (x >= height|| y >= width || !pixels[width * x + y].black ) return 0;

    pixels[width * x + y].black = 0;
    size_t size = 1;

    if (y < rect->y) rect->y = y;
    else if (y > rect->h) rect->h = y;
    if (x > rect->w) rect->w = x;

    if (y)
    {
        if (x)
        {
            size += _get_connect_rect(pixels,
                x - 1,
                y - 1,
                height,
                width,
                rect);
        }
        size += _get_connect_rect(pixels, x, y - 1, height, width, rect)
             + _get_connect_rect(pixels, x + 1, y - 1, height, width, rect);
    }

    if (x) size += _get_connect_rect(pixels, x - 1, y, height, width, rect)
                + _get_connect_rect(pixels, x - 1, y + 1, height, width, rect);

    size += _get_connect_rect(pixels, x, y + 1, height, width, rect)
         + _get_connect_rect(pixels, x + 1, y, height, width, rect)
         + _get_connect_rect(pixels, x + 1, y + 1, height, width, rect);

    return size;
}

size_t get_connect_rect(BinaryPixel *pixels,
    size_t x,
    size_t y,
    size_t height,
    size_t width,
    Rect **rect)
{

    * rect = malloc(sizeof(Rect));

    (*rect)->x = x;
    (*rect)->y = y;
    (*rect)->w = x;
    (*rect)->h = y;

    size_t size = _get_connect_rect(pixels, x, y, height, width, *rect);

    (*rect)->w = (*rect)->w - (*rect)->x;
    (*rect)->h = (*rect)->h - (*rect)->y;

    return size;
}

Letter * get_letter(Image * image, size_t * size)
{
    if (!size || !image || !image->binary_pixels) return NULL;

    size_t size_image = image->height * image->width;
    Letter * letters = malloc(sizeof(Letter) * (size_image / 2 + 1));
    if (!letters) return NULL;

    BinaryPixel * pixels = malloc(sizeof(BinaryPixel) * size_image);
    if (!pixels) {free(letters); return NULL;}
    memcpy(pixels, image->binary_pixels, sizeof(BinaryPixel) * size_image);

    size_t count = 0;
    Rect *rect;
    size_t nb_black;

    for (size_t x = 0; x < image->height; x++)
    {
        for (size_t y = 0; y < image->width; y++)
        {
            if (pixels[image->width * x + y].black &&
                (nb_black = get_connect_rect(pixels,
                    x,
                    y,
                    image->height,
                    image->width,
                    &rect)))
            {
                letters[count].size = nb_black;
                letters[count].rectangle = rect;
                count++;
            }
        }
    }

    free(pixels);
    *size = count;
    if (count)
    {
        Letter * tmp = realloc(letters, sizeof(Letter) * count);
        if (tmp) letters = tmp;
    }
    return letters;
}

void destroy_letters(Letter * letter, size_t size)
{
    if (!letter || !size) return;
    for (size_t i = 0; i < size; i++)
    {
        free(letter[i].rectangle);
    }
    free(letter);
    return;
}