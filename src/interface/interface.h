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
 *          screen 0: menu   (Exemple, Parcourir, Ouvrir, Quit)
 *          screen 1: solver (image corrections, Resoudre,
 *                            Sauvegarder, Retour, Quit)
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
