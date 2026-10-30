#include "../include/image.h"

int main(void)
{
    Image *image = load_image("images/level_2_image_1.png");
    if (image == NULL)
        return 1;

    if (rotate_image(image, -25.0) != 0)
    {
        free_image(image);
        return 1;
    }
    
    if (save_image(image, "images/level_2_image_1_rotated.png", COLOR) != 0)
    {
        free_image(image);
        return 1;
    }

    image_to_gray(image);
    if (save_image(image, "images/level_2_image_1_grey.png", GRAY) != 0)
    {
        free_image(image);
        return 1;
    }

    gray_image_to_binary(image);
    if (save_image(image, "images/level_2_image_1_binary.png", BINARY) != 0)
    {
        free_image(image);
        return 1;
    }

    free_image(image);
    return 0;
}