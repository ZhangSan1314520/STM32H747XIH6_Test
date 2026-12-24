#include "FreeRTOS.h"
#include "task.h"
#include "xlink_rocket.h"
#include "MC_Serial.hpp"
#include "my_spi.hpp"
#include "HAL_System.hpp"

#define XLINK_LOOPBACK_MODE   1    // 1=回环测试，0=真实器件
#define SPI_RX_LEN 512
// ── 回环数据暂存区 ──
// SPI_WriteRead 发的同时收到的数据先存这里，read_message 再喂给解析器
static uint8_t rx_capture[SPI_RX_LEN];
static uint16_t rx_capture_len = 0;

// ── 发送函数 ──
// SPI_WriteRead 发的同时收回来：回环模式收到的是自己的帧，真实器件收到的是命令阶段响应
static uint8_t xlink_spi_write(uint8_t *data, uint16_t len)
{
    if (rx_capture_len + len > sizeof(rx_capture))
        return 0;  // 缓冲区满了，丢弃

    if (SPI_WriteRead(data, &rx_capture[rx_capture_len], len))  //读取的存到尾部
    {
        rx_capture_len += len;   // 累加，不覆盖
        return len;
    }
    return 0;    
}


void XlinkInit()
{
    xlink_register_write_func(XLINK_CHANNEL_0, xlink_spi_write);// 注册写函数
}

void send_message(void)// 发送消息
{
    xlink_request_data_t msg1;
    msg1.sersor_type = 2;
    msg1.sensor_id = 91;

    xlink_imu_t msg2;
    msg2.sensor_id = 92;
    msg2.timestamp = HAL_System::get_tick_ms();
    msg2.acc_x = 2.6f;
    msg2.acc_y = 3.6f;
    msg2.acc_z = 4.6f;
    msg2.gyro_x = 5.6f;
    msg2.gyro_y = 6.6f;
    msg2.gyro_z = 7.6f;
    msg2.mx = 8.6f;
    msg2.my = 9.6f;
    msg2.mz = 10.6f;

    xlink_baro_t msg3;
    msg3.sensor_id = 96;
    msg3.timestamp = HAL_System::get_tick_ms();
    
    xlink_request_data_send(XLINK_CHANNEL_0, 255, 255, &msg1);
    xlink_imu_send(XLINK_CHANNEL_0, 255, 255, &msg2);
    xlink_baro_send(XLINK_CHANNEL_0, 255, 255, &msg3);

}


// ── 读取 + 解析 ──

xlink_request_data_t req;
xlink_imu_t imu;
xlink_baro_t baro;

// 逐字节喂状态机拼帧，拼完一帧就做 ID 过滤 + decode 分发
static void feed_and_parse(const uint8_t *data, uint16_t len)
{
    xlink_msg_t msg;
    for (uint16_t i = 0; i < len; i++)
    {
        if (!xlink_parse_char(XLINK_CHANNEL_0, data[i], &msg, NULL))
            continue;

        // ── 目标过滤：只处理发给自己的帧（或广播）──
        if (msg.target_system_id != 1 &&
            msg.target_system_id != XLINK_SYSTEM_ID_BROADCAST)
            continue;

        if (msg.target_component_id != 1 &&
            msg.target_component_id != XLINK_COMPONENT_ID_BROADCAST)
            continue;

        // ── 按消息类型分发 ──
        switch (msg.msg_id)
        {
        case XLINK_MSG_ID_REQUEST_DATA:
        {
            xlink_request_data_decode(&msg, &req);
            // TODO: 处理 req
            break;
        }
        case XLINK_MSG_ID_IMU:
        {
            xlink_imu_decode(&msg, &imu);
            // TODO: 处理 imu
            break;
        }
        case XLINK_MSG_ID_BARO:
        {
            xlink_baro_decode(&msg, &baro);
            // TODO: 处理 baro
            break;
        }
        default:
            break;
        }
    }
}

void read_message(void)
{
    #if XLINK_LOOPBACK_MODE
    // 1.解析回环数据
    if (rx_capture_len > 0)
    {
        feed_and_parse(rx_capture, rx_capture_len);
        rx_capture_len = 0;
    }
    #else
    //2.解析真实SPI数据
    uint8_t rx_buf[SPI_RX_LEN];
    SPI_Read(rx_buf, sizeof(rx_buf));
    feed_and_parse(rx_buf, sizeof(rx_buf));
    #endif
}


void Task_Xlink(void *argument)
{
    XlinkInit();
    while (1)
    {
        send_message();
        read_message();

        vTaskDelay(10);
    }
}
