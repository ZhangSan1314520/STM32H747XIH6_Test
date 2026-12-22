
#include "FreeRTOS.h"
#include "task.h"
#include "MC_Serial.hpp"
#include "My_Vofa.hpp"
#include "uorb.hpp"
#include "bsp.hpp"
#include "my_tim.hpp"

// 放到 DMA1/DMA2 能访问的 AXI SRAM
RAM_D1_BUF uint8_t buf[5] = {0xDD, 0x78, 0x80, 0x7F, 1};


uint16_t laji_1 = 0;
HAL_StatusTypeDef ret1, ret2;
void Task_Test(void *argument)
{
    // printf("1-任务启动中\r\n");

    while (1)
    {
        laji_1++;
        // printf("time1:%ld time3:%ld \r\n", M1_TIM.time_off, M2_TIM.time_off);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}





//内核分配编译问题？？？？
//调试下载编译按键问题？？？？
//VSCODE 爆红问题？？？？


