
#pragma once

#include "usart.h"
#include "tim.h"
#include "gpio.h"
#include "HAL_System.hpp"
#include "fdcan.h"

/* 把变量放到 AXI SRAM (0x24000000)，DMA1/DMA2 可访问 */
#define RAM_D1_BUF __attribute__((section(".RAM_D1"), used, aligned(32)))


#define BOOTLOADER_ENABLE 0 //是否测试bootloader

#define System_htim (&htim5)    //系统计时定时器
#define my_htim1 (&htim1)    //
#define my_htim3 (&htim3)    //

#define Vofa_huart (&huart4)    //Vofa串口
#define CLI_huart (&huart1)     //CLI打印输出

#define FD_CAN1       (&hfdcan1)      // FDCAN 句柄
#define SPI_DEV          (&hspi1)   // SPI 句柄



/* stm32h747xx_flash_CM7.ld
MEMORY
{
FLASH (rx)      : ORIGIN = 0x08000000, LENGTH = 1024K
RAM (xrw)      : ORIGIN = 0x20000000, LENGTH = 128K
RAM_D1 (xrw)    : ORIGIN = 0x24000000, LENGTH = 512K
ITCMRAM (xrw)      : ORIGIN = 0x00000000, LENGTH = 64K
}
添加 RAM_D1 (xrw)    : ORIGIN = 0x24000000, LENGTH = 512K


在 User_heap_stack section, used to check that there is enough RAM left 上面一行添加
  .RAM_D1 (NOLOAD) :
  {
    . = ALIGN(4);
    *(.RAM_D1)
    *(.RAM_D1*)
    . = ALIGN(4);
  } >RAM_D1


*/


// st-info --probe 查询STLINK序列号



