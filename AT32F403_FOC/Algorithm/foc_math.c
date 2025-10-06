/**
 ******************************************************************************
 * @file    foc_math.c
 * @author  AT32F403 FOC Project (基于VESC开源固件)
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   FOC数学运算库实现
 ******************************************************************************
 * @note    本文件的算法主要参考VESC6.0开源固件
 *          Repository: https://github.com/vedderb/bldc
 ******************************************************************************
 */

#include "foc_math.h"
#include <math.h>
#include <string.h>

/* ==================== 私有定义 ==================== */
// Sin/Cos查表精度
#define SINCOS_TABLE_SIZE   1024
#define SINCOS_ANGLE_SCALE  ((float)SINCOS_TABLE_SIZE / (2.0f * M_PI))

// SVPWM常数
#define SQRT3_BY_2          0.8660254037844386f    // √3/2
#define ONE_BY_SQRT3        0.5773502691896258f    // 1/√3

/* ==================== 私有变量 ==================== */
// Sin/Cos查表
static float sin_table[SINCOS_TABLE_SIZE];
static float cos_table[SINCOS_TABLE_SIZE];
static bool table_initialized = false;

/* ==================== 私有函数 ==================== */
static void init_sincos_table(void);
static float fast_sqrtf(float x);

/* ==================== 初始化函数 ==================== */

/**
 * @brief  初始化FOC数学库（查表等）
 * @param  None
 * @retval None
 */
void foc_math_init(void)
{
    if (!table_initialized) {
        init_sincos_table();
        table_initialized = true;
    }
}

/**
 * @brief  初始化Sin/Cos查表
 * @param  None
 * @retval None
 */
static void init_sincos_table(void)
{
    for (int i = 0; i < SINCOS_TABLE_SIZE; i++) {
        float angle = 2.0f * M_PI * i / SINCOS_TABLE_SIZE;
        sin_table[i] = sinf(angle);
        cos_table[i] = cosf(angle);
    }
}

/* ==================== Clarke变换 ==================== */

/**
 * @brief  Clarke变换 (abc → αβ)
 * @note   使用幅值不变变换
 *         α = (2/3) * (ia - 0.5*ib - 0.5*ic)
 *         β = (2/3) * (√3/2)*(ib - ic)
 *
 *         简化版（ia + ib + ic = 0）:
 *         α = ia
 *         β = (1/√3) * (ia + 2*ib)
 */
void foc_clarke(float ia, float ib, float ic, float *alpha, float *beta)
{
    // 使用简化公式（假设ia + ib + ic = 0）
    *alpha = ia;
    *beta = ONE_BY_SQRT3 * (ia + 2.0f * ib);
}

/* ==================== Park变换 ==================== */

/**
 * @brief  Park变换 (αβ → dq)
 * @note   d =  α*cos(θ) + β*sin(θ)
 *         q = -α*sin(θ) + β*cos(θ)
 */
void foc_park(float alpha, float beta, float theta, float *d, float *q)
{
    float sin_val, cos_val;
    utils_fast_sincos(theta, &sin_val, &cos_val);

    *d =  alpha * cos_val + beta * sin_val;
    *q = -alpha * sin_val + beta * cos_val;
}

/**
 * @brief  反Park变换 (dq → αβ)
 * @note   α = d*cos(θ) - q*sin(θ)
 *         β = d*sin(θ) + q*cos(θ)
 */
void foc_inv_park(float d, float q, float theta, float *alpha, float *beta)
{
    float sin_val, cos_val;
    utils_fast_sincos(theta, &sin_val, &cos_val);

    *alpha = d * cos_val - q * sin_val;
    *beta  = d * sin_val + q * cos_val;
}

/* ==================== SVPWM ==================== */

/**
 * @brief  空间矢量PWM调制
 * @note   基于VESC的SVPWM实现，支持过调制
 */
