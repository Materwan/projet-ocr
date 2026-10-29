#include "../include/preprocessing.h"

int main(void)
{
    Image *image = load_image("bin/level_3_image_2.png");
    if (image == NULL)
        return 1;

    image_to_gray(image);
    if (save_image(image, "bin/level_3_image_2_grey.png", GRAY) != 0)
    {
        free_image(image);
        return 1;
    }

    gray_image_to_binary(image);
    if (save_image(image, "bin/level_3_image_2_binary.png", BINARY) != 0)
    {
        free_image(image);
        return 1;
    }

    free_image(image);
    return 0;
}