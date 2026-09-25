struct colored_pixel {
    unsigned int r,g,b;
};

struct gray_pixel {
    unsigned int gray;
};

enum image_type {
    COLOR,
    GRAY,
};

typedef struct {
    int width, height;
    char mnumber[2];
    int maxcolor;
    enum image_type image_type;
    struct colored_pixel *color_pixels;
    struct gray_pixel *gray_pixels;
} Image;

Image *create_image(
    int width,
    int height,
    char mnumber[2],
    int maxcolor,
    enum image_type image_type,
    void *pixels
);

void free_image(Image *image);

Image *load_image(char *file_name);