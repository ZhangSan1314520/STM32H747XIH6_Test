#include "SetdPid.hpp"
#include "bsp.hpp"

DynamicPID dpid_loc_M1;
// [0-0.3] = 45ms  
// [0.3-1.0] = 45ms
// [1.0-5.0] = 30ms
// [5.0-15.0] = 45ms
//35时跑满330ms 20时550ms
SetdPid_Config loc_cfg_M1 = {
    .kp = {110, 110, 100, 20, 35},
    .ki = {0, 0, 0, 0, 0},
    .kd = {0, 0, 0, 0, 0},
    .breakpoints = {0, deg2rad(0.3f), deg2rad(1.0f), deg2rad(5.0f), deg2rad(15.0f)},
    .dt = 1.0f / FOC_POSITION_LOOP_FREQ_HZ,
    .max = 30, .min = -30, .i_max = 0.8,
    .segments = 4
};

void SetdPid_Setup(DynamicPID *dpid, const SetdPid_Config *cfg)
{
    dpid_step_config_t step = {};
    step.dt    = cfg->dt;
    step.max   = cfg->max;
    step.min   = cfg->min;
    step.i_max = cfg->i_max;
    step.param_num = cfg->segments;

    for (int i = 0; i < cfg->segments; i++) {
        step.param[i].min_error = cfg->breakpoints[i];
        step.param[i].max_error = cfg->breakpoints[i + 1];
        step.param[i].kp = cfg->kp[i];
        step.param[i].ki = cfg->ki[i];
        step.param[i].kd = cfg->kd[i];
    }

    // 兜底用最后一段的参数
    step.default_param.kp = cfg->kp[cfg->segments - 1];
    step.default_param.ki = cfg->ki[cfg->segments - 1];
    step.default_param.kd = cfg->kd[cfg->segments - 1];

    dpid->init(DPID_FuncType::STEP);
    dpid->config_step_func(&step, NULL, true);
}



