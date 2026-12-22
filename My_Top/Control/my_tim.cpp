#include "my_tim.hpp"

My_Tim *My_Tim::_list[4] = {nullptr};
uint8_t My_Tim::_num = 0;

// 全局实例：M1 绑 htim1，M2 绑 htim3
My_Tim M1_TIM(my_htim1);
My_Tim M2_TIM(my_htim3);


My_Tim::My_Tim(TIM_HandleTypeDef *htim) : _htim(htim)
{
    if (_num < 4) { _list[_num++] = this; }   // 构造即注册
}

void My_Tim::init()
{
    _htim->PeriodElapsedCallback = My_Tim_Callback;   // 设置定时器周期结束回调函数
    HAL_TIM_Base_Start_IT(_htim);                      // 启动定时器周期中断
    __HAL_TIM_ENABLE_IT(_htim, TIM_IT_CC4);            // 打开 CC4 中断
    __HAL_TIM_ENABLE(_htim);                           // 启动定时器
}

// 静态桥接：按 htim 找到实例，转发
void My_Tim::My_Tim_Callback(TIM_HandleTypeDef *htim)
{
    for (uint8_t i = 0; i < _num; i++)
        if (_list[i] != nullptr && _list[i]->_htim == htim)
        {
            _list[i]->Tim_Callback();
            return;
        }
}


void My_Tim::Tim_Callback()
{
    _count = (_count % 16000) + 1;
    if (_count % 10 == 0) // 10次中断执行一次
    {
        start_time = HAL_System::get_tick_us(); // 获取系统时间
        time_off = start_time - last_time;
        last_time = start_time;    // 计算持续时间
    }
}
