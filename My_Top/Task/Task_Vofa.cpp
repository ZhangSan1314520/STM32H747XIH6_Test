
#include "FreeRTOS.h"
#include "task.h"
#include "My_Vofa.hpp"
#include "MC_Serial.hpp"
#include "uorb.hpp"

// ===== Vofa 发送任务 =====
void Task_VofaTx(void *argument)
{
    while (1)
    {
        Vofa_SendFireWater_VA(Vofa_huart,2,1.65f,3.256f);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

