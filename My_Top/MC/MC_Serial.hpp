#pragma once

#include "serial.hpp"
#include "printf.h"
#include "CLI_Module.hpp"
#include "bsp.hpp"
#include "xlink_common.h"

// xlink 接收队列容量：最多缓存 N 帧（环形缓冲，回调写入，任务读取）
#define XLINK_FRAME_QUEUE_MAX 8

extern Serial sr_console;
extern Serial sr_logger;
extern Serial sr_rs422_1;
extern Serial sr_rs422_2;

// ── xlink 接收环形队列（回调写入，任务读取）──
// head=写指针(回调 ++)，tail=读指针(任务 ++)，head==tail 表示队列空
extern volatile uint8_t xlink_frame1_head;
extern volatile uint8_t xlink_frame1_tail;
extern xlink_msg_t xlink_frame1_queue[XLINK_FRAME_QUEUE_MAX];

extern volatile uint8_t xlink_frame2_head;
extern volatile uint8_t xlink_frame2_tail;
extern xlink_msg_t xlink_frame2_queue[XLINK_FRAME_QUEUE_MAX];

class MC_Serial
{
public:
    static void init(void);

private:
    MC_Serial() = delete;
};