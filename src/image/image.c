#include <image/image.h>

// A connected component below both limits is considered as noise
#define NOISE_MIN_AREA 6
#define NOISE_MIN_EXTENT 5

Image *load_image(const char *filename)
{
    SDL_Surface *loaded = IMG_Load(filename);
    if (loaded == NULL)
    {
        fprintf(stderr, "IMG_Load: %s\n", IMG_GetError());
        return NULL;
    }
    SDL_Surface *surf = SDL_ConvertSurfaceFormat(
        loaded, SDL_PIXELFORMAT_RGBA32, 0
    );
    SDL_FreeSurface(loaded);
    if (surf == NULL)
    {
        fprintf(stderr, "SDL_Convert: %s\n", SDL_GetError());
        return NULL;
    }
    Image *image = malloc(sizeof(Image));
    if (image == NULL)
    {
        SDL_FreeSurface(surf);
        return NULL;
    }
    image->height = surf->h;
    image->width = surf->w;
    image->filename = filename;
    image->gray_pixels = NULL;
    image->binary_pixels = NULL;
    image->color_pixels = malloc(
        image->height * image->width * sizeof(ColoredPixel)
    );
    if (image->color_pixels == NULL)
    {
        free(image);
        SDL_FreeSurface(surf);
        return NULL;
    }
    if (SDL_LockSurface(surf) != 0)
    {
        fprintf(stderr, "SDL_LockSurface: %s\n", SDL_GetError());
        free(image->color_pixels);
        free(image);
        SDL_FreeSurface(surf);
        return NULL;
    }
    for (size_t y = 0; y < (size_t)surf->h; y++)
    {
        ColoredPixel *dst = image->color_pixels + y * (size_t)surf->w;
        const unsigned char *src = (const unsigned char *)surf->pixels
                                 + y * (size_t)surf->pitch;
        for (size_t x = 0; x < (size_t)surf->w; x++)
        {
            Uint32 pixel_value;
            Uint8 r, g, b, a;
            memcpy(&pixel_value, src + x * sizeof(pixel_value),
                sizeof(pixel_value));
            SDL_GetRGBA(pixel_value, surf->format, &r, &g, &b, &a);
            dst[x].r = r;
            dst[x].g = g;
            dst[x].b = b;
            dst[x].a = a;
        }
    }
    SDL_UnlockSurface(surf);
    SDL_FreeSurface(surf);
    return image;
}

int image_to_gray(Image *image)
{
    if (image == NULL || image->color_pixels == NULL)
        return -1;
    size_t n = image->width * image->height;
    if (image->gray_pixels == NULL)
    {
        image->gray_pixels = malloc(n * sizeof(*image->gray_pixels));
        if (image->gray_pixels == NULL)
            return -1;
    }
    for (size_t i = 0; i < n; i++)
    {
        const ColoredPixel *p = &image->color_pixels[i];
        image->gray_pixels[i].gray = (unsigned char)(0.299 * p->r
            + 0.587 * p->g + 0.114 * p->b + 0.5);
    }
    return 0;
}

// k: the higher it is, the lower the threshold (fewer black pixels)
static int sauvola_binarize(const GrayPixel *gray, BinaryPixel *binary,
    size_t width, size_t height, double k)
{
    size_t stride = width + 1;
    double *sum = calloc(stride * (height + 1), sizeof(*sum));
    double *sum_sq = calloc(stride * (height + 1), sizeof(*sum_sq));
    if (sum == NULL || sum_sq == NULL)
    {
        free(sum);
        free(sum_sq);
        return -1;
    }

    for (size_t y = 0; y < height; y++)
    {
        for (size_t x = 0; x < width; x++)
        {
            double value = gray[y * width + x].gray;
            sum[(y + 1) * stride + x + 1] = value + sum[y * stride + x + 1]
                + sum[(y + 1) * stride + x] - sum[y * stride + x];
            sum_sq[(y + 1) * stride + x + 1] = value * value
                + sum_sq[y * stride + x + 1] + sum_sq[(y + 1) * stride + x]
                - sum_sq[y * stride + x];
        }
    }

    for (size_t y = 0; y < height; y++)
    {
        size_t y0 = (y > SAUVOLA_RADIUS ?
            y - SAUVOLA_RADIUS : 0);
        size_t y1 = (y + SAUVOLA_RADIUS < height ?
            y + SAUVOLA_RADIUS : height - 1);
        for (size_t x = 0; x < width; x++)
        {
            size_t x0 = x > SAUVOLA_RADIUS ? x - SAUVOLA_RADIUS : 0;
            size_t x1 = x + SAUVOLA_RADIUS < width ?
                x + SAUVOLA_RADIUS : width - 1;
            double count = (double)((x1 - x0 + 1) * (y1 - y0 + 1));

            double window_sum = sum[(y1 + 1) * stride + x1 + 1]
                - sum[y0 * stride + x1 + 1] - sum[(y1 + 1) * stride + x0]
                + sum[y0 * stride + x0];
            double window_sum_sq = sum_sq[(y1 + 1) * stride + x1 + 1]
                - sum_sq[y0 * stride + x1 + 1] - sum_sq[(y1 + 1) * stride + x0]
                + sum_sq[y0 * stride + x0];

            double mean = window_sum / count;
            double variance = window_sum_sq / count - mean * mean;
            if (variance < 0.0)
                variance = 0.0;
            double threshold = mean
                * (1.0 + k * (sqrt(variance) / SAUVOLA_R - 1.0));

            binary[y * width + x].black = (
                gray[y * width + x].gray <= threshold
            );
        }
    }

    free(sum);
    free(sum_sq);
    return 0;
}