void foc_svm(float alpha, float beta, float max_mod, uint32_t pwm_top,
             uint32_t *ta, uint32_t *tb, uint32_t *tc, uint32_t *sector)
{
    // 限制调制深度
    float max_v = max_mod * (float)pwm_top * SQRT3_BY_2;

    // 计算矢量幅值
    float mod = fast_sqrtf(alpha * alpha + beta * beta);

    // 限幅（过调制处理）
    if (mod > max_v) {
        float scale = max_v / mod;
        alpha *= scale;
        beta *= scale;
    }

    // 确定扇区（1-6）
    uint32_t sextant;
    if (beta >= 0.0f) {
        if (alpha >= 0.0f) {
            // 120°到180°之间
            if (ONE_BY_SQRT3 * beta > alpha) {
                sextant = 2;  // Sector 2
            } else {
                sextant = 1;  // Sector 1
            }
        } else {
            // 60°到120°之间
            if (-ONE_BY_SQRT3 * beta > alpha) {
                sextant = 3;  // Sector 3
            } else {
                sextant = 2;  // Sector 2
            }
        }
    } else {
        if (alpha >= 0.0f) {
            // -60°到0°之间
            if (-ONE_BY_SQRT3 * beta > alpha) {
                sextant = 5;  // Sector 5
            } else {
                sextant = 6;  // Sector 6
            }
        } else {
            // -120°到-60°之间
            if (ONE_BY_SQRT3 * beta > alpha) {
                sextant = 4;  // Sector 4
            } else {
                sextant = 5;  // Sector 5
            }
        }
    }

    // 计算调制时间
    float t1, t2;
    switch (sextant) {
        case 1:
            t1 = alpha - ONE_BY_SQRT3 * beta;
            t2 = 2.0f * ONE_BY_SQRT3 * beta;
            break;
        case 2:
            t1 = alpha + ONE_BY_SQRT3 * beta;
            t2 = -alpha + ONE_BY_SQRT3 * beta;
            break;
        case 3:
            t1 = 2.0f * ONE_BY_SQRT3 * beta;
            t2 = -alpha - ONE_BY_SQRT3 * beta;
            break;
        case 4:
            t1 = -alpha + ONE_BY_SQRT3 * beta;
            t2 = -2.0f * ONE_BY_SQRT3 * beta;
            break;
        case 5:
            t1 = -alpha - ONE_BY_SQRT3 * beta;
            t2 = alpha - ONE_BY_SQRT3 * beta;
            break;
        case 6:
            t1 = -2.0f * ONE_BY_SQRT3 * beta;
            t2 = alpha + ONE_BY_SQRT3 * beta;
            break;
        default:
            t1 = 0.0f;
            t2 = 0.0f;
            break;
    }

    // 归一化到PWM周期
    float pwm_period = (float)pwm_top;
    float t0 = pwm_period - t1 - t2;  // 零矢量时间

    // 对称调制
    t0 *= 0.5f;

    // 计算三相PWM占空比
    uint32_t tA, tB, tC;
    switch (sextant) {
        case 1:
            tA = (uint32_t)(t0 + t1 + t2);
            tB = (uint32_t)(t0 + t2);
            tC = (uint32_t)t0;
            break;
        case 2:
            tA = (uint32_t)(t0 + t1);
            tB = (uint32_t)(t0 + t1 + t2);
            tC = (uint32_t)t0;
            break;
        case 3:
            tA = (uint32_t)t0;
            tB = (uint32_t)(t0 + t1 + t2);
            tC = (uint32_t)(t0 + t2);
            break;
        case 4:
            tA = (uint32_t)t0;
            tB = (uint32_t)(t0 + t1);
            tC = (uint32_t)(t0 + t1 + t2);
            break;
        case 5:
            tA = (uint32_t)(t0 + t2);
            tB = (uint32_t)t0;
            tC = (uint32_t)(t0 + t1 + t2);
            break;
        case 6:
            tA = (uint32_t)(t0 + t1 + t2);
            tB = (uint32_t)t0;
            tC = (uint32_t)(t0 + t1);
            break;
        default:
            tA = pwm_top / 2;
            tB = pwm_top / 2;
            tC = pwm_top / 2;
            break;
    }

    // 输出结果
    *ta = tA;
    *tb = tB;
    *tc = tC;
    if (sector != NULL) {
        *sector = sextant;
    }
}

/* ==================== 观测器 ==================== */

/**
 * @brief  观测器更新（MXLemming观测器）
 * @note   基于VESC的MXLemming观测器实现
 *         x1' = -R/L * x1 + ω * x2 + v_α
 *         x2' = -ω * x1 - R/L * x2 + v_β
 *
 *         误差反馈:
 *         e_α = x1 - L * i_α
 *         e_β = x2 - L * i_β
 *
 *         ω = γ * (e_α * (-sin(θ)) + e_β * cos(θ))
 */
