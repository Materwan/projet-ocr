#ifndef INTERFACE_H
#define INTERFACE_H
#include <err.h>
#include <stdlib.h>
#include <SDL2/SDL.h>

/*
 *
 *      Function interface
 *
 *      Description: Open the window and display the 2 screens
 *          screen 0: menu   (Example, Browse, Open, Quit)
 *          screen 1: solver (image corrections, Solve,
 *                            Save, Back, Quit)
 *
 *      Arguments:
 *          None
 *
 *      Return:
 *          0 on normal closure (errors call errx and exit)
 *
 */

int interface(void);

#endif
