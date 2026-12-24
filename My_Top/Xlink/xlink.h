#pragma once

/*
 * xlink.h — xlink 通信协议顶层入口
 *
 * xlink 是一个轻量级串口通信协议（类似简化版 MAVLink），
 * 支持 4 通道、自定义消息、CRC 校验、逐字节状态机解析。
 *
 * 帧格式：
 * ┌──────┬────────┬────────┬────────┬────────┬────────┬─────────┬──────────┬─────┐
 * │ HEAD │ SRC_ID │ SRC_CP │ TGT_ID │ TGT_CP │ MSG_ID │ DATA_LEN│  DATA    │ CRC │
 * │ 0xFC │  1B    │  1B    │  1B    │  1B    │  1B    │   1B    │ 0~80B   │ 1B  │
 * └──────┴────────┴────────┴────────┴────────┴────────┴─────────┴──────────┴─────┘
 *
 * 文件结构：
 *   xlink.h           ← 本文件，顶层入口
 *   xlink_define.h    → 数据结构定义（xlink_msg_t、枚举等）
 *   xlink_config.h    → 系统/组件 ID 配置
 *   xlink_common.h    → 核心解析、CRC、缓冲区管理（头文件实现）
 *   xlink_common.c    → 全局变量定义
 *   xlink_rocket.h    → 火箭传感器消息定义 + 编解码 + 发送
 */

#include "xlink_rocket.h"
