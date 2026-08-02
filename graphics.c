#include "graphics.h"
#include <stdio.h>

TTF_Font* gFont = NULL;

bool initGraphics(SDL_Window** window, SDL_Renderer** renderer) {
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) return false;
    
    // 폰트 시스템 초기화
    if (TTF_Init() == -1) {
        printf("TTF 초기화 실패: %s\n", TTF_GetError());
        return false;
    }

    *window = SDL_CreateWindow("4-Key Rhythm Drop", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    if (!*window) return false;

    *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_ACCELERATED);
    if (!*renderer) return false;

    // 폰트 로드 (font.ttf 파일이 폴더에 있어야 합니다)
    gFont = TTF_OpenFont("./fonts/ARIAL.TTF", 36);
    if (!gFont) {
        printf("폰트 로드 실패(ARIAL.TTF를 확인하세요): %s\n", TTF_GetError());
    }

    return true;
}

bool loadTextures(SDL_Renderer* renderer, SDL_Texture* textures[]) {
    textures[0] = IMG_LoadTexture(renderer, "./imgs/left.png");
    textures[1] = IMG_LoadTexture(renderer, "./imgs/up.png");
    textures[2] = IMG_LoadTexture(renderer, "./imgs/down.png");
    textures[3] = IMG_LoadTexture(renderer, "./imgs/right.png");
    return true;
}

void renderText(SDL_Renderer* renderer, const char* text, int x, int y, SDL_Color color) {
    if (!gFont) return;
    SDL_Surface* surface = TTF_RenderUTF8_Blended(gFont, text, color);
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    
    SDL_Rect rect = { x - surface->w/2, y - surface->h/2, surface->w, surface->h };
    SDL_RenderCopy(renderer, texture, NULL, &rect);
    
    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}

void renderGame(SDL_Renderer* renderer, SDL_Texture* textures[], Note notes[], int laneFeedbackTimer[], int laneFeedbackType[], int laneX[], GameState state, int score) {
    SDL_SetRenderDrawColor(renderer, 240, 248, 255, 255);
    SDL_RenderClear(renderer);

    SDL_Color blackColor = {0, 0, 0, 255};
    SDL_Color redColor = {255, 50, 50, 255};
    SDL_Color greenColor = {50, 200, 50, 255};

    if (state == STATE_START) {
        renderText(renderer, "4-Key Rhythm Drop", WINDOW_WIDTH/2, WINDOW_HEIGHT/2 - 50, blackColor);
        renderText(renderer, "Press Any Key to Start", WINDOW_WIDTH/2, WINDOW_HEIGHT/2 + 50, blackColor);
    } 
    else if (state == STATE_PLAYING) {
        char scoreText[50];
        sprintf(scoreText, "Score: %d / 500", score);
        renderText(renderer, scoreText, WINDOW_WIDTH/2, 50, blackColor);

        for (int i = 0; i < 4; i++) {
            if (laneFeedbackTimer[i] > 0) {
                if (laneFeedbackType[i] == 1) SDL_SetRenderDrawColor(renderer, 50, 200, 50, 255);
                else if (laneFeedbackType[i] == 2) SDL_SetRenderDrawColor(renderer, 255, 80, 80, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
            }
            SDL_Rect targetRect = { laneX[i], TARGET_Y, 80, TARGET_HEIGHT };
            SDL_RenderFillRect(renderer, &targetRect); 
        }

        for (int i = 0; i < MAX_NOTES; i++) {
            if (notes[i].active) {
                SDL_Rect noteRect = { laneX[notes[i].lane], (int)notes[i].y, 80, 80 };
                SDL_RenderCopy(renderer, textures[notes[i].lane], NULL, &noteRect);
            }
        }
    }
    else if (state == STATE_GAMEOVER) {
        renderText(renderer, "GAME OVER", WINDOW_WIDTH/2, WINDOW_HEIGHT/2 - 50, redColor);
        renderText(renderer, "Press Any Key to Restart", WINDOW_WIDTH/2, WINDOW_HEIGHT/2 + 50, blackColor);
    }
    else if (state == STATE_CLEAR) {
        renderText(renderer, "GAME COMPLETE!", WINDOW_WIDTH/2, WINDOW_HEIGHT/2 - 50, greenColor);
        renderText(renderer, "Press Any Key to Restart", WINDOW_WIDTH/2, WINDOW_HEIGHT/2 + 50, blackColor);
    }
    
    SDL_RenderPresent(renderer);
}

void cleanupGraphics(SDL_Window* window, SDL_Renderer* renderer, SDL_Texture* textures[]) {
    if (gFont) TTF_CloseFont(gFont);
    for(int i = 0; i < 4; i++) {
        if (textures[i]) SDL_DestroyTexture(textures[i]);
    }
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit(); 
}