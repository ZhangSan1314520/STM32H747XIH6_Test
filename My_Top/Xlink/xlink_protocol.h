#pragma once

/*
 * xlink_protocol.h — xlink 消息协议定义与编解码
 *
 * 定义具体的消息类型（ID + 数据结构），并提供每种消息的：
 *   - decode: 从 xlink_msg_t 解析出消息结构体
 *   - encode: 从消息结构体打包成 xlink_msg_t（含 CRC 计算）
 *   - send:   通过注册的底层发送函数直接发出
 *   - send_broadcast: 广播发送
 *
 * 添加新消息的步骤：
 *   1. 在 XLINK_MSG_ID_TYPE 枚举里加一个 ID
 *   2. 定义消息的 packed 结构体
 *   3. 写 decode/encode/send 函数（可仿照已有模板）
 */

#include "xlink_common.h"
#include "xlink_config.h"

// ══════════════════════════════════════════════════════════════
//  消息 ID 枚举（每种消息类型一个 ID）
// ══════════════════════════════════════════════════════════════
typedef enum
{
    XLINK_MSG_ID_XIAOXI1, // 消息1（示例）
    XLINK_MSG_ID_XIAOXI2, // 消息2（示例）
} XLINK_MSG_ID_TYPE;


// ══════════════════════════════════════════════════════════════
//  消息数据结构定义（packed，1 字节对齐，直接 memcpy 到 data[]）
// ══════════════════════════════════════════════════════════════

// 消息1：示例消息（3 个字段）
typedef __PACKED_STRUCT
{
    uint8_t ziduan1;  // 字段1：1 字节
    uint32_t ziduan2; // 字段2：4 字节
    uint8_t ziduan3;  // 字段3：1 字节
}
xlink_xiaoxi1_t;    // 总大小 = 6 字节

// 消息2：示例消息（3 个字段）
typedef __PACKED_STRUCT
{
    char ziduan111;     // 字段1：1 字节（char 类型）
    uint16_t ziduan222; // 字段2：2 字节
    uint32_t ziduan333; // 字段3：4 字节
}
xlink_xiaoxi2_t;    // 总大小 = 7 字节


// ══════════════════════════════════════════════════════════════
//  解码函数：从 xlink_msg_t → 消息结构体
// ══════════════════════════════════════════════════════════════

// 解码消息1：校验 msg_id 和 data_len，然后 memcpy 到输出结构体
// （encode 的反操作：data[] 无名字节 → 有字段名的结构体）
static inline bool xlink_xiaoxi1_decode(xlink_msg_t *msg, xlink_xiaoxi1_t *xiaoxi1)
{
    if (msg == NULL)
    {
        return false;
    }
    // 校验消息 ID 和数据长度是否匹配
    if ((msg->msg_id != XLINK_MSG_ID_XIAOXI1) ||
        (msg->data_len != sizeof(xlink_xiaoxi1_t)))
    {
        return false;
    }
    // 拷贝载荷到输出结构体（传 NULL 时只校验不拷贝）
    if(xiaoxi1 != NULL)
    {
        memcpy(xiaoxi1, msg->data, sizeof(xlink_xiaoxi1_t));
    }
    return true;
}

// 解码消息2（逻辑同上）
static inline bool xlink_xiaoxi2_decode(xlink_msg_t *msg, xlink_xiaoxi2_t *xiaoxi2)
{
    if (msg == NULL)
    {
        return false;
    }
    if ((msg->msg_id != XLINK_MSG_ID_XIAOXI2) ||
        (msg->data_len != sizeof(xlink_xiaoxi2_t)))
    {
        return false;
    }
    if(xiaoxi2 != NULL)
    {
        memcpy(xiaoxi2, msg->data, sizeof(xlink_xiaoxi2_t));
    }
    return true;
}


// ══════════════════════════════════════════════════════════════
//  编码函数：从消息结构体 → xlink_msg_t（含 CRC 计算）
// ══════════════════════════════════════════════════════════════

// 编码消息1：填帧头、消息 ID、长度，拷贝数据，计算 CRC
static inline bool xlink_xiaoxi1_encode(xlink_xiaoxi1_t *xiaoxi1, xlink_msg_t *msg)
{
    if (msg == NULL || xiaoxi1 == NULL)
    {
        return false;
    }
    msg->head = XLINK_MSG_HEAD;                        // 帧头 0xFC
    msg->msg_id = XLINK_MSG_ID_XIAOXI1;               // 消息 ID
    msg->data_len = sizeof(xlink_xiaoxi1_t);          // 数据长度
    memcpy(msg->data, xiaoxi1, msg->data_len);        // 拷贝载荷
    // 计算 CRC：对 head 之后到 data 末尾的字节做 XOR
    msg->crc = _xlink_crc_calc((uint8_t *)msg + sizeof(msg->head), msg->data_len + offsetof(xlink_msg_t, data) - sizeof(msg->head), 0x00);
    // 将 CRC 抄到 data[data_len]（载荷后第一个空位）：CRC 在结构体里位于
    // 偏移 87，线上要求紧跟载荷；抄过来后内存前 data_len+8 字节可直接当帧发
    msg->data[msg->data_len] = msg->crc;  
    return true;
}

