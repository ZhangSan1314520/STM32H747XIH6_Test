#pragma once

#include "ex_math.hpp"

#include "pid.hpp"

// ── 各模式最大参数组数 ──
#define DPID_STEP_MAX_NUM 5   // STEP 分段 PID 最多 5 段
#define DPID_SLOPE_MAX_NUM 3  // SLOPE 斜坡模式最多 3 组
#define DPID_POLY_MAX_NUM 5   // POLY 多项式最多 5 阶

// PID 参数更新模式
enum class DPID_FuncType : uint8_t
{
    COMMON, // 普通 PID（固定 kp/ki/kd）
    POLY,   // 多项式拟合 kp/ki/kd = f(error)
    STEP,   // 分段 PID（按区间切换 kp/ki/kd）
    SLOPE   // 斜坡函数渐变（未实现）
};

// PID 运行时参数（每周期由 _update_params 填入）
typedef struct
{
    float kp;
    float ki;
    float kd;
    float dt;     // 控制周期 (s)
    float max;    // 输出上限
    float min;    // 输出下限
    float i_max;  // 积分限幅
    float kff;    // 前馈系数
} dpid_param_t;

// PID 运行状态（每次 update 更新）
typedef struct
{
    float prev_error; // 上次误差（微分用）
    float error;      // 当前误差
    float nudge;      // 外部微调量
    float output;     // 最终输出
    float P;          // 比例项
    float I;          // 积分项
    float D;          // 微分项
    float FF;         // 前馈项
} dpid_info_t;

// ── COMMON 模式：固定参数 ──
typedef struct
{
    float kp;
    float ki;
    float kd;
} dpid_common_param_t;

typedef struct
{
    dpid_common_param_t param;
    float dt;
    float max;
    float min;
    float i_max;
} dpid_common_config_t;

// ── STEP 模式：分段参数 ──
typedef struct
{
    float min_error; // 区间下限
    float max_error; // 区间上限
    float kp;
    float ki;
    float kd;
} dpid_step_param_t;

typedef struct
{
    dpid_step_param_t default_param;  // 所有区间都不匹配时的兜底参数
    dpid_step_param_t param[DPID_STEP_MAX_NUM]; // 分段参数表
    int param_num = DPID_STEP_MAX_NUM; // 实际分段数
    float dt;
    float min;
    float max;
    float i_max;
} dpid_step_config_t;

// ── SLOPE 模式（预留，未实现）──
typedef struct
{

} dpid_slope_config_t;

// ── POLY 模式：多项式系数 ──
typedef struct
{
    float coef[DPID_POLY_MAX_NUM]; // 多项式系数（低阶到高阶）
    uint8_t num = DPID_POLY_MAX_NUM;
} dpid_poly_coef_t;

typedef struct
{
    dpid_poly_coef_t coef_kp; // kp = f(error) 的多项式系数
    dpid_poly_coef_t coef_ki; // ki = f(error) 的多项式系数
    dpid_poly_coef_t coef_kd; // kd = f(error) 的多项式系数
    float dt;
    float min;
    float max;
    float i_max;
} dpid_poly_config_t;

// ── DynamicPID 类 ──
// 支持 4 种模式的动态 PID 控制器，每周期调用 update() 获取输出
class DynamicPID
{
    friend class MC_Param;

public:
    void init(DPID_FuncType type); // 初始化并选定模式（会 reset）

    bool config_common_func(const dpid_common_config_t *cfg); // 配置 COMMON 模式
    bool config_step_func(const dpid_step_config_t *cfg, float *determinant = NULL, bool absolute = true); // 配置 STEP 模式
    bool config_slope_func(const dpid_slope_config_t *cfg);   // 配置 SLOPE 模式（预留）
    bool config_poly_func(const dpid_poly_config_t *cfg);     // 配置 POLY 模式

    void change_func_type(DPID_FuncType type); // 运行时切换模式（会 reset）

    float update(float error, float nudge = 0.0f); // 主入口：误差 → 输出
    void reset(void); // 清零运行状态

    // POLY 模式：单独设置 P/I/D 的多项式系数
    bool config_ploy_coef_p(float *_ploy_coef_p, uint8_t _ploy_n);
    bool config_ploy_coef_i(float *_ploy_coef_i, uint8_t _ploy_n);
    bool config_ploy_coef_d(float *_ploy_coef_d, uint8_t _ploy_n);

    // 读当前生效的参数
    float get_kp(void) { return _param.kp; }
    float get_ki(void) { return _param.ki; }
    float get_kd(void) { return _param.kd; }
    float get_dt(void) { return _param.dt; }
    float get_max(void) { return _param.max; }
    float get_min(void) { return _param.min; }
    float get_i_max(void) { return _param.i_max; }

    // 读运行状态
    float get_P(void) { return _info.P; }
    float get_I(void) { return _info.I; }
    float get_D(void) { return _info.D; }
    float get_error(void) { return _info.error; }
    float get_nudge(void) { return _info.nudge; }
    float get_output(void) { return _info.output; }

    // 读内部结构体引用（调试/参数管理用）
    dpid_param_t &get_pid_param(void) { return _param; }
    dpid_info_t &get_pid_info(void) { return _info; }

    dpid_common_config_t &get_common_cfg(void) { return _common_cfg; }
    dpid_step_config_t &get_step_cfg(void) { return _step_cfg; }
    dpid_slope_config_t &get_slope_cfg(void) { return _slope_cfg; }
    dpid_poly_config_t &get_poly_cfg(void) { return _poly_cfg; }

private:
    DPID_FuncType _func_type = DPID_FuncType::COMMON;
    float *_determinant = NULL; // STEP 模式判定量指针（NULL=用 error）
    bool _absolute = true;      // STEP 模式是否取绝对值匹配区间

    /* 各模式配置 */
    dpid_common_config_t _common_cfg;
    dpid_step_config_t _step_cfg;
    dpid_slope_config_t _slope_cfg;
    dpid_poly_config_t _poly_cfg;

    /* 运行时参数与状态 */
    dpid_param_t _param;
    dpid_info_t _info;

    // 按当前模式更新 _param（每次 update 前调用）
    void _update_params(void);
    void _update_params_by_common_func(void);
    void _update_params_by_step_func(void);   // 核心：按区间查表切换 kp/ki/kd
    void _update_params_by_slope_func(void);
    void _update_params_by_poly_func(void);

    void _update_I(void); // 积分更新（带防饱和加速 + 限幅）
    void _reset_I(void);
};