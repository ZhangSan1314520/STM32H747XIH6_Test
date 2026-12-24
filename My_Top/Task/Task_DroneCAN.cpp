
#include "FreeRTOS.h"
#include "task.h"
#include "MC_Serial.hpp"
#include "dronecan_jiexi.hpp"
#include "my_uav_can.hpp"

float duoji[] = {30.0, 45.0, 99.0, 360.0, 300.0, 250.0, 200.0, 150.0};
uint16_t duoji_len = sizeof(duoji) / sizeof(duoji[0]);

int16_t diantiao[] = {-60, 20, 100, 30, -600, 100, 200, 300, -200, -300, -400, 500, 600, 700, 800};
uint16_t diantiao_len = sizeof(diantiao) / sizeof(diantiao[0]);


void Task_DroneCAN(void *argument)
{
    My_Canard_Init();   // ← 初始化 Canard 协议栈 + 设置节点 ID (91)
    vTaskDelay(pdMS_TO_TICKS(50));
    while (1)
    {
        // DroneCan_Send_Servo(duoji, duoji_len); //发送舵机位置命令
        // DroneCan_Send_Heartbeat(); // 发送心跳包
        if (drone_servo.updated)
        {
            printf("舵机指令");
            for (uint16_t i = 0; i < drone_servo.cmd_cnt; i++)
            {
                printf("id[%d] = %.3f  ", drone_servo.cmd[i].actuator_id, drone_servo.cmd[i].command_value);
            }
            printf("\r\n");
            drone_servo.updated = false;
        }

        if (drone_heartbeat.updated)
        {
            printf("心跳包: %ds %d  %d  %d  %d\r\n",
                drone_heartbeat.uptime_sec   ,   // 飞控运行了多久
                drone_heartbeat.health    ,   // 飞控健康状态
                drone_heartbeat.mode    , // 飞控模式
                drone_heartbeat.vendor_status, // 飞控厂商状态
                drone_heartbeat.updated);
            drone_heartbeat.updated = false;
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

























// RxMsg msg_rx;

// uint8_t tx[8] = {0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88};


// void Task_DroneCAN(void *argument)
// {
//     My_Can_Init();
//     vTaskDelay(pdMS_TO_TICKS(50));
//     while (1)
//     {

//         bool ok = My_Can_Send(133, tx, 8, false);   // 标准帧
//         printf("send=%d\r\n", ok);

//         vTaskDelay(pdMS_TO_TICKS(5));               // 给硬件一点时间
//         if (My_CAN_Poll(&msg_rx)) {
//             printf("rx id=%u ide=%d len=%u data=%02X %02X %02X %02X\r\n",
//                 msg_rx.can_id, msg_rx.ide, msg_rx.len,
//                 msg_rx.data[0], msg_rx.data[1], msg_rx.data[2], msg_rx.data[3]);
//         } else {
//             printf("poll empty!\r\n");
//         }
//         vTaskDelay(pdMS_TO_TICKS(300));
//     }

// }


