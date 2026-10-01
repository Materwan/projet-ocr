#include "../include/utils_image.h"

int main(void)
{
    Image *image = load_image("pictures/level_1_image_1.png");
    if (image == NULL)
        return 1;

    image_to_gray(image);
    if (save_image(image, "tests/bin/gris.png") != 0)
    {
        free(image->pixels);
        free(image);
        return 1;
    }

    free(image->pixels);
    free(image);
    return 0;
}