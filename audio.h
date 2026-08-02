#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

extern volatile int pendingSpawnLane; // 메인 루프로 전달할 생성 레인 번호 (-1이면 생성 안 함)

bool initAudio(void);
void playBGM(const char* filename);
void cleanupAudio(void);
void stopBGM(void);

#endif