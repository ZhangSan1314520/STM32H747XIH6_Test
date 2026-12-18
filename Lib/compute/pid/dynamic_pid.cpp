#include "dynamic_pid.hpp"

#include <string.h>

// 初始化：选定模式并复位
void DynamicPID::init(DPID_FuncType type)
{
    _func_type = type;
    reset();
}

// 配置 COMMON 模式参数
bool DynamicPID::config_common_func(const dpid_common_config_t *cfg)
{
    if (cfg == NULL)
        return false;
    _common_cfg = *cfg;
    return true;
}

// 配置 STEP 分段 PID
//   determinant: 判定量指针，NULL=用 error，非 NULL=用指定变量（如速度）
//   absolute:    true=取绝对值匹配区间（正负误差共用一组增益）
bool DynamicPID::config_step_func(const dpid_step_config_t *cfg, float *determinant, bool absolute)
{
    if (cfg == NULL)
        return false;
    _step_cfg = *cfg;
    _determinant = determinant;
    _absolute = absolute;
    return true;
}

// 配置 SLOPE 模式（预留，未实现）
bool DynamicPID::config_slope_func(const dpid_slope_config_t *cfg)
{
    if (cfg == NULL)
        return false;
    _slope_cfg = *cfg;
    return true;
}

// 配置 POLY 模式参数
bool DynamicPID::config_poly_func(const dpid_poly_config_t *cfg)
{
    if (cfg == NULL)
        return false;
    _poly_cfg = *cfg;
    return true;
}

// 运行时切换模式（会清零状态）
void DynamicPID::change_func_type(DPID_FuncType type)
{
    _func_type = type;
    reset();
}

// 主入口：给定误差，计算 PID 输出
float DynamicPID::update(float error, float nudge)
{
    _info.error = error;
    _info.nudge = nudge;

    // 按当前模式刷新 kp/ki/kd 到 _param
    _update_params();

    // P 项
    _info.P = _param.kp * error;

    // I 项（带防饱和加速 + 限幅）
    _update_I();

    // D 项（差分微分）
    float derivative = (error - _info.prev_error) / _param.dt;
    _info.D = _param.kd * derivative;

    // 前馈项
    _info.FF = _param.kff * (derivative + error);

    // 输出 = P + I - D + nudge
    _info.output = _info.P + _info.I - _info.D + nudge;

    // 输出限幅
    if (_info.output > _param.max)
        _info.output = _param.max;
    else if (_info.output < _param.min)
        _info.output = _param.min;

    // 保存误差供下次微分
    _info.prev_error = error;

    return _info.output;
}

// 复位：清零所有运行状态
void DynamicPID::reset(void)
{
    memset(&_info, 0, sizeof(_info));
}

// 积分更新
//   积分与误差反号时加速积分（×1.4），同号正常积分
//   最后限幅到 ±i_max 防积分饱和
void DynamicPID::_update_I(void)
{
    if ((_info.I > 0.0f && _info.error < 0.0f) ||
        (_info.error > 0.0f && _info.I < 0.0f))
    {
        _info.I += _param.ki * _info.error * _param.dt * 1.4f;
    }
    else
    {
        _info.I += _param.ki * _info.error * _param.dt;
    }
    _info.I = constraint_value(_info.I, -_param.i_max, _param.i_max);
}

// 仅清零积分项
void DynamicPID::_reset_I(void)
{
    _info.I = 0.0f;
}

// 根据模式分发参数更新
void DynamicPID::_update_params(void)
{
    switch (_func_type)
    {
    case DPID_FuncType::COMMON:
        _update_params_by_common_func();
        break;
    case DPID_FuncType::STEP:
        _update_params_by_step_func();
        break;
    case DPID_FuncType::SLOPE:
        _update_params_by_slope_func();
        break;
    case DPID_FuncType::POLY:
        _update_params_by_poly_func();
        break;
    default:
        break;
    }
}

// COMMON：直接复制固定参数
void DynamicPID::_update_params_by_common_func(void)
{
    _param.kp = _common_cfg.param.kp;
    _param.ki = _common_cfg.param.ki;
    _param.kd = _common_cfg.param.kd;
}

// STEP：按判定量落在哪个区间，查表切换 kp/ki/kd
void DynamicPID::_update_params_by_step_func(void)
{
    float deter_val;

    // 刷新公共参数（dt/限幅等）
    _param.dt = _step_cfg.dt;
    _param.max = _step_cfg.max;
    _param.min = _step_cfg.min;
    _param.i_max = _step_cfg.i_max;

    // 确定判定量：determinant 为空则用 error
    deter_val = (_determinant == NULL) ? (_info.error) : (*_determinant);

    // absolute=true 时取绝对值（正负误差共用一组增益）
    if (_absolute)
    {
        deter_val = (deter_val >= 0.0f) ? (deter_val) : (-deter_val);
    }

    // 遍历分段表，找到匹配区间
    for (int i = 0; i < _step_cfg.param_num; i++)
    {
        if ((deter_val >= _step_cfg.param[i].min_error) &&
            (deter_val < _step_cfg.param[i].max_error))
        {
            _param.kp = _step_cfg.param[i].kp;
            _param.ki = _step_cfg.param[i].ki;
            _param.kd = _step_cfg.param[i].kd;
            return;
        }
    }

    // 所有区间都不匹配 → 用兜底参数
    _param.kp = _step_cfg.default_param.kp;
    _param.ki = _step_cfg.default_param.ki;
    _param.kd = _step_cfg.default_param.kd;
}

// SLOPE：斜坡函数渐变（未实现）
void DynamicPID::_update_params_by_slope_func(void)
{
}

// POLY：kp/ki/kd 各自用 error 的多项式计算
void DynamicPID::_update_params_by_poly_func(void)
{
    _param.kp = polynomial(_info.error, _poly_cfg.coef_kp.coef, _poly_cfg.coef_kp.num);
    _param.ki = polynomial(_info.error, _poly_cfg.coef_ki.coef, _poly_cfg.coef_ki.num);
    _param.kd = polynomial(_info.error, _poly_cfg.coef_kd.coef, _poly_cfg.coef_kd.num);
}
