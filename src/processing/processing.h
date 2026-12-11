#ifndef PROCESSING_H
#define PROCESSING_H

#include <image/image.h>
#include <image/rotate.h>
#include <processing/convolution.h>
#include <processing/crop.h>
#include <processing/get_letter.h>

#include <stdio.h>

int pipeline(char *input, char *output, size_t *size);

#endif