// 编码消息2（逻辑同上）
static inline bool xlink_xiaoxi2_encode(xlink_xiaoxi2_t *xiaoxi2, xlink_msg_t *msg)
{
    if (msg == NULL || xiaoxi2 == NULL)
    {
        return false;
    }
    msg->head = XLINK_MSG_HEAD;
    msg->msg_id = XLINK_MSG_ID_XIAOXI2;
    msg->data_len = sizeof(xlink_xiaoxi2_t);
    memcpy(msg->data, xiaoxi2, msg->data_len);
    msg->crc = _xlink_crc_calc((uint8_t *)msg + sizeof(msg->head), msg->data_len + offsetof(xlink_msg_t, data) - sizeof(msg->head), 0x00);
    msg->data[msg->data_len] = msg->crc;
    return true;
}


// ══════════════════════════════════════════════════════════════
//  发送函数：编码 + 通过底层写函数发出
// ══════════════════════════════════════════════════════════════

// 点对点发送消息1
// 流程：检查 → 填地址 → encode → 算帧长放 CRC → 回调注册的发送函数
// 返回底层实际发送的字节数，0 = 失败（通道非法/空指针/未注册发送函数）
static inline uint8_t xlink_xiaoxi1_send(uint8_t channel, uint8_t target_system_id, uint8_t target_component_id, xlink_xiaoxi1_t *xiaoxi1)
{
    if ((channel >= XLINK_CHANNEL_MAX) || xiaoxi1 == NULL)
    {
        return 0;
    }
    if (xlink_get_write_func(channel) == NULL)   // 未注册发送函数
    {
        return 0;
    }
    xlink_msg_t msg;
    // (void *)&msg;
    msg.source_system_id = XLINK_SELF_SYSTEM_ID;          // 填本机源地址
    msg.source_component_id = XLINK_SELF_COMPONENT_ID;
    msg.target_system_id = target_system_id;              // 填目标地址
    msg.target_component_id = target_component_id;
    uint8_t *buffer = (uint8_t *)&msg;                  // 结构体降为字节指针（换视角不拷贝），好喂串口
    xlink_xiaoxi1_encode(xiaoxi1, &msg);                  // 编码（含 CRC）
    uint8_t size = xlink_get_msg_length(&msg);            // 计算帧长 = data_len+8
    buffer[size - 1] = msg.crc;                           // CRC 放到帧尾（同 encode 的 data[data_len]，双保险）

    return xlink_get_write_func(channel)(buffer, size);   // 调用底层发送
}

// 点对点发送消息2（逻辑同上）
static inline uint8_t xlink_xiaoxi2_send(uint8_t channel, uint8_t target_system_id, uint8_t target_component_id, xlink_xiaoxi2_t *xiaoxi2)
{
    if ((channel >= XLINK_CHANNEL_MAX) || xiaoxi2 == NULL)
    {
        return 0;
    }
    if (xlink_get_write_func(channel) == NULL)
    {
        return 0;
    }
    xlink_msg_t msg;
    msg.source_system_id = XLINK_SELF_SYSTEM_ID;
    msg.source_component_id = XLINK_SELF_COMPONENT_ID;
    msg.target_system_id = target_system_id;
    msg.target_component_id = target_component_id;
    uint8_t *buffer = (uint8_t *)&msg;
    xlink_xiaoxi2_encode(xiaoxi2, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}

// 广播发送消息1（目标地址 = 255/255，所有设备都收）
static inline uint8_t xlink_xiaoxi1_send_broadcast(uint8_t channel, xlink_xiaoxi1_t *xiaoxi1)
{
    if ((channel >= XLINK_CHANNEL_MAX) || xiaoxi1 == NULL)
    {
        return 0;
    }
    if (xlink_get_write_func(channel) == NULL)
    {
        return 0;
    }
    xlink_msg_t msg;
    msg.source_system_id = XLINK_SELF_SYSTEM_ID;
    msg.source_component_id = XLINK_SELF_COMPONENT_ID;
    msg.target_system_id = XLINK_SYSTEM_ID_BROADCAST;       // 广播地址
    msg.target_component_id = XLINK_COMPONENT_ID_BROADCAST;
    uint8_t *buffer = (uint8_t *)&msg;
    xlink_xiaoxi1_encode(xiaoxi1, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}

// 广播发送消息2（逻辑同上）
static inline uint8_t xlink_xiaoxi2_send_broadcast(uint8_t channel, xlink_xiaoxi2_t *xiaoxi2)
{
    if ((channel >= XLINK_CHANNEL_MAX) || xiaoxi2 == NULL)
    {
        return 0;
    }
    if (xlink_get_write_func(channel) == NULL)
    {
        return 0;
    }
    xlink_msg_t msg;
    msg.source_system_id = XLINK_SELF_SYSTEM_ID;
    msg.source_component_id = XLINK_SELF_COMPONENT_ID;
    msg.target_system_id = XLINK_SYSTEM_ID_BROADCAST;
    msg.target_component_id = XLINK_COMPONENT_ID_BROADCAST;
    uint8_t *buffer = (uint8_t *)&msg;
    xlink_xiaoxi2_encode(xiaoxi2, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}





