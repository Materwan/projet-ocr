#ifndef PROCESSING_H
#define PROCESSING_H

#include <image/image.h>
#include <processing/convolution.h>
#include <processing/crop.h>
#include <processing/get_letter.h>
#include <processing/letter_recognition.h>

#include <stdio.h>


#define LETTER_MARGIN 5
#define RED ((ColoredPixel){ .r = 255, .g = 0, .b = 0, .a = 255 })


/*
 *      Processing pipeline: image -> grayscale -> binary -> cells of the grid
 *      -> image with a red square around each letter.
 *
 *      Usage: processing <input image> <output image>
 */
int pipeline(char *input, char *output, size_t *size);

#endif