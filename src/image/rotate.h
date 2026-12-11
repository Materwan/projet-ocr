#ifndef ROTATE_H
#define ROTATE_H

#include <image/image.h>

/*
 *
 *      Function rotate_image
 *
 *      Description: Rotate the image by an angle in degrees
 *                   (clockwise on screen).
 *                   Gray and binary pixels are freed after a rotation.
 *
 *      Arguments:
 *          image: pointer to the image to rotate
 *          angle: rotation angle in degrees
 *
 *      Return:
 *          0: if success
 *          -1: if fail
 *
 */
int rotate_image(Image *image, float angle);

#endif