// Fill component with the black pixels linked to start (its topmost pixel).
// Return their count; extent is the largest side of their bounding box.
static size_t explore_component(const BinaryPixel *binary, bool *visited,
    size_t *component, size_t start, size_t width, size_t height,
    size_t *extent)
{
    size_t size = 1;
    size_t x_min = start % width;
    size_t x_max = x_min;
    size_t y_min = start / width;
    size_t y_max = y_min;
    component[0] = start;
    visited[start] = true;

    // component is also the queue of the pixels left to explore
    for (size_t i = 0; i < size; i++)
    {
        size_t x = component[i] % width;
        size_t y = component[i] / width;
        x_min = x < x_min ? x : x_min;
        x_max = x > x_max ? x : x_max;
        y_max = y > y_max ? y : y_max;
        for (size_t ny = y > 0 ? y - 1 : 0; ny <= y + 1 && ny < height; ny++)
        {
            for (size_t nx = x > 0 ? x - 1 : 0;
                nx <= x + 1 && nx < width; nx++)
            {
                size_t neighbor = ny * width + nx;
                if (binary[neighbor].black && !visited[neighbor])
                {
                    visited[neighbor] = true;
                    component[size++] = neighbor;
                }
            }
        }
    }

    size_t box_width = x_max - x_min + 1;
    size_t box_height = y_max - y_min + 1;
    *extent = box_width > box_height ? box_width : box_height;
    return size;
}

// Erase the black components that are both small and short
static int denoise_binary(BinaryPixel *binary, size_t width, size_t height)
{
    size_t n = width * height;
    bool *visited = calloc(n, sizeof(*visited));
    size_t *component = malloc(n * sizeof(*component));
    if (visited == NULL || component == NULL)
    {
        free(visited);
        free(component);
        return -1;
    }

    for (size_t i = 0; i < n; i++)
    {
        if (!binary[i].black || visited[i])
            continue;
        size_t extent;
        size_t size = explore_component(binary, visited, component, i,
            width, height, &extent);
        if (size < NOISE_MIN_AREA && extent < NOISE_MIN_EXTENT)
        {
            for (size_t j = 0; j < size; j++)
                binary[component[j]].black = false;
        }
    }

    free(visited);
    free(component);
    return 0;
}

int gray_image_to_binary_k(Image *image, double k)
{
    if (image == NULL || image->gray_pixels == NULL)
        return -1;
    size_t n = image->width * image->height;
    if (image->binary_pixels == NULL)
    {
        image->binary_pixels = malloc(n * sizeof(*image->binary_pixels));
        if (image->binary_pixels == NULL)
            return -1;
    }
    if (sauvola_binarize(image->gray_pixels, image->binary_pixels,
            image->width, image->height, k))
        return -1;
    return denoise_binary(image->binary_pixels, image->width, image->height);
}

int gray_image_to_binary(Image *image)
{
    return gray_image_to_binary_k(image, SAUVOLA_K);
}

Image *copy_image(const Image *image)
{
    if (image == NULL || image->color_pixels == NULL)
        return NULL;
    Image *copy = calloc(1, sizeof(*copy));
    if (copy == NULL)
        return NULL;
    size_t size = image->width * image->height * sizeof(ColoredPixel);
    copy->color_pixels = malloc(size);
    if (copy->color_pixels == NULL)
    {
        free(copy);
        return NULL;
    }
    memcpy(copy->color_pixels, image->color_pixels, size);
    copy->filename = image->filename;
    copy->width = image->width;
    copy->height = image->height;
    return copy;
}

