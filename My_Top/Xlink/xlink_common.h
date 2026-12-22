#pragma once

/*
 * xlink_common.h — xlink 核心解析与缓冲区管理
 *
 * 包含：
 *   1. CRC 校验计算（逐字节异或）
 *   2. 多通道接收缓冲区和状态管理
 *   3. 逐字节帧解析状态机（xlink_frame_char）
 *   4. 消息编码为字节流（xlink_sendto_buffer）
 *   5. 发送函数注册机制（每通道注册一个底层写函数）
 *
 * 所有函数为 static inline，直接在头文件中实现，无 .c 依赖。
 */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "xlink_define.h"
// #include "xlink_util.h"

#ifdef __cplusplus
extern "C" {
#endif

// ── 协议常量 ──
#define XLINK_MSG_HEAD 0xFC                                  // 帧头标识
#define XLINK_MSG_LEN_MAX (sizeof(xlink_msg_t))              // 一帧最大字节数

// ── 发送函数类型 ──
// 每个通道注册一个底层写函数（如 UART 发送），返回实际写入字节数。
// 注册的函数签名必须与此完全一致（注意 len 是 uint16_t）
typedef uint8_t (*xlink_write_func_t)(uint8_t *data, uint16_t len);

// ── 全局变量（定义在 xlink_common.c）──
extern uint8_t _xl_rx_buffer[XLINK_CHANNEL_MAX][XLINK_MSG_LEN_MAX];  // 每通道接收缓冲区
extern xlink_status_t _xl_chan_status[XLINK_CHANNEL_MAX];             // 每通道解析状态
extern xlink_write_func_t _xl_chan_write_func[XLINK_CHANNEL_MAX];     // 每通道发送函数指针


// ── CRC 计算 ──
// 逐字节异或（XOR），简单快速，适合短帧校验
// data: 数据指针，len: 字节数，crc_init: 初始值（通常 0x00）
static inline uint8_t _xlink_crc_calc(uint8_t *data, uint16_t len, uint8_t crc_init)
{
    uint8_t crc_val = crc_init;
    while (len--)
    {
        crc_val ^= data[len];
    }
    return crc_val;
}

// ── CRC 校验 ──
// 计算 data 的 CRC 并与给定值比较，返回是否一致
static inline bool _xlink_crc_check(uint8_t *data, uint16_t len, uint8_t crc_val)
{
    return (_xlink_crc_calc(data, len, 0x00) == crc_val);
}


// ── 获取指定通道的接收缓冲区 ──
// 返回缓冲区首地址，通道号非法返回 NULL
// 注：_xl_rx_buffer[chan] 是数组，自动退化为指针，不用加 &
static inline uint8_t *_xlink_get_chan_buffer(uint8_t chan)
{
    if (chan >= XLINK_CHANNEL_MAX)
    {
        return NULL;
    }
    return _xl_rx_buffer[chan];
}



// ── 获取指定通道的状态结构体指针 ──
// 通道号非法返回 NULL
// 注：结构体是值，须加 & 取地址（与上面数组退化不同）
static inline xlink_status_t *_xlink_get_chan_status(uint8_t chan)
{
    if (chan >= XLINK_CHANNEL_MAX)
    {
        return NULL;
    }
    return &_xl_chan_status[chan];
}


// ── 帧解析状态机（核心函数）──
// 逐字节喂入，自动拼装完整帧并校验 CRC
//
// 参数：
//   chan:  通道号 (0~3)
//   c:     当前收到的一个字节
//   msg:   输出参数，帧解析成功时拷贝完整消息（可为 NULL）
//   _status: 输出参数，返回当前通道状态快照（可为 NULL）
//
// 返回：xlink_framing_t（INCOMPLETE=解析中，OK=帧完成，BAD_CRC/BAD_FRAME=出错）
//
// 解析流程：
//   IDLE → 收到 0xFC → GOT_STX → 逐字节收地址/ID/长度 → GOT_PAYLOAD → 收CRC → 校验
static inline uint8_t xlink_frame_char(uint8_t chan, uint8_t c, xlink_msg_t *msg, xlink_status_t *_status)
{
    xlink_msg_t *buffer = (xlink_msg_t *)_xlink_get_chan_buffer(chan);
    xlink_status_t *status = _xlink_get_chan_status(chan);
    switch (status->state)
    {
    case XLINK_PARSE_STATE_UNINIT:
    case XLINK_PARSE_STATE_IDLE:
    case XLINK_PARSE_STATE_GOT_CRC:
        // 等待帧头 0xFC
        if (c == XLINK_MSG_HEAD)
        {
            memset(buffer, 0, sizeof(xlink_msg_t));    // 清空缓冲区
            buffer->head = c;                           // 存帧头
            status->state = XLINK_PARSE_STATE_GOT_STX;  // → 已收到帧头
            status->framing = XLINK_FRAMING_INCOMPLETE;
        }
        else
        {
            status->state = XLINK_PARSE_STATE_IDLE;     // 非帧头，回空闲
            status->framing = XLINK_FRAMING_BAD_FRAME;
        }
        break;

    case XLINK_PARSE_STATE_GOT_STX:
        // 收源系统 ID
        buffer->source_system_id = c;
        status->state = XLINK_PARSE_STATE_GOT_SSID;
        break;

    case XLINK_PARSE_STATE_GOT_SSID:
        // 收源组件 ID
        buffer->source_component_id = c;
        status->state = XLINK_PARSE_STATE_GOT_SCID;
        break;

    case XLINK_PARSE_STATE_GOT_SCID:
        // 收目标系统 ID
        buffer->target_system_id = c;
        status->state = XLINK_PARSE_STATE_GOT_TSID;
        break;

    case XLINK_PARSE_STATE_GOT_TSID:
        // 收目标组件 ID
        buffer->target_component_id = c;
        status->state = XLINK_PARSE_STATE_GOT_TCID;
        break;

    case XLINK_PARSE_STATE_GOT_TCID:
        // 收消息 ID
        buffer->msg_id = c;
        status->state = XLINK_PARSE_STATE_GOT_MSG_ID;
        break;

    case XLINK_PARSE_STATE_GOT_MSG_ID:
        // 收数据长度（1~80 合法，0 和 >80 非法）
        if ((c > 0) &&
            (c <= XLINK_DATA_LEN_MAX))
        {
            buffer->data_len = c;
            status->data_pos = 0;
            status->state = XLINK_PARSE_STATE_GOT_DATA_LEN;
        }
        else
        {
            status->state = XLINK_PARSE_STATE_IDLE;
            status->framing = XLINK_FRAMING_BAD_FRAME;
        }
        break;

    case XLINK_PARSE_STATE_GOT_DATA_LEN:
        // 逐字节复制载荷数据
        buffer->data[status->data_pos] = c;
        status->data_pos++;
        if (status->data_pos == buffer->data_len)   // 载荷收完
        {
            status->state = XLINK_PARSE_STATE_GOT_PAYLOAD;
        }
        break;

    case XLINK_PARSE_STATE_GOT_PAYLOAD:
        // 收 CRC 并校验（对 head 之后到 data 末尾的字节做 XOR）
        buffer->crc = c;
        if (_xlink_crc_check((uint8_t *)buffer + sizeof(buffer->head), buffer->data_len + offsetof(xlink_msg_t, data) - sizeof(buffer->head), buffer->crc))
        {
            status->state = XLINK_PARSE_STATE_GOT_CRC;    // CRC 正确
            status->framing = XLINK_FRAMING_OK;
        }
        else
        {
            status->state = XLINK_PARSE_STATE_IDLE;       // CRC 错误
            status->framing = XLINK_FRAMING_BAD_CRC;
        }
        break;

    case XLINK_PARSE_STATE_GOT_BAD_CRC:
        status->state = XLINK_PARSE_STATE_IDLE;
        status->framing = XLINK_FRAMING_BAD_CRC;
        break;

    default:
        break;
    }

    // 帧解析成功：递增计数，拷贝消息到输出参数
    if (status->framing == XLINK_FRAMING_OK)
    {
        status->rx_cnt++;
        if (msg != NULL)
        {
            *msg = *buffer;
        }
    }
    // 拷贝状态快照到输出参数
    if (_status != NULL)
    {
        *_status = *status;
    }
    return status->framing;
}


// ── 逐字节解析入口（简化版，接收侧 RX）──
// 喂入一个字节，返回 true 表示收到完整帧（内部调用 xlink_frame_char）
// 与发送侧的 xlink_get_msg_length 相对：一个拼收，一个算发
static inline bool xlink_parse_char(uint8_t chan, uint8_t c, xlink_msg_t *msg, xlink_status_t *_status)
{
    if ((chan >= XLINK_CHANNEL_MAX) ||
        (msg == NULL))
    {
        return false;
    }
    return (xlink_frame_char(chan, c, msg, _status) == XLINK_FRAMING_OK);
}


// ── 计算一帧的总字节长度（发送侧 TX）──
// = data_len + 8：帧头(1)+地址(4)+msg_id(1)+data_len(1)+载荷(data_len)+CRC(1)
// 其中 sizeof(crc) 那 1 字节就是 CRC 在帧尾的坑，由调用方填入 buffer[size-1]
static inline uint8_t xlink_get_msg_length(xlink_msg_t *msg)
{
    if (msg == NULL)
    {
        return 0;
    }
    return (msg->data_len + offsetof(xlink_msg_t, data) + sizeof(msg->crc));
}


// ── 将消息结构体序列化到字节缓冲区 ──
// ⚠ 结构体布局 ≠ 线上布局：data[] 固定 80 字节有空余，crc 在偏移 87。
//   此函数"压缩"打包：拷贝头部+有效载荷，再把 CRC 挪到载荷之后，返回帧长。
static inline uint8_t xlink_sendto_buffer(const xlink_msg_t *msg, uint8_t *buf)
{
    if (msg == NULL || buf == NULL)
    {
        return 0;
    }
    // 拷贝 head ~ data（不含 CRC，因为 data[] 是固定长度数组）
    memcpy(buf, msg, offsetof(xlink_msg_t, data) + msg->data_len);
    // 追加 CRC（紧跟在有效数据之后）
    memcpy(buf + offsetof(xlink_msg_t, data) + msg->data_len, &msg->crc, sizeof(msg->crc));
    uint8_t len = offsetof(xlink_msg_t, data) + msg->data_len + sizeof(msg->crc);
    return len;
}


// ── 统计接口 ──
// 获取指定通道的累计收/发帧数
static inline uint32_t xlink_get_rx_cnt(uint8_t chan)
{
    xlink_status_t *status = _xlink_get_chan_status(chan);
    if (status == NULL)
    {
        return 0;
    }
    return status->rx_cnt;
}

static inline uint32_t xlink_get_tx_cnt(uint8_t chan)
{
    xlink_status_t *status = _xlink_get_chan_status(chan);
    if (status == NULL)
    {
        return 0;
    }
    return status->tx_cnt;
}


// ── 发送函数注册（回调机制）──
// 注册 = 把你的发送函数地址存进通道表（存"电话号码"），
// 发送时 xlink_get_write_func 取出并调用（"回呼"）——库因此不依赖具体硬件。
// 用法：xlink_register_write_func(0, my_uart_send);   // 函数名即地址，不加括号
static inline bool xlink_register_write_func(uint8_t chan, xlink_write_func_t write_func)
{
    if ((chan >= XLINK_CHANNEL_MAX) || write_func == NULL)
    {
        return false;
    }
    _xl_chan_write_func[chan] = write_func;
    return true;
}



// 获取指定通道已注册的发送函数
static inline xlink_write_func_t xlink_get_write_func(uint8_t chan)
{
    if (chan >= XLINK_CHANNEL_MAX)
    {
        return NULL;
    }
    return _xl_chan_write_func[chan];
}

#ifdef __cplusplus
}
#endif







