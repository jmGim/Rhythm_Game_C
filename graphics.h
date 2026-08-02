#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>
#include "common.h"

bool initGraphics(SDL_Window** window, SDL_Renderer** renderer);
bool loadTextures(SDL_Renderer* renderer, SDL_Texture* textures[]);
void renderText(SDL_Renderer* renderer, const char* text, int x, int y, SDL_Color color);
void renderGame(SDL_Renderer* renderer, SDL_Texture* textures[], Note notes[], int laneFeedbackTimer[], int laneFeedbackType[], int laneX[], GameState state, int score);
void cleanupGraphics(SDL_Window* window, SDL_Renderer* renderer, SDL_Texture* textures[]);

#endif