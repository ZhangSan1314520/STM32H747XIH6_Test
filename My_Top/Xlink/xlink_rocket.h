#pragma once

/*
 * xlink_rocket.h — 火箭传感器消息协议定义与编解码
 *
 * 定义具体的消息类型（ID + 数据结构），并提供每种消息的：
 *   - decode: 从 xlink_msg_t 解析出消息结构体
 *   - encode: 从消息结构体打包成 xlink_msg_t（含 CRC 计算）
 *   - send:   通过注册的底层发送函数直接发出（点对点）
 *   - send_broadcast: 广播发送
 *
 * 当前消息列表：
 *   REQUEST_DATA — 请求传感器数据（指定传感器类型 + ID）
 *   IMU          — IMU 数据（加速度 + 角速度 + 磁力计，11 个字段）
 *   BARO         — 气压计数据（传感器 ID + 时间戳）
 *
 * 添加新消息的步骤：
 *   1. 在 XLINK_MSG_ID_TYPE 枚举里加一个 ID
 *   2. 定义消息的 packed 结构体
 *   3. 写 decode/encode/send/send_broadcast 函数（可仿照已有模板）
 */

#include "xlink_common.h"
#include "xlink_config.h"

// ══════════════════════════════════════════════════════════════
//  消息 ID 枚举（每种消息类型一个 ID）
// ══════════════════════════════════════════════════════════════
typedef enum
{
    XLINK_MSG_ID_REQUEST_DATA, // 请求传感器数据
    XLINK_MSG_ID_IMU,          // IMU数据
    XLINK_MSG_ID_BARO,         // 气压计数据
} XLINK_MSG_ID_TYPE;


// ── 传感器类型枚举 ──
// 用于 REQUEST_DATA 消息中指定要请求哪种传感器的数据
typedef enum
{
    XLINK_SENSOR_TYPE_NONE = 0,     // 无效类型
    XLINK_SENSOR_TYPE_IMU = 1,      // IMU（惯性测量单元）
    XLINK_SENSOR_TYPE_BARO = 2,     // 气压计
    XLINK_SENSOR_TYPE_GPS = 3,      // GPS
    XLINK_SENSOR_TYPE_LASER = 4,    // 激光测距
    XLINK_SENSOR_TYPE_AIRSPEED = 5, // 空速计
} XLINK_SENSOR_TYPE_TYPE;


// ══════════════════════════════════════════════════════════════
//  消息数据结构定义（packed，1 字节对齐，直接 memcpy 到 data[]）
// ══════════════════════════════════════════════════════════════

// 请求传感器数据（2 字节）
typedef __PACKED_STRUCT
{
    uint8_t sersor_type; // 传感器类型，见 XLINK_SENSOR_TYPE_TYPE 枚举
    uint8_t sensor_id;   // 传感器 ID（同一类型多个传感器时区分用）
}
xlink_request_data_t;   // 总大小 = 2 字节

// IMU 数据（45 字节）
// 包含 9 轴：三轴加速度 + 三轴角速度 + 三轴磁力计
typedef __PACKED_STRUCT
{
    uint8_t sensor_id;  // 传感器 ID
    uint64_t timestamp; // 时间戳，单位：us
    float acc_x;        // X 轴加速度，单位：m/s^2
    float acc_y;        // Y 轴加速度，单位：m/s^2
    float acc_z;        // Z 轴加速度，单位：m/s^2
    float gyro_x;       // X 轴角速度，单位：rad/s
    float gyro_y;       // Y 轴角速度，单位：rad/s
    float gyro_z;       // Z 轴角速度，单位：rad/s
    float mx;           // X 轴磁力计，单位：uT
    float my;           // Y 轴磁力计，单位：uT
    float mz;           // Z 轴磁力计，单位：uT
}
xlink_imu_t;            // 总大小 = 45 字节

// 气压计数据（9 字节）
typedef __PACKED_STRUCT
{
    uint8_t sensor_id;  // 传感器 ID
    uint64_t timestamp; // 时间戳，单位：us
}
xlink_baro_t;           // 总大小 = 9 字节


