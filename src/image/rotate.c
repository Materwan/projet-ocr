#include <image/rotate.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

// Longest side of the reduced copy used to estimate the skew
#define SKEW_MAX_SIDE 600

// Sweep range, in degrees, and resolution of the two passes
#define SKEW_MAX_DEG 45.0f
#define SKEW_COARSE_STEP 1.0f
#define SKEW_FINE_RANGE 0.1f
#define SKEW_FINE_STEP 0.01f

// Below this angle the page is considered straight
#define SKEW_MIN_ANGLE 0.1f

// Below this confidence, the estimation is considered unreliable
#define SKEW_MIN_CONFIDENCE 0.5f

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

/*
 * Small black-pixel bitmap of the image, binarized with Sauvola and
 * denoised (the texture and the drawings of the page would bias the
 * deskew). Its longest side is at most SKEW_MAX_SIDE pixels; a reduced
 * pixel is black if any of its source pixels is (OR reduction), which
 * keeps thin text lines visible. The gray and binary pixels of the image
 * are left allocated for the caller to free.
 */
static unsigned char *reduced_ink(Image *image, size_t *out_width,
    size_t *out_height)
{
    if (image_to_gray(image) || gray_image_to_binary(image))
        return NULL;

    size_t width = image->width;
    size_t height = image->height;
    size_t longest = width > height ? width : height;
    size_t factor = (longest + SKEW_MAX_SIDE - 1) / SKEW_MAX_SIDE;
    if (factor < 1) factor = 1;
    size_t w = (width + factor - 1) / factor;
    size_t h = (height + factor - 1) / factor;
    unsigned char *ink = calloc(w * h, 1);
    if (!ink) return NULL;

    for (size_t y = 0; y < height; y++)
    {
        const BinaryPixel *src = image->binary_pixels + y * width;
        unsigned char *dst = ink + (y / factor) * w;
        for (size_t x = 0; x < width; x++)
        {
            if (src[x].black) dst[x / factor] = 1;
        }
    }
    *out_width = w;
    *out_height = h;
    return ink;
}

// Number of rows needed to shear the ink bitmap at any allowed angle
static size_t shear_rows(size_t width)
{
    double max_tan = tan(SKEW_MAX_DEG * M_PI / 180.0);
    return (size_t)lround(width * max_tan) + 2;
}

/*
 * Score one angle: shear the ink bitmap vertically, sum its pixels on each
 * row, then add the squares of the differences between adjacent rows. The
 * score peaks when the text lines are aligned with the rows, because each
 * line then falls on a few rows with empty rows in between. The result is
 * weighted by the ink density so that angles losing pixels are penalized.
 */
static double shear_score(const unsigned char *ink, size_t width,
    size_t height, float angle, int *rows, long *shifts, size_t n)
{
    double slope = tan(angle * M_PI / 180.0);
    long offset = slope > 0.0 ? (long)lround(width * slope) : 0;
    for (size_t x = 0; x < width; x++)
        shifts[x] = lround(x * slope);

    memset(rows, 0, n * sizeof(*rows));
    for (size_t y = 0; y < height; y++)
    {
        const unsigned char *src = ink + y * width;
        long base = (long)y + offset;
        for (size_t x = 0; x < width; x++)
        {
            if (!src[x]) continue;
            long index = base - shifts[x];
            if (index < 0 || index >= (long)n) continue;
            rows[index]++;
        }
    }

    size_t skip_w = (size_t)(0.05 * (double)width);
    size_t skip_h = height / 10;
    size_t skip = skip_w < skip_h ? skip_w : skip_h;
    if (skip < 1) skip = 1;

    long ink_total = 0;
    for (size_t i = 0; i < n; i++)
        ink_total += rows[i];
    if (ink_total == 0) return 0.0;

    double diff = 0.0;
    if (n > 2 * skip)
    {
        for (size_t i = skip; i < n - skip; i++)
        {
            double d = (double)rows[i] - (double)rows[i - 1];
            diff += d * d;
        }
    }
    return diff * (double)ink_total / (double)(width * height);
}

/*
 * Move the angle of the best sample to the maximum of the parabola going
 * through it and its two neighbours.
 */
static float refine_peak(const double *scores, int count, int index,
    float angle, float step)
{
    if (index < 1 || index >= count - 1)
        return angle;
    double y0 = scores[index - 1];
    double y1 = scores[index];
    double y2 = scores[index + 1];
    double denom = y0 - 2.0 * y1 + y2;
    if (denom < 0.0)
    {
        double delta = 0.5 * (y0 - y2) / denom;
        if (delta > 1.0) delta = 1.0;
        if (delta < -1.0) delta = -1.0;
        angle += (float)(delta * step);
    }
    return angle;
}

