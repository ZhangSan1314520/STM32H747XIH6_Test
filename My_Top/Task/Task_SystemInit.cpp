
#include "FreeRTOS.h"
#include "task.h"
#include "ex_math.hpp"
#include "HAL_System.hpp"
#include "MC_Serial.hpp"
#include "FocMotor_ClosedLoop.hpp"
#include "My_Vofa.hpp"
#include "uorb.hpp"
#include "my_tim.hpp"
#include "SinDac.hpp"
#include "rs422.hpp"
#include "Motor_Storage.hpp"
#include "Test_Bootloader.hpp"



void Task_SystemInit(void *argument)
{
    uorb_init(); //初始化uORB消息中间件
    // My_Canard_Init(); //初始化Canard协议栈
    HAL_System::init(); //初始化计时器 
    MC_Serial::init(); //初始化串口
    #if BOOTLOADER_ENABLE
    Bootloader_Init(Vofa_huart); //初始化Bootloader
    #else
    Vofa_Init(Vofa_huart); //初始化Vofa 
    #endif    
    printf("Sys_init栈剩余:%d\r\n", uxTaskGetStackHighWaterMark(NULL));
    vTaskDelete(NULL); //删除任务
}








