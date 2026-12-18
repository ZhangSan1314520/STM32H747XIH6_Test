
#pragma once

#include "usart.h"
#include "tim.h"
#include "gpio.h"


#define BOOTLOADER_ENABLE 0 //是否测试bootloader

#define System_htim (&htim5)    //系统计时定时器


#define Vofa_huart (&huart4)    //Vofa串口
#define CLI_huart (&huart1)     //CLI打印输出

// #define FD_CAN1       (&hfdcan1)      // FDCAN 句柄



