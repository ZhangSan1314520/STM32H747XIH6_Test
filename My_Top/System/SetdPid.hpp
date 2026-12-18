#pragma once
#include "dynamic_pid.hpp"

#define SEGPID_MAX_SEG  5   // 最多 5 段

// 分段 PID 配置（描述参数，不含状态）
typedef struct {
    float kp[SEGPID_MAX_SEG];              // 每段 kp
    float ki[SEGPID_MAX_SEG];              // 每段 ki
    float kd[SEGPID_MAX_SEG];              // 每段 kd
    float breakpoints[SEGPID_MAX_SEG + 1]; // N段 = N+1个边界
    float dt;
    float max, min, i_max;
    uint8_t segments;                      // 实际用几段
} SetdPid_Config;


extern DynamicPID dpid_loc_M1;
extern SetdPid_Config loc_cfg_M1;
void SetdPid_Setup(DynamicPID *dpid, const SetdPid_Config *cfg);