void foc_observer_update(float v_alpha, float v_beta,
                         float i_alpha, float i_beta,
                         float dt, observer_state_t *state,
                         float *phase, const motor_config_t *config,
                         float gamma_now)
{
    // 电机参数
    float R = config->motor_r;
    float L = config->motor_l;
    float lambda = config->motor_flux_linkage;

    // 计算误差
    float err_alpha = state->x1 - L * i_alpha;
    float err_beta = state->x2 - L * i_beta;

    // 估计相位
    float phase_est = utils_fast_atan2(state->x2, state->x1);

    // 计算速度（观测器增益 * 误差投影）
    float sin_phase, cos_phase;
    utils_fast_sincos(phase_est, &sin_phase, &cos_phase);

    float speed_est = gamma_now * (err_alpha * (-sin_phase) + err_beta * cos_phase);

    // 更新观测器状态（欧拉积分）
    state->x1 += dt * (-R / L * state->x1 + speed_est * state->x2 + v_alpha);
    state->x2 += dt * (-speed_est * state->x1 - R / L * state->x2 + v_beta);

    // 限制磁链幅值（防止发散）
    float lambda_est = utils_vector_norm(state->x1, state->x2);
    if (lambda_est > lambda * 1.5f) {
        float scale = lambda * 1.5f / lambda_est;
        state->x1 *= scale;
        state->x2 *= scale;
    }

    state->lambda_est = lambda_est;
    state->i_alpha_last = i_alpha;
    state->i_beta_last = i_beta;

    // 输出相位
    if (phase != NULL) {
        *phase = phase_est + config->observer_offset;
        utils_norm_angle_rad(phase);
    }
}

/* ==================== PLL速度估算 ==================== */

/**
 * @brief  PLL锁相环
 * @note   基于VESC的PLL实现
 *         误差 = sin(观测相位 - PLL相位)
 *         速度 = Kp * 误差 + 积分
 *         积分 += Ki * 误差 * dt
 *         相位 += 速度 * dt
 */
void foc_pll_run(float phase, float dt, float *phase_var,
                 float *speed_var, const motor_config_t *config)
{
    // 计算相位误差
    float phase_err = utils_angle_difference(phase, *phase_var);

    // PI控制器
    float speed_est = config->pll_kp * phase_err + *speed_var;
    *speed_var += config->pll_ki * phase_err * dt;

    // 更新PLL相位
    *phase_var += speed_est * dt;
    utils_norm_angle_rad(phase_var);

    // 限制速度变化率（防止突变）
    const float max_speed_change = 10000.0f * dt;  // rad/s
    CLAMP(*speed_var, -max_speed_change, max_speed_change);
}

/* ==================== PID控制器 ==================== */

/**
 * @brief  PI控制器运行
 */
float foc_pid_run(pid_controller_t *controller, float setpoint, float measurement, float dt)
{
    // 计算误差
    float error = setpoint - measurement;

    // 比例项
    float p_term = controller->kp * error;

    // 积分项
    controller->integral += controller->ki * error * dt;
    CLAMP(controller->integral, controller->output_min, controller->output_max);

    // 输出
    float output = p_term + controller->integral;
    CLAMP(output, controller->output_min, controller->output_max);

    return output;
}

/**
 * @brief  重置PID控制器
 */
void foc_pid_reset(pid_controller_t *controller)
{
    controller->integral = 0.0f;
    controller->prev_error = 0.0f;
}

/* ==================== 速度控制 ==================== */

/**
 * @brief  速度环PID控制
 */
float foc_speed_control(pid_controller_t *controller,
                        float rpm_set, float rpm_now,
                        float dt, float max_current)
{
    controller->output_min = -max_current;
    controller->output_max = max_current;

    return foc_pid_run(controller, rpm_set, rpm_now, dt);
}

/* ==================== 位置控制 ==================== */

/**
 * @brief  位置环PID控制
 */
