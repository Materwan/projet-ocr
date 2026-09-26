#include <SDL2/SDL.h>
#include <stdio.h>

/* SDL_Init() demarre les sous-systemes demandes.
     * SDL_INIT_VIDEO = on demande uniquement le sous-systeme video
     * SDL_Init() renvoie 0 en cas de succes.
     * SDL_GetError() renvoie une chaine expliquant la derniere
     * erreur SDL survenue.
	 * SDL_CreateWindow(titre, pos_x, pos_y, largeur, hauteur, flags)
	 *   SDL_WINDOW_SHOWN     -> la fenetre est visible des sa creation
     *   SDL_WINDOW_RESIZABLE -> l'utilisateur peut redimensionner
	 * SDL_CreateRenderer(fenetre, index_driver, flags)
     *   - index_driver = -1  -> laisse SDL choisir le premier driver
     *                           disponible (GPU) automatiquement
     *   - flags:
     *       SDL_RENDERER_ACCELERATED   -> utilise le GPU si possible
     *       SDL_RENDERER_PRESENTVSYNC  -> synchronise l'affichage sur
     *                                     le taux de rafraichissement
	 * Tant que "running" vaut 1, on repete indefiniment
	 * SDL_PollEvent(&event) :
	 *   - retire un evenement de la file d'attente et le stocke
     *     dans "event"
     *   - renvoie 1 s'il y avait un evenement, 0 si la file est vide*/



int interface(void){
	if(SDL_Init(SDL_INIT_VIDEO) != 0){
		fprintf(stderr, "Erreur SDL_Init: %s\n", SDL_GetError());
        	return 1;
	}
	SDL_Window *window = SDL_CreateWindow("OCR Word Search Solver",
			SDL_WINDOWPOS_CENTERED,
			SDL_WINDOWPOS_CENTERED,
			800,
			600,
			SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
	if(window == NULL){
		fprintf(stderr, "Erreur SDL_CreateWindow: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	SDL_Renderer *renderer = SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if(renderer == NULL){
		fprintf(stderr, "Erreur SDL_CreateRenderer: %s\n", SDL_GetError());SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}
	int running = 1;
	while(running){
		SDL_Event event;
		while(SDL_PollEvent(&event)){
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

