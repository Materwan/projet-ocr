#include <interface/interface.h>

int interface(void){         
     //        SDL_Init() initializes the requested subsystems.
     //     SDL_INIT_VIDEO -> initialize only the video subsystem
     //     returns 0 on success 
    if(SDL_Init(SDL_INIT_VIDEO) != 0){
         //     SDL_GetError() returns a string describing the last SDL error
        fprintf(stderr, "Erreur SDL_Init: %s\n", SDL_GetError());
            return 1;
    }        
     //    SDL_CreateWindow(title, pos_x, pos_y, width, height, flags)
    SDL_Window *window = SDL_CreateWindow("OCR Word Search Solver",
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            800,
            600,
            SDL_WINDOW_SHOWN |        //window is visible as soon as it's created
            SDL_WINDOW_RESIZABLE);    // user can resize the window
    if(window == NULL){
        fprintf(stderr, "Erreur SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
     //        SDL_CreateRenderer(window, driver_index, flags)
     //        driver_index = -1 -> let SDL automatically choose the first
     //        available (GPU) driver 
    SDL_Renderer *renderer = SDL_CreateRenderer(window,-1,
            SDL_RENDERER_ACCELERATED |    // use the GPU if available
            SDL_RENDERER_PRESENTVSYNC);    // sync display to the refresh rate
    if(renderer == NULL){
        fprintf(stderr, "Erreur SDL_CreateRenderer: %s\n",
                SDL_GetError());SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    int running = 1;
    while(running){        // loop indefinitely while "running" equals 1
        SDL_Event event;
        while(SDL_PollEvent(&event)){    
    // removes an event from the queue and stores it in "event"; 
    // returns 1 if there was an event, 0 if the queue is empty
            if(event.type == SDL_QUIT){
                running = 0;
            }
            if(event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE){
                running = 0;
            }
        }
        SDL_SetRenderDrawColor(renderer, 30, 30, 46, 255);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

