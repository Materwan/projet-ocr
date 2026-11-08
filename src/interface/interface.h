#ifndef INTERFACE_H
#define INTERFACE_H

#include <SDL2/SDL.h>
#include <stdio.h>

/*
 *
 *      Function interface
 *
 *      Description: Initialize SDL, create a window and a renderer,
 *      then run the main event loop until the user closes the window
 *      or presses Escape.
 *
 *      Return:
 *          0 on success (normal window closure)
 *          1 on failure to initialize SDL, the window, or the renderer
 *
 */
int interface(void);

#endif
