#include <image/rotate.h>

#include <math.h>
#include <stdlib.h>

// Nearest pixel to (x, y), white if outside (centers at integer coordinates)
static ColoredPixel sample_colored(const ColoredPixel *src, size_t width,
    size_t height, float x, float y)
{
    ColoredPixel outside = { 255, 255, 255, 255 };
    if (x < -0.5 || y < -0.5 || x >= width - 0.5 || y >= height - 0.5)
        return outside;
    return src[(size_t)(y + 0.5) * width + (size_t)(x + 0.5)];
}

int rotate_image(Image *image, float angle)
{
    if (image == NULL || image->color_pixels == NULL
        || image->width == 0 || image->height == 0)
        return -1;

    float radians = angle * M_PI / 180.0;
    float cos_a = cos(radians);
    float sin_a = sin(radians);
    size_t old_w = image->width;
    size_t old_h = image->height;

    size_t new_w = (size_t)round(fabs(old_w * cos_a) + fabs(old_h * sin_a));
    size_t new_h = (size_t)round(fabs(old_w * sin_a) + fabs(old_h * cos_a));

    ColoredPixel *rotated = malloc(new_w * new_h * sizeof(*rotated));
    if (rotated == NULL)
        return -1;

    float old_half_w = (old_w - 1) / 2.0;
    float old_half_h = (old_h - 1) / 2.0;
    float new_half_w = (new_w - 1) / 2.0;
    float new_half_h = (new_h - 1) / 2.0;
    for (size_t y = 0; y < new_h; y++)
    {
        for (size_t x = 0; x < new_w; x++)
        {
            float dx = x - new_half_w;
            float dy = y - new_half_h;
            float sx = dx * cos_a + dy * sin_a + old_half_w;
            float sy = dy * cos_a - dx * sin_a + old_half_h;
            rotated[y * new_w + x] = sample_colored(image->color_pixels,
                old_w, old_h, sx, sy);
        }
    }

    free(image->color_pixels);
    free(image->gray_pixels);
    free(image->binary_pixels);
    image->color_pixels = rotated;
    image->gray_pixels = NULL;
    image->binary_pixels = NULL;
    image->width = new_w;
    image->height = new_h;
    return 0;
}
