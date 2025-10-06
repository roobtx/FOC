/**
 ******************************************************************************
 * @file    foc_math.h
 * @author  AT32F403 FOC Project (基于VESC开源固件)
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   FOC数学运算库
 ******************************************************************************
 * @note    本文件的算法主要参考VESC6.0开源固件
 *          Repository: https://github.com/vedderb/bldc
 ******************************************************************************
 */

#ifndef __FOC_MATH_H
#define __FOC_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/* ==================== 观测器类型 ==================== */
typedef enum {
    FOC_OBSERVER_ORTEGA_ORIGINAL = 0,       // Ortega原始观测器
    FOC_OBSERVER_MXLEMMING,                 // MXLemming观测器
    FOC_OBSERVER_ORTEGA_LAMBDA_COMP,        // Ortega + 磁链补偿
    FOC_OBSERVER_MXLEMMING_LAMBDA_COMP,     // MXLemming + 磁链补偿
    FOC_OBSERVER_MXV,                       // MXV观测器
    FOC_OBSERVER_MXV_LAMBDA_COMP,           // MXV + 磁链补偿
    FOC_OBSERVER_MXV_LAMBDA_COMP_LIN        // MXV + 线性磁链补偿
} foc_observer_type_t;

/* ==================== 观测器状态 ==================== */
typedef struct {
    float x1;                   // α轴磁链
    float x2;                   // β轴磁链
    float lambda_est;           // 估计磁链
    float i_alpha_last;         // 上次α轴电流
    float i_beta_last;          // 上次β轴电流
} observer_state_t;

/* ==================== 电机配置 ==================== */
typedef struct {
    float motor_r;              // 电阻 (Ω)
    float motor_l;              // 电感 (H)
    float motor_flux_linkage;   // 磁链 (Wb)
    float motor_ld_lq_diff;     // Ld-Lq差值 (H)

    // 观测器配置
    foc_observer_type_t observer_type;
    float observer_gain;        // 观测器增益
    float observer_gain_slow;   // 低速增益系数
    float observer_offset;      // 相位补偿

    // PLL配置
    float pll_kp;               // PLL比例增益
    float pll_ki;               // PLL积分增益

    // 其他参数
    int pole_pairs;             // 极对数
    float max_current;          // 最大电流
} motor_config_t;

/* ==================== 电机状态 ==================== */
typedef struct {
    float phase;                // 电角度 (rad)
    float speed;                // 电角速度 (rad/s)
    float rpm;                  // 机械转速 (RPM)

    // 电流
    float i_alpha;              // α轴电流
    float i_beta;               // β轴电流
    float id;                   // d轴电流
    float iq;                   // q轴电流
    float i_abs;                // 电流幅值

    // 电压
    float v_alpha;              // α轴电压
    float v_beta;               // β轴电压
    float vd;                   // d轴电压
    float vq;                   // q轴电压

    // 占空比
    float duty;                 // 当前占空比
    float vbus;                 // 母线电压
} motor_state_t;

/* ==================== Clarke变换 ==================== */
/**
 * @brief  Clarke变换 (abc → αβ)
 * @param  ia: A相电流
 * @param  ib: B相电流
 * @param  ic: C相电流 (可选，如果传NULL则使用ia+ib+ic=0)
 * @param  alpha: α轴电流输出
 * @param  beta: β轴电流输出
 * @retval None
 */
void foc_clarke(float ia, float ib, float ic, float *alpha, float *beta);

/* ==================== Park变换 ==================== */
/**
 * @brief  Park变换 (αβ → dq)
 * @param  alpha: α轴
 * @param  beta: β轴
 * @param  theta: 电角度 (rad)
 * @param  d: d轴输出
 * @param  q: q轴输出
 * @retval None
 */
void foc_park(float alpha, float beta, float theta, float *d, float *q);

/**
 * @brief  反Park变换 (dq → αβ)
 * @param  d: d轴
 * @param  q: q轴
 * @param  theta: 电角度 (rad)
 * @param  alpha: α轴输出
 * @param  beta: β轴输出
 * @retval None
 */
void foc_inv_park(float d, float q, float theta, float *alpha, float *beta);

/* ==================== SVPWM ==================== */
/**
 * @brief  空间矢量PWM调制
 * @param  alpha: α轴电压
 * @param  beta: β轴电压
 * @param  max_mod: 最大调制深度 (0-1)
 * @param  pwm_top: PWM计数器顶值
 * @param  ta: A相PWM占空比输出
 * @param  tb: B相PWM占空比输出
 * @param  tc: C相PWM占空比输出
 * @param  sector: 扇区输出 (1-6)
 * @retval None
 */
void foc_svm(float alpha, float beta, float max_mod, uint32_t pwm_top,
             uint32_t *ta, uint32_t *tb, uint32_t *tc, uint32_t *sector);

