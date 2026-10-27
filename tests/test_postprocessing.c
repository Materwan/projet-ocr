#include "../include/postprocessing.h"
#include "../include/preprocessing.h"

int main(void) {

    Image *image = load_image("bin/image_test.png");
    
    if (!image) return 1;

    if (image_to_gray(image))
    {
        free_image(image);
        return 1;
    }

    array* gray_array = gray_image_to_array(image);

    free_image(image);

    if (!gray_array) return 1;

    size_t *pos = malloc(sizeof(size_t) * 2);

    size_t *shape1 = malloc(sizeof(size_t) * 2);
    shape1[0] = 3;
    shape1[1] = 3;

    size_t *shape2 = malloc(sizeof(size_t) * 2);
    shape2[0] = 3;
    shape2[1] = 3;

    array *kernel_horizontal = array_fill(shape1,2,0.0);

    pos[0] = 1;
    for(size_t i = 0;i<3;i++)
    {
        pos[1] = i;
        *get_array_elt(kernel_horizontal,pos) = 1.0;
    }

    array *kernel_vertical = array_fill(shape2,2,0.0);

    pos[1] = 1;
    for(size_t i = 0;i<3;i++)
    {
        pos[0] = i;
        *get_array_elt(kernel_vertical,pos) = 1.0;
    }

    array*convolution_horizontal = convolution(gray_array,
        kernel_horizontal,
        1);
    array*convolution_vertical = convolution(gray_array,
        kernel_vertical,
        1);

    print_array(gray_array);
    print_array(kernel_horizontal);
    print_array(kernel_vertical);
    print_array(convolution_horizontal);
    print_array(convolution_vertical);


    free_array(gray_array);
    free_array(kernel_horizontal);
    free_array(kernel_vertical);
    free_array(convolution_horizontal);
    free_array(convolution_vertical);
    free(pos);
    return 0;
}