// ══════════════════════════════════════════════════════════════
//  解码函数：从 xlink_msg_t → 消息结构体
// ══════════════════════════════════════════════════════════════

// 解码请求传感器数据：校验 msg_id 和 data_len，然后 memcpy 到输出结构体
// （encode 的反操作：data[] 无名字节 → 有字段名的结构体）
static inline bool xlink_request_data_decode(xlink_msg_t *msg, xlink_request_data_t *request_data)
{
    if (msg == NULL)
    {
        return false;
    }
    // 校验消息 ID 和数据长度是否匹配
    if ((msg->msg_id != XLINK_MSG_ID_REQUEST_DATA) ||
        (msg->data_len != sizeof(xlink_request_data_t)))
    {
        return false;
    }
    // 拷贝载荷到输出结构体（传 NULL 时只校验不拷贝）
    if(request_data != NULL)
    {
        memcpy(request_data, msg->data, sizeof(xlink_request_data_t));
    }
    return true;
}

// 解码 IMU 数据（逻辑同上）
static inline bool xlink_imu_decode(xlink_msg_t *msg, xlink_imu_t *imu)
{
    if (msg == NULL)
    {
        return false;
    }
    if ((msg->msg_id != XLINK_MSG_ID_IMU) ||
        (msg->data_len != sizeof(xlink_imu_t)))
    {
        return false;
    }
    if(imu != NULL)
    {
        memcpy(imu, msg->data, sizeof(xlink_imu_t));
    }
    return true;
}

// 解码气压计数据（逻辑同上）
static inline bool xlink_baro_decode(xlink_msg_t *msg, xlink_baro_t *baro)
{
    if (msg == NULL)
    {
        return false;
    }
    if ((msg->msg_id != XLINK_MSG_ID_BARO) ||
        (msg->data_len != sizeof(xlink_baro_t)))
    {
        return false;
    }
    if(baro != NULL)
    {
        memcpy(baro, msg->data, sizeof(xlink_baro_t));
    }
    return true;
}


// ══════════════════════════════════════════════════════════════
//  编码函数：从消息结构体 → xlink_msg_t（含 CRC 计算）
// ══════════════════════════════════════════════════════════════

// 编码请求传感器数据：填帧头、消息 ID、长度，拷贝数据，计算 CRC
static inline bool xlink_request_data_encode(xlink_request_data_t *request_data, xlink_msg_t *msg)
{
    if (msg == NULL || request_data == NULL)
    {
        return false;
    }
    msg->head = XLINK_MSG_HEAD;                                  // 帧头 0xFC
    msg->msg_id = XLINK_MSG_ID_REQUEST_DATA;                     // 消息 ID
    msg->data_len = sizeof(xlink_request_data_t);                // 数据长度
    memcpy(msg->data, request_data, msg->data_len);              // 拷贝载荷
    // 计算 CRC：对 head 之后到 data 末尾的字节做 XOR
    msg->crc = _xlink_crc_calc((uint8_t *)msg + sizeof(msg->head), msg->data_len + offsetof(xlink_msg_t, data) - sizeof(msg->head), 0x00);
    // 将 CRC 抄到 data[data_len]（载荷后第一个空位）：CRC 在结构体里位于
    // 偏移 87，线上要求紧跟载荷；抄过来后内存前 data_len+8 字节可直接当帧发
    msg->data[msg->data_len] = msg->crc;
    return true;
}

// 编码 IMU 数据（逻辑同上）
static inline bool xlink_imu_encode(xlink_imu_t *imu, xlink_msg_t *msg)
{
    if (msg == NULL || imu == NULL)
    {
        return false;
    }
    msg->head = XLINK_MSG_HEAD;
    msg->msg_id = XLINK_MSG_ID_IMU;
    msg->data_len = sizeof(xlink_imu_t);
    memcpy(msg->data, imu, msg->data_len);
    msg->crc = _xlink_crc_calc((uint8_t *)msg + sizeof(msg->head), msg->data_len + offsetof(xlink_msg_t, data) - sizeof(msg->head), 0x00);
    msg->data[msg->data_len] = msg->crc;
    return true;
}

