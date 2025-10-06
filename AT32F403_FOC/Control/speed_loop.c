/**
 ******************************************************************************
 * @file    speed_loop.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   速度环控制实现
 ******************************************************************************
 */

#include "speed_loop.h"
#include <string.h>
#include <math.h>

/* ==================== 私有函数声明 ==================== */
static void speed_loop_pi_control(speed_loop_state_t *state);
static void speed_loop_filter_speed(speed_loop_state_t *state);

/* ==================== 初始化函数 ==================== */

/**
 * @brief  初始化速度环控制器
 */
hal_status_t speed_loop_init(speed_loop_state_t *state,
                              const speed_loop_config_t *config,
                              motor_state_t *motor_state,
                              motor_config_t *motor_config,
                              current_loop_state_t *current_loop)
{
    if (state == NULL || config == NULL || motor_state == NULL ||
        motor_config == NULL || current_loop == NULL) {
        return HAL_ERROR;
    }

    // 清零状态
    memset(state, 0, sizeof(speed_loop_state_t));

    // 保存配置
    memcpy(&state->config, config, sizeof(speed_loop_config_t));

    // 保存指针
    state->motor_state = motor_state;
    state->motor_config = motor_config;
    state->current_loop = current_loop;

    // 初始化PI控制器
    state->pid.kp = config->kp;
    state->pid.ki = config->ki;
    state->pid.kd = config->kd;
    state->pid.integral = 0.0f;
    state->pid.prev_error = 0.0f;
    state->pid.output_min = -config->current_max;
    state->pid.output_max = config->current_max;

    // 默认模式
    state->mode = SPEED_LOOP_MODE_DISABLED;
    state->enabled = false;
    state->initialized = true;

    return HAL_OK;
}

/**
 * @brief  反初始化速度环控制器
 */
hal_status_t speed_loop_deinit(speed_loop_state_t *state)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    state->initialized = false;
    state->enabled = false;

    return HAL_OK;
}

/* ==================== 控制函数 ==================== */

/**
 * @brief  使能速度环控制
 */
hal_status_t speed_loop_enable(speed_loop_state_t *state, bool enable)
{
    if (state == NULL || !state->initialized) {
        return HAL_ERROR;
    }

    if (enable && !state->enabled) {
        // 使能时重置控制器
        speed_loop_reset(state);
    }

    state->enabled = enable;
    return HAL_OK;
}

/**
 * @brief  设置速度环模式
 */
hal_status_t speed_loop_set_mode(speed_loop_state_t *state, speed_loop_mode_t mode)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    state->mode = mode;

    // 切换模式时重置控制器
    if (mode == SPEED_LOOP_MODE_SPEED) {
        speed_loop_reset(state);
    }

    return HAL_OK;
}

/**
 * @brief  设置目标转速
 */
hal_status_t speed_loop_set_speed(speed_loop_state_t *state, float speed_rpm)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    // 限幅
    CLAMP(speed_rpm, state->config.speed_min_rpm, state->config.speed_max_rpm);

    state->speed_target_rpm = speed_rpm;

    return HAL_OK;
}

/**
 * @brief  设置目标电流（力矩模式）
 */
hal_status_t speed_loop_set_current(speed_loop_state_t *state, float current)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    // 限幅
    CLAMP(current, -state->config.current_max, state->config.current_max);

    state->iq_output = current;

    return HAL_OK;
}

/**
 * @brief  速度环主循环
 */
hal_status_t speed_loop_run(speed_loop_state_t *state)
{
    if (state == NULL || !state->initialized || !state->enabled) {
        return HAL_ERROR;
    }

    // 读取电机转速
    state->speed_measured_rpm = state->motor_state->rpm;

    // 速度滤波
    speed_loop_filter_speed(state);

    // 根据模式执行不同控制
    switch (state->mode) {
        case SPEED_LOOP_MODE_SPEED:
            // 速度斜坡
            state->speed_ramp_rpm = speed_loop_ramp(
                state->speed_ramp_rpm,
                state->speed_target_rpm,
                state->config.acceleration_max,
                state->config.dt
            );

            // PI控制
            speed_loop_pi_control(state);

            // 设置电流环目标
            current_loop_set_current(state->current_loop,
                                    0.0f,  // id = 0 (MTPA)
                                    state->iq_output);
            break;

        case SPEED_LOOP_MODE_TORQUE:
            // 力矩模式：直接设置电流
            current_loop_set_current(state->current_loop,
                                    0.0f,
                                    state->iq_output);
            break;

        case SPEED_LOOP_MODE_DISABLED:
        default:
            // 禁用状态：不做任何操作
            break;
    }

    return HAL_OK;
}

/**
 * @brief  重置速度环控制器
 */
hal_status_t speed_loop_reset(speed_loop_state_t *state)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    // 重置PI控制器
    foc_pid_reset(&state->pid);

    // 清零输出
    state->iq_output = 0.0f;
    state->speed_ramp_rpm = 0.0f;

    return HAL_OK;
}

/* ==================== 私有函数实现 ==================== */

/**
 * @brief  PI控制器
 */
static void speed_loop_pi_control(speed_loop_state_t *state)
{
    float dt = state->config.dt;

    // 使用滤波后的速度
    float speed_now = state->speed_filtered_rpm;

    // PI控制
    state->iq_output = foc_pid_run(&state->pid,
                                   state->speed_ramp_rpm,
                                   speed_now,
                                   dt);

    // 电流限幅
    CLAMP(state->iq_output, -state->config.current_max, state->config.current_max);
}

/**
 * @brief  速度滤波（一阶低通）
 */
static void speed_loop_filter_speed(speed_loop_state_t *state)
{
    // 滤波系数（可配置）
    const float coeff = 0.05f;  // 约20个周期达到63%

    // 一阶低通滤波
    LP_FILTER(state->speed_filtered_rpm, state->speed_measured_rpm, coeff);
}

/* ==================== 辅助函数 ==================== */

/**
 * @brief  获取当前转速
 */
float speed_loop_get_speed(const speed_loop_state_t *state)
{
    if (state == NULL) {
        return 0.0f;
    }

    return state->speed_filtered_rpm;
}

/**
 * @brief  获取电流输出
 */
float speed_loop_get_current(const speed_loop_state_t *state)
{
    if (state == NULL) {
        return 0.0f;
    }

    return state->iq_output;
}

/**
 * @brief  速度斜坡函数
 * @note   实现梯形加减速
 */
float speed_loop_ramp(float current, float target, float ramp_rate, float dt)
{
    float diff = target - current;
    float max_step = ramp_rate * dt;

    if (fabsf(diff) <= max_step) {
        return target;  // 已到达目标
    } else if (diff > 0.0f) {
        return current + max_step;  // 加速
    } else {
        return current - max_step;  // 减速
    }
}
