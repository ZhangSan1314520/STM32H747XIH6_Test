#pragma once

#include "bsp.hpp"  

#define WAVE_POINTS1    512         // 正弦波一个周期的采样点数
#define WAVE_POINTS2    256         // 正弦波一个周期的采样点数
#define DAC_OUT1FREQ_HZ 15000 
#define DAC_OUT2FREQ_HZ 20000


#define DAC_VDD_VAL  (4095.0f/3.3f)

void SinDac_Init(uint32_t freq, uint32_t freq2);

typedef struct {
    float amplitude;    // 幅值 A (0~2048)
    float phase;        // 初相 φ (弧度)
    float offset;       // 直流偏置 (0~4095)
} WaveParam;

void Set_SinDac(WaveParam *param, uint16_t *buf, uint16_t points);
void SinDac_Init(uint32_t freq1, uint32_t freq2);




