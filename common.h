#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define TARGET_Y 500
#define TARGET_HEIGHT 80
#define MAX_NOTES 50  // 비트에 맞춰 많이 나올 수 있으니 최대치 증가

typedef struct {
    float y;
    int lane;
    bool active;
} Note;

// 게임 상태 정의
typedef enum {
    STATE_START,
    STATE_PLAYING,
    STATE_GAMEOVER,
    STATE_CLEAR
} GameState;

#endif