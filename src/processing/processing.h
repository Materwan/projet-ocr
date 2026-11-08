#ifndef PROCESSING_H
#define PROCESSING_H

#include <image.h>
#include "convolution.h"
#include "crop.h"
#include "get_grid.h"

#include <stdio.h>

int pipeline(char *input, char *output);

#endif