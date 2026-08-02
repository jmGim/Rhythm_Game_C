#include "audio.h"
#include <SDL2/SDL_mixer.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <complex.h> // C99 표준 복소수 라이브러리 (FFT 계산용)

Mix_Music* bgm = NULL;

// 기존 변수명 유지: 단, 이제는 레인 번호가 아니라 '비트마스크'로 쓰입니다.
// 예: 1(0001) = 0번 레인, 3(0011) = 0번, 1번 레인 동시 생성
volatile int pendingSpawnLane = 0; 
int beatCooldown = 0;

#define PI 3.14159265358979323846
#define FFT_SIZE 1024 // 샘플링 버퍼 크기 (반드시 2의 제곱수여야 함)

// 💡 직접 구현한 1차원 Cooley-Tukey FFT 알고리즘 (재귀 방식)
void fft(double complex* x, int N) {
    if (N <= 1) return;
    
    // 짝수, 홀수 인덱스 분리
    double complex even[N/2];
    double complex odd[N/2];
    for (int i = 0; i < N/2; i++) {
        even[i] = x[i*2];
        odd[i] = x[i*2 + 1];
    }
    
    fft(even, N/2);
    fft(odd, N/2);
    
    // 버터플라이 연산 (주파수 도메인으로 변환)
    for (int k = 0; k < N/2; k++) {
        double complex t = cexp(-I * 2 * PI * k / N) * odd[k];
        x[k] = even[k] + t;
        x[k + N/2] = even[k] - t;
    }
}

void audioCallback(void *udata, Uint8 *stream, int len) {
    if (beatCooldown > 0) beatCooldown--;

    Sint16* samples = (Sint16*)stream;
    int frameCount = len / 2; 

    // FFT 분석을 위한 배열 준비
    int analyzeSize = frameCount < FFT_SIZE ? frameCount : FFT_SIZE;
    double complex fft_in[FFT_SIZE] = {0};

    // 왼쪽 채널 오디오 데이터를 복소수 배열의 실수부에 입력
    for (int i = 0; i < analyzeSize; i++) {
        fft_in[i] = samples[i * 2];
    }

    // 푸리에 변환 수행! (시간 도메인 -> 주파수 도메인)
    fft(fft_in, FFT_SIZE);

    // 4개의 주파수 대역별로 에너지를 담을 변수
    double bandEnergy[4] = {0};
    int binCounts[4] = {0};

    // FFT 결과를 절반만 순회 (나머지 절반은 대칭이므로 버림)
    for (int i = 1; i < FFT_SIZE / 2; i++) {
        // 현재 인덱스가 의미하는 실제 주파수(Hz) 계산 (44100Hz 샘플레이트 기준)
        double freq = (double)i * 44100.0 / FFT_SIZE;
        double mag = cabs(fft_in[i]); // 복소수의 크기(절댓값) = 해당 주파수의 볼륨 에너지

        // 드럼 베이스, 킥 (0번 레인)
        if (freq >= 20 && freq < 150) { 
            bandEnergy[0] += mag;
            binCounts[0]++;
        } 
        // 묵직한 신디사이저, 탐탐 (1번 레인)
        else if (freq >= 150 && freq < 600) { 
            bandEnergy[1] += mag;
            binCounts[1]++;
        } 
        // 보컬, 스네어 드럼, 주요 멜로디 (2번 레인)
        else if (freq >= 600 && freq < 2500) { 
            bandEnergy[2] += mag;
            binCounts[2]++;
        } 
        // 하이햇, 찰랑거리는 심벌즈 (3번 레인)
        else if (freq >= 2500 && freq < 10000) { 
            bandEnergy[3] += mag;
            binCounts[3]++;
        }
    }

    int spawnMask = 0; // 동시 생성을 위한 비트마스크 변수

    //  각 대역의 평균 에너지가 임계값을 넘는지 확인 (숫자는 노래에 맞게 조절 필요)
    if (binCounts[0] > 0 && (bandEnergy[0] / binCounts[0]) > 250000 ) spawnMask |= (1 << 0);
    if (binCounts[1] > 0 && (bandEnergy[1] / binCounts[1]) > 150000 && (bandEnergy[1] / binCounts[1]) <= 250000) spawnMask |= (1 << 1);
    if (binCounts[2] > 0 && (bandEnergy[2] / binCounts[2]) > 80000 && (bandEnergy[2] / binCounts[2]) <= 150000) spawnMask |= (1 << 2);
    if (binCounts[3] > 0 && (bandEnergy[3] / binCounts[3]) > 40000 && (bandEnergy[3] / binCounts[3]) <= 80000)  spawnMask |= (1 << 3);

    // 에너지가 튀는 대역이 있고, 쿨다운이 끝났다면 메인 루프로 전달
    if (spawnMask > 0 && beatCooldown == 0) {
        pendingSpawnLane = spawnMask;
        beatCooldown = 6; // 12 연속으로 너무 많이 쏟아지지 않게 쿨다운 적용
    }
}

bool initAudio() {
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) return false;
    Mix_SetPostMix(audioCallback, NULL);
    return true;
}

void playBGM(const char* filename) {
    if (bgm) Mix_FreeMusic(bgm);
    bgm = Mix_LoadMUS(filename);
    if (bgm) Mix_PlayMusic(bgm, -1);
}

void stopBGM() { Mix_HaltMusic(); }
void cleanupAudio() {
    Mix_SetPostMix(NULL, NULL);
    if (bgm) Mix_FreeMusic(bgm);
    Mix_CloseAudio();
}