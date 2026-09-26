#ifndef INTERFACE_H
#define INTERFACE_H

/*
 *
 * interface - Initializes SDL and displays an empty graphical window.
 *
 * This function initializes SDL's video subsystem, creates a resizable
 * window ("OCR Word Search Solver", 800x600), and an accelerated (GPU)
 * renderer synced to the screen's refresh rate (VSync).
 *
 * It then runs a main loop that:
 *   - listens for SDL events (window close, Escape key press);
 *   - clears the screen with a fixed background color (dark blue-gray);
 *
 * The loop stops when the user closes the window or presses the
 * Escape key. The function then properly releases SDL resources
 * (renderer, window) before quitting SDL.
 *
 * return 0 on success (normal window closure),
 *         1 on failure to initialize SDL, the window, or the renderer.
 *
 */

int interface(void);

#endif
