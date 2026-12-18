
#include "FreeRTOS.h"
#include "task.h"
#include "MC_Serial.hpp"
#include "My_Vofa.hpp"
#include "uorb.hpp"
#include "bsp.hpp"
#include "FocMotor_ClosedLoop.hpp"
#include "My_FM24V02A.hpp"


uint16_t laji_1 = 0;


HAL_StatusTypeDef ret1, ret2;

void Task_Test(void *argument)
{
    printf("1-任务启动中\r\n");

    while (1)
    {
        
        printf("laji_1:%d\r\n", laji_1);
        laji_1++;
        vTaskDelay(pdMS_TO_TICKS(1000));

    }
}





