#include "SinDac.hpp"
#include "MC_Serial.hpp"

static uint16_t waveBuf1[WAVE_POINTS1];
static uint16_t waveBuf2[WAVE_POINTS2];

WaveParam CreateSinParam(float min_val, float max_val, float phase)
{
    WaveParam p;
    if (min_val <= 0.0f) min_val = 0.0f;
    if (max_val >= 3.3f) max_val = 3.3;
    //根据上下限反推最大幅度和偏移量
    p.amplitude = ((max_val - min_val) / 2.0f) * DAC_VDD_VAL;
    p.offset    = ((max_val + min_val) / 2.0f) * DAC_VDD_VAL;
    p.phase     = phase;
    return p;
}



void Set_SinDac(WaveParam *param, uint16_t *buf, uint16_t points)
{
    float step = M_2PI / (float)points;
    float angle = param->phase; //ϕ  
    
    for (uint16_t i = 0; i < points; i++)
    {
        // y = A·sin(θ+ϕ) + offset   
        float y = param->amplitude * fast_sin(angle) + param->offset;

        if (y < 0.0f)    y = 0.0f;
        if (y > 4090.0f) y = 4090.0f;
        
        buf[i] = (uint16_t)(y + 0.5f);
        
        angle += step;
    }
}



void SinDac_Init(uint32_t freq1, uint32_t freq2)
{   
    uint32_t sysclk = HAL_RCC_GetSysClockFreq(); // 获取系统时钟频率
    uint32_t arr_value1 = (uint32_t)((uint64_t)sysclk / ((uint64_t)freq1 * WAVE_POINTS1)); //计算ARR1的值
    uint32_t arr_value2 = (uint32_t)((uint64_t)sysclk / ((uint64_t)freq2 * WAVE_POINTS2)); //计算ARR2的值
    if(arr_value1 >= 65535) arr_value1 = 65535;//最低168,000,000/65535/512 = 20Hz
    else if(arr_value1 <= 1) arr_value1 = 1;//最高168,000,000/1/512 = 328,125Hz
    if(arr_value2 >= 65535) arr_value2 = 65535;//最低168,000,000/65535/128 = 20Hz
    else if(arr_value2 <= 1) arr_value2 = 1;//最高168,000,000/1/128 = 1,312,500Hz



    HAL_TIM_Base_Stop(DAC_OUT1_htim);
    HAL_TIM_Base_Stop(DAC_OUT2_htim);
    HAL_DAC_Stop_DMA(DAC1_hdac, DAC_CHANNEL_1);
    HAL_DAC_Stop_DMA(DAC1_hdac, DAC_CHANNEL_2);
    __HAL_TIM_SET_COUNTER(DAC_OUT1_htim, 0);// 清零计数器
    __HAL_TIM_SET_COUNTER(DAC_OUT2_htim, 0);// 清零计数器
    __HAL_TIM_SET_AUTORELOAD(DAC_OUT1_htim, arr_value1 - 1); 
    __HAL_TIM_SET_AUTORELOAD(DAC_OUT2_htim, arr_value2 - 1); 
    HAL_TIM_GenerateEvent(DAC_OUT1_htim, TIM_EVENTSOURCE_UPDATE); //立即更新ARR寄存器的值
    HAL_TIM_GenerateEvent(DAC_OUT2_htim, TIM_EVENTSOURCE_UPDATE); //立即更新ARR寄存器的值

    WaveParam sinParam = CreateSinParam(0.0f, 3.3f, 0.0f);
    WaveParam triParam = CreateSinParam(1.0f, 2.0f, 0.0f);
    Set_SinDac(&sinParam, waveBuf1, WAVE_POINTS1);     // 生成 CH1 波形
    Set_SinDac(&triParam, waveBuf2, WAVE_POINTS2);     // 生成 CH2 波形

    HAL_DAC_Start_DMA(DAC1_hdac, DAC_CHANNEL_1, (uint32_t *)waveBuf1, WAVE_POINTS1, DAC_ALIGN_12B_R);
    HAL_DAC_Start_DMA(DAC1_hdac, DAC_CHANNEL_2, (uint32_t *)waveBuf2, WAVE_POINTS2, DAC_ALIGN_12B_R);
    HAL_TIM_Base_Start(DAC_OUT1_htim); // 启动定时器
    HAL_TIM_Base_Start(DAC_OUT2_htim); // 启动定时器

}







