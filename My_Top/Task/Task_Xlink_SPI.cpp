#include "FreeRTOS.h"
#include "task.h"
#include "xlink_rocket.h"
#include "MC_Serial.hpp"
#include "my_spi.hpp"
#include "HAL_System.hpp"

#define XLINK_LOOPBACK_MODE   0     // 1=回环测试，0=真实器件
#define XLINK_SPI_STREAM_LEN  512   // 一次 SPI 交换的字节数（主机/从机两侧必须一致）
// 任务轮询周期（毫秒）—— 从机侧（本工程 H7）必须为 0：
// 从机只有在"已武装、SPE 已开、TX FIFO 已装好"之后被主机打时钟才有效；
// 若和主机一样延时 20ms，主机醒来先起时钟，从机晚几微秒才武装，
// 就会丢掉开头几个字节 → TSIZE 凑不满 512 → 相位永远错开，主机一直读到 0xFF 尾巴。
// 所以从机不延时，SPI_WriteRead 本身会阻塞到主机打完时钟，天然被主机节拍带着走。
#define XLINK_SPI_PERIOD_MS   0

// ── 收发流缓冲 ──
// 从机不能"一帧一次事务"：每帧单独武装会在帧与帧之间关 SPE，MISO 悬空变 0xFF，
// 帧还会被主机的读切碎。统一做法：本侧要发的所有帧先拼进 tx_stream，不足补 0xFF，
// 再和对面做一次 XLINK_SPI_STREAM_LEN 字节的全双工交换，收到的整段交给解析状态机。
RAM_D1_BUF static uint8_t  tx_stream[XLINK_SPI_STREAM_LEN];  // DMA1 访问不了 DTCM，必须放 AXI SRAM
static uint16_t tx_stream_len = 0;
RAM_D1_BUF static uint8_t  rx_stream[XLINK_SPI_STREAM_LEN];  // RX DMA 目标同理

// ── 发送函数（注册给 xlink）：只入缓冲，不碰 SPI ──
static uint8_t xlink_spi_write(uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0)
        return 0;
    if (tx_stream_len + len > sizeof(tx_stream))
        return 0;  // 缓冲区满了，丢弃

    memcpy(&tx_stream[tx_stream_len], data, len);
    tx_stream_len += len;
    return len;
}


void XlinkInit()
{
    xlink_register_write_func(XLINK_CHANNEL_0, xlink_spi_write);// 注册写函数
}

// 本侧要发的消息：全部追加进 tx_stream，由 xlink_spi_poll 统一发出去
void send_message(void)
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


// ── 一次 SPI 流交换（模块入口，主机/从机共用同一套）──
// 1. 清空发送流
// 2. send_message() 把本侧所有帧追加进 tx_stream
// 3. 未用部分补 0xFF（对面解析时会自动忽略）
// 4. 一次 XLINK_SPI_STREAM_LEN 字节全双工交换（主机产生时钟，从机交出数据）
// 5. 收到的整段字节流喂给解析状态机（帧长不定、夹杂垃圾都由状态机处理）
static void xlink_spi_poll(void)
{
    tx_stream_len = 0; 
    send_message();
    memset(&tx_stream[tx_stream_len], 0xFF, sizeof(tx_stream) - tx_stream_len);//清零剩下的部分

    if (!SPI_WriteRead(tx_stream, rx_stream, sizeof(tx_stream)))
        return;  // 超时/出错，本轮丢弃

#if XLINK_LOOPBACK_MODE
    feed_and_parse(tx_stream, sizeof(tx_stream));   // 回环：发出去的就是收到的
#else
    feed_and_parse(rx_stream, sizeof(rx_stream));
#endif
}


void Task_Xlink_SPI(void *argument)
{
    XlinkInit();
    while (1)
    {
        xlink_spi_poll();
        vTaskDelay(XLINK_SPI_PERIOD_MS);
    }
}



