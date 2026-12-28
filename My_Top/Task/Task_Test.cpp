
#include "FreeRTOS.h"
#include "task.h"
#include "MC_Serial.hpp"
#include "My_Vofa.hpp"
#include "uorb.hpp"
#include "bsp.hpp"
#include "my_tim.hpp"
#include "my_spi.hpp"
#include "xlink_rocket.h"



// 放到 DMA1/DMA2 能访问的 AXI SRAM
RAM_D1_BUF uint8_t buf[5] = {0xDD, 0x78, 0x80, 0x7F, 1};

uint8_t SPI_TX[10] = {1,2,3,4,5,6,7,8,9,10};
uint8_t SPI_RX[10] = {0};
uint16_t laji_1 = 0;
HAL_StatusTypeDef ret1, ret2;
extern xlink_baro_t baro;
void Task_Test(void *argument)
{
    // printf("1-任务启动中\r\n");

    while (1)
    {
        laji_1++;
        printf("congji:%ld time:%ld\r\n",
               (uint32_t)baro.timestamp / 1000, (uint32_t)HAL_GetTick() / 1000);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}




//内核分配编译问题？？？？
//调试下载编译按键问题？？？？
//VSCODE 爆红问题？？？？


