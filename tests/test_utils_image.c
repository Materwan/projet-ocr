#include "../include/preprocessing.h"

int main(void)
{
    Image *image = load_image("pictures/level_1_image_1.png");
    if (image == NULL)
        return 1;

    image_to_gray(image);
    if (save_image(image, "tests/bin/gris.png", GRAY) != 0)
    {
        free(image->gray_pixels);
        free(image->color_pixels);
        free(image);
        return 1;
    }

    free(image->gray_pixels);
    free(image->color_pixels);
    free(image);
    return 0;
}