static unsigned char stretch(unsigned char value, int low, int high)
{
    int result = (value - low) * 255 / (high - low);
    return result < 0 ? 0 : result > 255 ? 255 : result;
}

int stretch_contrast(Image *image)
{
    if (image_to_gray(image))
        return -1;
    size_t n = image->width * image->height;
    size_t histogram[256] = { 0 };
    for (size_t i = 0; i < n; i++)
        histogram[image->gray_pixels[i].gray]++;

    // Bounds: the gray levels left once 1% is skipped on each side
    int low = 0, high = 255;
    for (size_t seen = histogram[low]; low < 255 && seen <= n / 100;)
        seen += histogram[++low];
    for (size_t seen = histogram[high]; high > 0 && seen <= n / 100;)
        seen += histogram[--high];
    if (high <= low)    // a single gray level: nothing to stretch
        return 0;

    for (size_t i = 0; i < n; i++)
    {
        ColoredPixel *p = &image->color_pixels[i];
        p->r = stretch(p->r, low, high);
        p->g = stretch(p->g, low, high);
        p->b = stretch(p->b, low, high);
    }
    return 0;
}

int clean_image(Image *image)
{
    if (image_to_gray(image) || gray_image_to_binary(image))
        return -1;
    size_t n = image->width * image->height;
    for (size_t i = 0; i < n; i++)
    {
        unsigned char v = image->binary_pixels[i].black ? 0 : 255;
        image->color_pixels[i] = (ColoredPixel){ v, v, v, 255 };
    }
    return 0;
}

int save_image(Image *image, const char *filename, image_type image_type)
{
    if (image == NULL || filename == NULL)
        return -1;
    if (image_type != COLOR && image_type != GRAY && image_type != BINARY)
        return -1;
    if ((image_type == COLOR && image->color_pixels == NULL)
        || (image_type == GRAY && image->gray_pixels == NULL)
        || (image_type == BINARY && image->binary_pixels == NULL))
        return -1;
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(
        0, (int)image->width, (int)image->height, 32,
        SDL_PIXELFORMAT_RGBA32);
    if (surf == NULL)
    {
        fprintf(stderr, "SDL_CreateRGBSurface: %s\n", SDL_GetError());
        return -1;
    }
    if (SDL_LockSurface(surf) != 0)
    {
        fprintf(stderr, "SDL_LockSurface: %s\n", SDL_GetError());
        SDL_FreeSurface(surf);
        return -1;
    }
    for (size_t y = 0; y < image->height; y++)
    {
        Uint32 *dst = (Uint32 *)((Uint8 *)surf->pixels + y * surf->pitch);
        for (size_t x = 0; x < image->width; x++)
        {
            size_t index = y * image->width + x;
            if (image_type == COLOR)
            {
                ColoredPixel pixel = image->color_pixels[index];
                dst[x] = SDL_MapRGBA(surf->format, pixel.r, pixel.g,
                    pixel.b, pixel.a);
            }
            else if (image_type == GRAY)
            {
                unsigned char gray = image->gray_pixels[index].gray;
                dst[x] = SDL_MapRGBA(surf->format, gray, gray, gray, 255);
            }
            else
            {
                unsigned char value = (image->binary_pixels[index].black ?
                    0 : 255);
                dst[x] = SDL_MapRGBA(surf->format, value, value, value, 255);
            }
        }
    }
    SDL_UnlockSurface(surf);
    int ret = IMG_SavePNG(surf, filename);
    SDL_FreeSurface(surf);
    if (ret != 0)
    {
        fprintf(stderr, "IMG_SavePNG: %s\n", IMG_GetError());
        return -1;
    }
    return 0;
}

void free_image(Image *image)
{
    if (image == NULL)
        return;
    if (image->color_pixels != NULL)
        free(image->color_pixels);
    if (image->gray_pixels != NULL)
        free(image->gray_pixels);
    if (image->binary_pixels != NULL)
        free(image->binary_pixels);
    free(image);
}

matrix *binary_image_to_matrix(Image *image)
{
    if (image == NULL || image->binary_pixels == NULL)
        return NULL;

    matrix *res = create_matrix(image->width, image->height);
    size_t n = image->width * image->height;
    for (size_t i = 0; i < n; i++) {
        res->values[i] = (float)image->binary_pixels[i].black;
    }
    return res;
}