// 编码气压计数据（逻辑同上）
static inline bool xlink_baro_encode(xlink_baro_t *baro, xlink_msg_t *msg)
{
    if (msg == NULL || baro == NULL)
    {
        return false;
    }
    msg->head = XLINK_MSG_HEAD;
    msg->msg_id = XLINK_MSG_ID_BARO;
    msg->data_len = sizeof(xlink_baro_t);
    memcpy(msg->data, baro, msg->data_len);
    msg->crc = _xlink_crc_calc((uint8_t *)msg + sizeof(msg->head), msg->data_len + offsetof(xlink_msg_t, data) - sizeof(msg->head), 0x00);
    msg->data[msg->data_len] = msg->crc;
    return true;
}


// ══════════════════════════════════════════════════════════════
//  发送函数：编码 + 通过底层写函数发出
// ══════════════════════════════════════════════════════════════

// 点对点发送请求传感器数据
// 流程：检查 → 填地址 → encode → 算帧长放 CRC → 回调注册的发送函数
// 返回底层实际发送的字节数，0 = 失败（通道非法/空指针/未注册发送函数）
static inline uint8_t xlink_request_data_send(uint8_t channel, uint8_t target_system_id, uint8_t target_component_id, xlink_request_data_t *request_data)
{
    if ((channel >= XLINK_CHANNEL_MAX) || request_data == NULL)
    {
        return 0;
    }
    if (xlink_get_write_func(channel) == NULL)   // 未注册发送函数
    {
        return 0;
    }
    xlink_msg_t msg;
    msg.source_system_id = XLINK_SELF_SYSTEM_ID;          // 填本机源地址
    msg.source_component_id = XLINK_SELF_COMPONENT_ID;
    msg.target_system_id = target_system_id;              // 填目标地址
    msg.target_component_id = target_component_id;
    uint8_t *buffer = (uint8_t *)&msg;                  // 结构体降为字节指针（换视角不拷贝），好喂串口
    xlink_request_data_encode(request_data, &msg);      // 编码（含 CRC）
    uint8_t size = xlink_get_msg_length(&msg);          // 计算帧长 = data_len+8
    buffer[size - 1] = msg.crc;                         // CRC 放到帧尾（同 encode 的 data[data_len]，双保险）

    return xlink_get_write_func(channel)(buffer, size); // 调用底层发送
}

// 点对点发送 IMU 数据（逻辑同上）
static inline uint8_t xlink_imu_send(uint8_t channel, uint8_t target_system_id, uint8_t target_component_id, xlink_imu_t *imu)
{
    if ((channel >= XLINK_CHANNEL_MAX) || imu == NULL)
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
    xlink_imu_encode(imu, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}

// 点对点发送气压计数据（逻辑同上）
static inline uint8_t xlink_baro_send(uint8_t channel, uint8_t target_system_id, uint8_t target_component_id, xlink_baro_t *baro)
{
    if ((channel >= XLINK_CHANNEL_MAX) || baro == NULL)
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
    xlink_baro_encode(baro, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}


// ══════════════════════════════════════════════════════════════
//  广播发送函数：目标地址 = 255/255，所有设备都收
// ══════════════════════════════════════════════════════════════

// 广播发送请求传感器数据
static inline uint8_t xlink_request_data_send_broadcast(uint8_t channel, xlink_request_data_t *request_data)
{
    if ((channel >= XLINK_CHANNEL_MAX) || request_data == NULL)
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
    xlink_request_data_encode(request_data, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}

// 广播发送 IMU 数据（逻辑同上）
static inline uint8_t xlink_imu_send_broadcast(uint8_t channel, xlink_imu_t *imu)
{
    if ((channel >= XLINK_CHANNEL_MAX) || imu == NULL)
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
    xlink_imu_encode(imu, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}

// 广播发送气压计数据（逻辑同上）
static inline uint8_t xlink_baro_send_broadcast(uint8_t channel, xlink_baro_t *baro)
{
    if ((channel >= XLINK_CHANNEL_MAX) || baro == NULL)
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
    xlink_baro_encode(baro, &msg);
    uint8_t size = xlink_get_msg_length(&msg);
    buffer[size - 1] = msg.crc;

    return xlink_get_write_func(channel)(buffer, size);
}
