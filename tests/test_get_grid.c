#include "../include/image.h"
#include "../include/get_grid.h"

int main(void)
{
    //Load image
    Image *image_black = load_image("bin/level_1_image_1_binary.png");
    if (image_black == NULL)
        return 1;
    image_to_gray(image_black);
    gray_image_to_binary(image_black);
    array * image = binary_image_to_array(image_black);
    free_image(image_black);
    if (!image) return 1;

    //Test count black pixel per line
    size_t * line = get_number_black_pixel_per_line(image);
    if (!line) {free_array(image); return 1;}
    printf("===get_number_black_pixel_per_line test===\n");
    for (size_t x = 0; x < image->shape[1]; x++)
        printf("%ld,",line[x]);
    printf("\n\n");

    //Test count black pixel per column
    size_t * column = get_number_black_pixel_per_column(image);
    if (!column) {free_array(image); free(line); return 1;}
    printf("===get_number_black_pixel_per_column test===\n");
    for (size_t x = 0; x < image->shape[0]; x++)
        printf("%ld,",column[x]);
    printf("\n\n");

    //Initialisation grid line and column
    size_t * grid_l = malloc(image->shape[1]*sizeof(size_t));
    if (!grid_l) {free_array(image); free(line); free(column); return 1;}
    size_t * grid_c = malloc(image->shape[0]*sizeof(size_t));
    if (!grid_c) 
    {
        free_array(image);
        free(line);
        free(column);
        free(grid_l);
        return 1;
    }

    //Test detection of line
    size_t size_l = detect_line_column(line,
        image->shape[1],
        grid_l,
        0.75*image->shape[0]);
    printf("===detect_line_column test with line and percent = 0.75===\n");
    printf("size_l= %ld\n",size_l);
    for (size_t x = 0; x < size_l; x++)
        printf("%ld,",grid_l[x]);
    printf("\n\n");
    
    //Test detection of column
    size_t size_c = detect_line_column(column,
        image->shape[0],
        grid_c,
        0.25*image->shape[1]);
    printf("===detect_line_column test with column and percent = 0.25===\n");
    printf("size_c= %ld\n",size_c);
    for (size_t x = 0; x < size_c; x++)
        printf("%ld,",grid_c[x]);
    printf("\n\n");
    
    free(line);
    free(column);

    //Test clean up of line 
    size_l = get_clean_line(image,grid_l,0.75,10);
    printf("===get_clean_line test with percent= 0.75 and margin= 20===\n");
    printf("size_l= %ld\n",size_l);
    for (size_t x = 0; x < size_l; x++)
        printf("%ld, ",grid_l[x]);
    printf("\n\n");
    free(grid_l);

    //Test clean up of column
    size_c = get_clean_column(image,grid_c,0.25,10);
    printf("===get_clean_column test with percent= 0.25 and margin= 20===\n");
    printf("size_c= %ld\n",size_c);
    for (size_t x = 0; x < size_c; x++)
        printf("%ld, ",grid_c[x]);
    printf("\n\n");
    free(grid_c);
    
    free_array(image);
    return 0;
}