#pragma once

/*
 * xlink_define.h — xlink 协议数据结构定义
 *
 * 定义了帧结构体、通道枚举、解析状态机状态、帧校验结果等基础类型。
 * 本文件不包含任何逻辑，只定义数据结构。
 */

#include <stdint.h>

// ── 编译器兼容宏 ──
// GCC/ARMCC 下将结构体按 1 字节对齐（用于网络帧序列化）
#if defined(__GNUC__)
#define __PACKED_STRUCT struct __attribute__((packed, aligned(1)))
#define __weak __attribute__((weak))
#endif

// ── 协议常量 ──
#define XLINK_DATA_LEN_MAX 80   // 数据载荷最大长度（字节）


// ── 通道枚举 ──
// 支持 4 个独立通信通道（如 4 路 UART）
typedef enum
{
    XLINK_CHANNEL_0,
    XLINK_CHANNEL_1,
    XLINK_CHANNEL_2,
    XLINK_CHANNEL_3,
    XLINK_CHANNEL_MAX   // 通道总数（=4）
} xlink_channel_t;


// ── 解析状态机状态 ──
// 逐字节解析帧数据，每收一个字节跳转到下一状态
typedef enum
{
    XLINK_PARSE_STATE_UNINIT = 0,   // 未初始化
    XLINK_PARSE_STATE_IDLE,         // 空闲，等待帧头
    XLINK_PARSE_STATE_GOT_STX,      // 已收到帧头 0xFC
    XLINK_PARSE_STATE_GOT_SSID,     // 已收到源系统 ID
    XLINK_PARSE_STATE_GOT_SCID,     // 已收到源组件 ID
    XLINK_PARSE_STATE_GOT_TSID,     // 已收到目标系统 ID
    XLINK_PARSE_STATE_GOT_TCID,     // 已收到目标组件 ID
    XLINK_PARSE_STATE_GOT_MSG_ID,   // 已收到消息 ID
    XLINK_PARSE_STATE_GOT_DATA_LEN, // 已收到数据长度，开始收载荷
    XLINK_PARSE_STATE_GOT_PAYLOAD,  // 载荷收完，等待 CRC
    XLINK_PARSE_STATE_GOT_CRC,      // CRC 校验通过（一帧完成）
    XLINK_PARSE_STATE_GOT_BAD_CRC   // CRC 校验失败
} xlink_parse_state_t;


// ── 帧校验结果 ──      
typedef enum
{
    XLINK_FRAMING_INCOMPLETE = 0,   // 帧未收完（解析中）
    XLINK_FRAMING_OK = 1,           // 帧完整且 CRC 正确
    XLINK_FRAMING_BAD_CRC = 2,      // CRC 校验失败
    XLINK_FRAMING_BAD_FRAME = 3     // 帧格式错误（帧头/长度异常）
} xlink_framing_t;


// ── 通道运行状态 ──
// 每个通道维护一份，记录解析进度和收发计数
typedef struct
{
    uint8_t channel;            // 通道号
    xlink_parse_state_t state;  // 当前解析状态
    xlink_framing_t framing;    // 最近一次帧校验结果
    uint8_t data_pos;           // 载荷已接收字节数
    uint32_t rx_cnt;            // 累计接收帧数
    uint32_t tx_cnt;            // 累计发送帧数
} xlink_status_t;


// ── 帧结构体（packed，1 字节对齐，直接用于序列化）──
//
// ⚠ 结构体固定 88 字节（data[] 全长 80），而线上帧只有 8+data_len 字节。
//   crc 字段在结构体里位于偏移 87，线上却要求紧跟载荷——发送时需挪位，
//   见 encode 里 data[data_len]=crc 和 xlink_sendto_buffer 的处理。
//
// 线上帧格式（总长 = 8 + data_len）：
// ┌──────┬──────┬──────┬──────┬──────┬──────┬─────────┬──────────┬─────┐
// │ head │ src_ │ src_ │ tgt_ │ tgt_ │ msg_ │ data_len│   data   │ crc │
// │ 0xFC │ sys  │ comp │ sys  │ comp │  id  │         │ 0~80B   │     │
// └──────┴──────┴──────┴──────┴──────┴──────┴─────────┴──────────┴─────┘
//  偏移:  0      1      2      3      4      5        6        7..    87*
typedef __PACKED_STRUCT
{
    uint8_t head;                     // 帧头，固定 0xFC
    uint8_t source_system_id;         // 源系统 ID（谁发的）
    uint8_t source_component_id;      // 源组件 ID（哪个模块发的）
    uint8_t target_system_id;         // 目标系统 ID（发给谁）
    uint8_t target_component_id;      // 目标组件 ID（发给哪个模块）
    uint8_t msg_id;                   // 消息 ID（消息类型，见 xlink_protocol.h）
    uint8_t data_len;                 // 数据长度（data[] 有效字节数）
    uint8_t data[XLINK_DATA_LEN_MAX]; // 数据载荷（实际用 data_len 个字节）
    uint8_t crc;                      // CRC 校验值（对 head 之后所有字节异或）
}
xlink_msg_t;






