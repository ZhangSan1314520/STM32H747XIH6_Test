#include "xlink_common.h"

/*
 * xlink_common.c — xlink 全局变量定义
 *
 * 定义 4 个通信通道的接收缓冲区、解析状态和发送函数指针。
 * 每个通道独立维护，支持多路 UART 同时通信。
 */

// 每通道接收缓冲区（存放正在拼装的帧数据）
uint8_t _xl_rx_buffer[XLINK_CHANNEL_MAX][XLINK_MSG_LEN_MAX] = {};

// 每通道解析状态（初始为空闲、无错误、计数清零）
xlink_status_t _xl_chan_status[XLINK_CHANNEL_MAX] = {
    {.channel = XLINK_CHANNEL_0, .state = XLINK_PARSE_STATE_IDLE, .framing = XLINK_FRAMING_INCOMPLETE, .rx_cnt = 0, .tx_cnt = 0},
    {.channel = XLINK_CHANNEL_1, .state = XLINK_PARSE_STATE_IDLE, .framing = XLINK_FRAMING_INCOMPLETE, .rx_cnt = 0, .tx_cnt = 0},
    {.channel = XLINK_CHANNEL_2, .state = XLINK_PARSE_STATE_IDLE, .framing = XLINK_FRAMING_INCOMPLETE, .rx_cnt = 0, .tx_cnt = 0},
    {.channel = XLINK_CHANNEL_3, .state = XLINK_PARSE_STATE_IDLE, .framing = XLINK_FRAMING_INCOMPLETE, .rx_cnt = 0, .tx_cnt = 0},
};

// 每通道发送函数指针（初始为 NULL，需通过 xlink_register_write_func 注册）
xlink_write_func_t _xl_chan_write_func[XLINK_CHANNEL_MAX] = {};



