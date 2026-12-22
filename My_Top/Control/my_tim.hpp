#pragma once

#include "bsp.hpp"

class My_Tim
{
public:
    My_Tim(TIM_HandleTypeDef *htim);
    void init();   // 初始化定时器并设置回调函数

    uint32_t time_off = 0;
    static void My_Tim_Callback(TIM_HandleTypeDef *htim);  // 周期中断：静态桥接（给 HAL 用）

private:
    void Tim_Callback();   // 真正的周期处理

    TIM_HandleTypeDef *_htim;  // 本实例的定时器句柄
    uint16_t _count = 0;       // 周期计数

    static My_Tim *_list[4];   // 实例列表（桥接函数按 htim 匹配用）
    static uint8_t _num;       // 已注册实例数

    uint32_t start_time = 0; //记录开始时间
    uint32_t last_time = 0;  //记录上一次时间
};

extern My_Tim M1_TIM;   // M1 定时器实例（htim1）
extern My_Tim M2_TIM;   // M2 定时器实例（htim3）