/* ==================== 观测器 ==================== */
/**
 * @brief  观测器更新
 * @param  v_alpha: α轴电压
 * @param  v_beta: β轴电压
 * @param  i_alpha: α轴电流
 * @param  i_beta: β轴电流
 * @param  dt: 时间步长 (s)
 * @param  state: 观测器状态
 * @param  phase: 相位输出 (rad), 如果为NULL则不输出
 * @param  config: 电机配置
 * @param  gamma_now: 当前观测器增益
 * @retval None
 */
void foc_observer_update(float v_alpha, float v_beta,
                         float i_alpha, float i_beta,
                         float dt, observer_state_t *state,
                         float *phase, const motor_config_t *config,
                         float gamma_now);

/* ==================== PLL速度估算 ==================== */
/**
 * @brief  PLL锁相环
 * @param  phase: 观测相位 (rad)
 * @param  dt: 时间步长 (s)
 * @param  phase_var: PLL相位变量
 * @param  speed_var: PLL速度变量 (rad/s)
 * @param  config: 电机配置
 * @retval None
 */
void foc_pll_run(float phase, float dt, float *phase_var,
                 float *speed_var, const motor_config_t *config);

/* ==================== PID控制器 ==================== */
/**
 * @brief  PI控制器运行
 * @param  controller: PID控制器结构
 * @param  setpoint: 设定值
 * @param  measurement: 测量值
 * @param  dt: 时间步长
 * @retval 控制输出
 */
float foc_pid_run(pid_controller_t *controller, float setpoint, float measurement, float dt);

/**
 * @brief  重置PID控制器
 * @param  controller: PID控制器结构
 * @retval None
 */
void foc_pid_reset(pid_controller_t *controller);

/* ==================== 速度控制 ==================== */
/**
 * @brief  速度环PID控制
 * @param  controller: 速度环PID
 * @param  rpm_set: 目标转速 (RPM)
 * @param  rpm_now: 当前转速 (RPM)
 * @param  dt: 时间步长
 * @param  max_current: 最大电流限制
 * @retval 电流设定值 (A)
 */
float foc_speed_control(pid_controller_t *controller,
                        float rpm_set, float rpm_now,
                        float dt, float max_current);

/* ==================== 位置控制 ==================== */
/**
 * @brief  位置环PID控制
 * @param  controller: 位置环PID
 * @param  angle_set: 目标角度 (rad)
 * @param  angle_now: 当前角度 (rad)
 * @param  dt: 时间步长
 * @param  max_current: 最大电流限制
 * @retval 电流设定值 (A)
 */
float foc_position_control(pid_controller_t *controller,
                           float angle_set, float angle_now,
                           float dt, float max_current);

/* ==================== 快速三角函数 ==================== */
/**
 * @brief  快速sin/cos计算（查表法）
 * @param  angle: 角度 (rad)
 * @param  sin_val: sin值输出
 * @param  cos_val: cos值输出
 * @retval None
 */
void utils_fast_sincos(float angle, float *sin_val, float *cos_val);

/**
 * @brief  快速atan2计算
 * @param  y: y值
 * @param  x: x值
 * @retval 角度 (rad)
 */
float utils_fast_atan2(float y, float x);

/**
 * @brief  角度归一化到[0, 2π]
 * @param  angle: 角度指针
 * @retval None
 */
void utils_norm_angle(float *angle);

/**
 * @brief  角度归一化到[-π, π]
 * @param  angle: 角度指针
 * @retval None
 */
void utils_norm_angle_rad(float *angle);

/**
 * @brief  计算两个角度的差值（考虑环绕）
 * @param  a: 角度1 (rad)
 * @param  b: 角度2 (rad)
 * @retval 角度差 (rad), 范围[-π, π]
 */
float utils_angle_difference(float a, float b);

/* ==================== 矢量运算 ==================== */
/**
 * @brief  计算矢量模长
 * @param  x: x分量
 * @param  y: y分量
 * @retval 模长
 */
float utils_vector_norm(float x, float y);

/**
 * @brief  矢量归一化
 * @param  x: x分量指针
 * @param  y: y分量指针
 * @retval 原模长
 */
float utils_vector_normalize(float *x, float *y);

/* ==================== 弱磁控制 ==================== */
/**
 * @brief  弱磁控制计算
 * @param  duty: 当前占空比
 * @param  vbus: 母线电压
 * @param  rpm: 当前转速
 * @param  config: 电机配置
 * @param  dt: 时间步长
 * @param  fw_current: 当前弱磁电流（输入输出）
 * @retval None
 */
void foc_field_weakening(float duty, float vbus, float rpm,
                         const motor_config_t *config, float dt,
                         float *fw_current);

/* ==================== 开环控制 ==================== */
/**
 * @brief  开环角度生成
 * @param  rpm: 目标转速 (RPM)
 * @param  dt: 时间步长
 * @param  angle: 当前角度（输入输出）
 * @param  pole_pairs: 极对数
 * @retval None
 */
void foc_openloop_angle(float rpm, float dt, float *angle, int pole_pairs);

/* ==================== 初始化函数 ==================== */
/**
 * @brief  初始化FOC数学库（查表等）
 * @param  None
 * @retval None
 */
void foc_math_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __FOC_MATH_H */