/*
 * Estimate the skew of the ink bitmap. A coarse sweep finds the best whole
 * degree, a fine sweep refines it around that angle, and a parabola through
 * the three best scores gives the final angle.
 */
static int estimate_skew(const unsigned char *ink, size_t width,
    size_t height, float *angle, float *confidence)
{
    *angle = 0.0f;
    *confidence = 0.0f;

    size_t n = height + shear_rows(width);
    int *rows = malloc(n * sizeof(*rows));
    long *shifts = malloc(width * sizeof(*shifts));
    int count = (int)(2.0 * SKEW_MAX_DEG / SKEW_COARSE_STEP) + 1;
    double *scores = malloc(count * sizeof(*scores));
    if (!rows || !shifts || !scores)
    {
        free(rows);
        free(shifts);
        free(scores);
        return 1;
    }

    // Coarse sweep: one score per whole degree over the whole allowed range
    int best = 0;
    double best_score = -1.0;
    double min_score = -1.0;
    for (int i = 0; i < count; i++)
    {
        float a = -SKEW_MAX_DEG + (float)i * SKEW_COARSE_STEP;
        scores[i] = shear_score(ink, width, height, a, rows, shifts, n);
        if (scores[i] > best_score)
        {
            best_score = scores[i];
            best = i;
        }
        if (min_score < 0.0 || scores[i] < min_score)
            min_score = scores[i];
    }

    // A maximum on the border of the sweep means the skew is probably
    // outside the handled range: report no skew rather than a wrong one
    if (best == 0 || best == count - 1)
    {
        free(rows);
        free(shifts);
        free(scores);
        return 0;
    }
    float center = refine_peak(scores, count, best,
        -SKEW_MAX_DEG + (float)best * SKEW_COARSE_STEP, SKEW_COARSE_STEP);
    free(scores);

    // Fine sweep: hundredths of a degree around the interpolated maximum
    int fine_count = (int)(2.0 * SKEW_FINE_RANGE / SKEW_FINE_STEP) + 1;
    double *fine_scores = malloc(fine_count * sizeof(*fine_scores));
    if (!fine_scores)
    {
        free(rows);
        free(shifts);
        return 1;
    }
    int fine_best = 0;
    double fine_best_score = -1.0;
    for (int i = 0; i < fine_count; i++)
    {
        float a = center - SKEW_FINE_RANGE + (float)i * SKEW_FINE_STEP;
        fine_scores[i] = shear_score(ink, width, height, a, rows, shifts, n);
        if (fine_scores[i] > fine_best_score)
        {
            fine_best_score = fine_scores[i];
            fine_best = i;
        }
    }

    float result = refine_peak(fine_scores, fine_count, fine_best,
        center - SKEW_FINE_RANGE + (float)fine_best * SKEW_FINE_STEP,
        SKEW_FINE_STEP);
    if (result > SKEW_MAX_DEG) result = SKEW_MAX_DEG;
    if (result < -SKEW_MAX_DEG) result = -SKEW_MAX_DEG;

    *angle = result;
    if (best_score > 0.0)
    {
        double conf = 1.0 - min_score / best_score;
        if (conf < 0.0) conf = 0.0;
        if (conf > 1.0) conf = 1.0;
        *confidence = (float)conf;
    }

    free(rows);
    free(shifts);
    free(fine_scores);
    return 0;
}

int deskew_image(Image *image, float *angle)
{
    if (!image || !image->color_pixels) return 1;
    if (image->width < 2 || image->height < 2) return 1;
    if (angle) *angle = 0.0f;

    // Estimate the skew on a small denoised copy of the image
    size_t width = 0, height = 0;
    unsigned char *ink = reduced_ink(image, &width, &height);
    free(image->gray_pixels);
    free(image->binary_pixels);
    image->gray_pixels = NULL;
    image->binary_pixels = NULL;
    if (!ink) return 1;

    float skew = 0.0f, confidence = 0.0f;
    int ret = estimate_skew(ink, width, height, &skew, &confidence);
    free(ink);
    if (ret) return 1;

    // Keep the page as it is when the detection is not reliable, and do not
    // rotate for a skew too small to matter
    if (confidence < SKEW_MIN_CONFIDENCE) skew = 0.0f;
    if (skew > -SKEW_MIN_ANGLE && skew < SKEW_MIN_ANGLE) skew = 0.0f;
    if (angle) *angle = skew;

    if (skew == 0.0f) return 0;

    // The page must be rotated by the opposite of its skew
    return rotate_image(image, -skew) ? 1 : 0;
}