float foc_position_control(pid_controller_t *controller,
                           float angle_set, float angle_now,
                           float dt, float max_current)
{
    // 计算角度差（考虑环绕）
    float angle_error = utils_angle_difference(angle_set, angle_now);
    float virtual_measurement = -angle_error;  // 负反馈

    controller->output_min = -max_current;
    controller->output_max = max_current;

    return foc_pid_run(controller, 0.0f, virtual_measurement, dt);
}

/* ==================== 快速三角函数 ==================== */

/**
 * @brief  快速sin/cos计算（查表法）
 */
void utils_fast_sincos(float angle, float *sin_val, float *cos_val)
{
    // 归一化角度到[0, 2π]
    utils_norm_angle(&angle);

    // 计算查表索引
    int index = (int)(angle * SINCOS_ANGLE_SCALE + 0.5f);
    if (index >= SINCOS_TABLE_SIZE) {
        index = 0;
    }

    *sin_val = sin_table[index];
    *cos_val = cos_table[index];
}

/**
 * @brief  快速atan2计算
 * @note   使用近似公式，误差约0.07 rad
 */
float utils_fast_atan2(float y, float x)
{
    float abs_y = fabsf(y) + 1e-10f;  // 防止除零
    float angle;

    if (x >= 0.0f) {
        float r = (x - abs_y) / (x + abs_y);
        angle = 0.785398163f - 0.785398163f * r;  // π/4 * (1 - r)
    } else {
        float r = (x + abs_y) / (abs_y - x);
        angle = 2.356194490f - 0.785398163f * r;  // 3π/4 * (1 - r)
    }

    return (y < 0.0f) ? -angle : angle;
}

/**
 * @brief  角度归一化到[0, 2π]
 */
void utils_norm_angle(float *angle)
{
    while (*angle < 0.0f) {
        *angle += 2.0f * M_PI;
    }
    while (*angle >= 2.0f * M_PI) {
        *angle -= 2.0f * M_PI;
    }
}

/**
 * @brief  角度归一化到[-π, π]
 */
void utils_norm_angle_rad(float *angle)
{
    while (*angle < -M_PI) {
        *angle += 2.0f * M_PI;
    }
    while (*angle > M_PI) {
        *angle -= 2.0f * M_PI;
    }
}

/**
 * @brief  计算两个角度的差值（考虑环绕）
 */
float utils_angle_difference(float a, float b)
{
    float diff = a - b;
    utils_norm_angle_rad(&diff);
    return diff;
}

/* ==================== 矢量运算 ==================== */

/**
 * @brief  计算矢量模长
 */
float utils_vector_norm(float x, float y)
{
    return fast_sqrtf(x * x + y * y);
}

/**
 * @brief  矢量归一化
 */
float utils_vector_normalize(float *x, float *y)
{
    float norm = utils_vector_norm(*x, *y);
    if (norm > 1e-6f) {
        *x /= norm;
        *y /= norm;
    }
    return norm;
}

/* ==================== 弱磁控制 ==================== */

/**
 * @brief  弱磁控制计算
 */
void foc_field_weakening(float duty, float vbus, float rpm,
                         const motor_config_t *config, float dt,
                         float *fw_current)
{
    // 简单的弱磁控制：占空比超过阈值时增加负d轴电流
    const float duty_threshold = 0.95f;
    const float fw_gain = 10.0f;

    if (duty > duty_threshold) {
        float duty_err = duty - duty_threshold;
        *fw_current -= fw_gain * duty_err * dt;
    } else {
        // 回退
        *fw_current += fw_gain * 0.1f * dt;
    }

    // 限制弱磁电流
    CLAMP(*fw_current, -config->max_current * 0.5f, 0.0f);
}

/* ==================== 开环控制 ==================== */

/**
 * @brief  开环角度生成
 */
void foc_openloop_angle(float rpm, float dt, float *angle, int pole_pairs)
{
    // 将RPM转换为电角速度 (rad/s)
    float erpm = rpm * pole_pairs;
    float speed_rad_s = erpm * 2.0f * M_PI / 60.0f;

    // 更新角度
    *angle += speed_rad_s * dt;
    utils_norm_angle(angle);
}

/* ==================== 辅助函数 ==================== */

/**
 * @brief  快速平方根（牛顿迭代法）
 */
static float fast_sqrtf(float x)
{
    // 使用ARM Cortex-M4的硬件FPU
    return sqrtf(x);
}
