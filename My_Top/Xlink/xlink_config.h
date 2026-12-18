#pragma once

/*
 * xlink_config.h — xlink 协议配置
 *
 * 定义系统 ID、组件 ID，用于收发帧时标识本机身份。
 * 修改此文件来配置本设备在 xlink 网络中的地址。
 */

// ── 系统 ID（标识设备/整机）──
#define XLINK_SYSTEM_ID_NONE      0   // 无效系统（未分配）
#define XLINK_SYSTEM_ID_DEFAULT   1   // 默认系统
#define XLINK_SYSTEM_ID_BROADCAST 255 // 广播（发送给所有系统）

// ── 组件 ID（标识设备内部的功能模块）──
#define XLINK_COMPONENT_ID_NONE      0   // 无效组件
#define XLINK_COMPONENT_ID_DEFAULT   1   // 默认组件
#define XLINK_COMPONENT_ID_BROADCAST 255 // 广播（发送给所有组件）

// ── 本机身份配置 ──
// 收帧时判断目标是否为自己，发帧时填入源地址
#define XLINK_SELF_SYSTEM_ID XLINK_SYSTEM_ID_DEFAULT        // 本机系统 ID
#define XLINK_SELF_COMPONENT_ID XLINK_COMPONENT_ID_DEFAULT  // 本机组件 ID

// 编译检查：确保上面两个宏已定义
#ifndef XLINK_SELF_SYSTEM_ID
#error "Please define XLINK_SELF_SYSTEM_ID in xlink_config.h"
#endif
#ifndef XLINK_SELF_COMPONENT_ID
#error "Please define XLINK_SELF_COMPONENT_ID in xlink_config.h"
#endif


