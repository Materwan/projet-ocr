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

/*
 *
 *      Function deskew_image
 *
 *      Description: Detect the skew of a document image from the projection
 *                   profile of its text lines, then rotate it to straighten
 *                   it. The image is modified in place and its gray and
 *                   binary pixels are freed.
 *
 *      Arguments:
 *          image: the image to straighten (color_pixels must be set)
 *          angle: skew detected in degrees, clockwise on screen, in
 *                 [-45, 45] (may be NULL). The image is already rotated by
 *                 -angle when this function returns.
 *
 *      Return:
 *          0: if success
 *          1: if fail
 *
 */
int deskew_image(Image *image, float *angle);

#endif
