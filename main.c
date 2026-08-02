#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "common.h"
#include "audio.h"
#include "graphics.h"

// 게임 리셋 함수
void resetGame(Note notes[], int* score, float* noteSpeed, GameState* state) {
    for (int i = 0; i < MAX_NOTES; i++) notes[i].active = false;
    *score = 50;
    *noteSpeed = 8.0f; // 오디오 비트에 맞춰 나오므로 속도를 약간 올려줍니다
    *state = STATE_PLAYING;
    pendingSpawnLane = -1;
    playBGM("KiiiKiii_404.wav"); // 재시작 시 음악 다시 재생
}

int main(int argc, char* argv[]) {
    srand((unsigned int)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) return 1; 

    SDL_Window* window = NULL;
    SDL_Renderer* renderer = NULL;
    SDL_Texture* arrowTextures[4] = {NULL};

    if (!initGraphics(&window, &renderer) || !loadTextures(renderer, arrowTextures)) return 1;
    if (!initAudio()) return 1;

    bool isRunning = true;
    SDL_Event event;
    Note notes[MAX_NOTES] = {0}; 
    
    GameState currentState = STATE_START;
    float noteSpeed = 6.0f;
    int score = 50; 
    
    int laneFeedbackTimer[4] = {0}; 
    int laneFeedbackType[4] = {0};  
    int laneX[4] = { 200, 300, 400, 500 };

    while (isRunning) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                isRunning = false;
            }
            
            if (event.type == SDL_KEYDOWN) {
                // 시작/종료 화면에서 아무 키나 누르면 게임 시작/재시작
                if (currentState == STATE_START || currentState == STATE_GAMEOVER || currentState == STATE_CLEAR) {
                    resetGame(notes, &score, &noteSpeed, &currentState);
                    continue; // 플레이 상태로 넘어감
                }

                // 플레이 중 조작
                if (currentState == STATE_PLAYING) {
                    int pressedLane = -1; 
                    if (event.key.keysym.sym == SDLK_LEFT) pressedLane = 0;
                    else if (event.key.keysym.sym == SDLK_UP) pressedLane = 1;
                    else if (event.key.keysym.sym == SDLK_DOWN) pressedLane = 2;
                    else if (event.key.keysym.sym == SDLK_RIGHT) pressedLane = 3;

                    if (pressedLane != -1) { 
                        bool hitSomething = false;
                        for (int i = 0; i < MAX_NOTES; i++) {
                            if (notes[i].active && notes[i].lane == pressedLane) {
                                if (notes[i].y + 80 >= TARGET_Y - 10 && notes[i].y <= TARGET_Y + TARGET_HEIGHT + 10) { // 판정 범위 약간 증가
                                    score += 5;
                                    noteSpeed += 0.07f;
                                    laneFeedbackType[pressedLane] = 1;
                                    laneFeedbackTimer[pressedLane] = 15;
                                    hitSomething = true;
                                    notes[i].active = false; 
                                    break; 
                                }
                            }
                        }
                        
                        if (!hitSomething) {
                            score -= 5;
                            noteSpeed -= 0.03f;
                            laneFeedbackType[pressedLane] = 2;
                            laneFeedbackTimer[pressedLane] = 15;
                        }

                        // 승패 판정
                        if (score >= 500) {
                            currentState = STATE_CLEAR;
                            stopBGM();
                        } else if (score <= 0) {
                            currentState = STATE_GAMEOVER;
                            stopBGM();
                        }
                    }
                }
            }
        }

        if (currentState == STATE_PLAYING) {
            // 🔥 오디오 콜백에서 비트를 감지했다면 노트 스폰! (시간/타이머 대신 오디오 신호 사용)
            // 🔥 FFT 오디오 콜백에서 비트를 감지했다면 노트 스폰!
            if (pendingSpawnLane > 0) {
                // 4개의 레인(0~3)을 순회하며 비트마스크에 켜진 불(1)이 있는지 확인합니다.
                for (int lane = 0; lane < 4; lane++) {
                    // 비트 연산자(&)를 통해 해당 레인에 생성이 요청되었는지 확인
                    if (pendingSpawnLane & (1 << lane)) {
                        for (int i = 0; i < MAX_NOTES; i++) {
                            if (!notes[i].active) {
                                notes[i].active = true;
                                notes[i].y = 0;
                                notes[i].lane = lane; // 요청된 레인에 생성
                                break;
                            }
                        }
                    }
                }
                pendingSpawnLane = 0; // 처리 후 마스크 초기화 (기존의 -1에서 0으로 변경)
            }

            // 노트 떨어지는 로직
            for (int i = 0; i < MAX_NOTES; i++) {
                if (notes[i].active) {
                    notes[i].y += noteSpeed;
                    if (notes[i].y > WINDOW_HEIGHT) {
                        notes[i].active = false;
                        score -= 5;
                        laneFeedbackType[notes[i].lane] = 2; 
                        laneFeedbackTimer[notes[i].lane] = 15;
                        if (score <= 0) {
                            currentState = STATE_GAMEOVER;
                            stopBGM();
                        }
                    }
                }
            }
        }

        for (int i = 0; i < 4; i++) {
            if (laneFeedbackTimer[i] > 0) laneFeedbackTimer[i]--;
        }

        renderGame(renderer, arrowTextures, notes, laneFeedbackTimer, laneFeedbackType, laneX, currentState, score);
        SDL_Delay(16); 
    }

    cleanupGraphics(window, renderer, arrowTextures);
    cleanupAudio();
    SDL_Quit();

    return 0;
}