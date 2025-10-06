/**
 ******************************************************************************
 * @file    speed_loop.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   速度环控制头文件
 ******************************************************************************
 */

#ifndef __SPEED_LOOP_H
#define __SPEED_LOOP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"
#include "foc_math.h"
#include "current_loop.h"

/* ==================== 速度环模式 ==================== */
typedef enum {
    SPEED_LOOP_MODE_DISABLED = 0,       // 禁用
    SPEED_LOOP_MODE_SPEED,              // 速度控制
    SPEED_LOOP_MODE_POSITION,           // 位置控制
    SPEED_LOOP_MODE_TORQUE,             // 力矩控制（直接电流控制）
} speed_loop_mode_t;

/* ==================== 速度环配置 ==================== */
typedef struct {
    // PI控制器参数
    float kp;                           // 比例增益
    float ki;                           // 积分增益
    float kd;                           // 微分增益（可选）

    // 速度限制
    float speed_max_rpm;                // 最大转速 (RPM)
    float speed_min_rpm;                // 最小转速 (RPM)

    // 加速度限制
    float acceleration_max;             // 最大加速度 (RPM/s)
    float deceleration_max;             // 最大减速度 (RPM/s)

    // 电流限制
    float current_max;                  // 最大电流 (A)

    // 其他
    float dt;                           // 控制周期 (s)
} speed_loop_config_t;

/* ==================== 速度环状态 ==================== */
typedef struct {
    // 模式
    speed_loop_mode_t mode;

    // PI控制器
    pid_controller_t pid;

    // 速度设定值
    float speed_target_rpm;             // 目标转速 (RPM)
    float speed_ramp_rpm;               // 斜坡后的转速 (RPM)

    // 速度反馈
    float speed_measured_rpm;           // 测量转速 (RPM)
    float speed_filtered_rpm;           // 滤波后转速 (RPM)

    // 电流输出
    float iq_output;                    // q轴电流输出 (A)

    // 状态标志
    bool initialized;
    bool enabled;

    // 配置
    speed_loop_config_t config;

    // 电机状态（外部传入）
    motor_state_t *motor_state;
    motor_config_t *motor_config;

    // 电流环（外部传入）
    current_loop_state_t *current_loop;

} speed_loop_state_t;

/* ==================== 初始化函数 ==================== */
/**
 * @brief  初始化速度环控制器
 * @param  state: 速度环状态结构
 * @param  config: 速度环配置
 * @param  motor_state: 电机状态指针
 * @param  motor_config: 电机配置指针
 * @param  current_loop: 电流环指针
 * @retval HAL状态
 */
hal_status_t speed_loop_init(speed_loop_state_t *state,
                              const speed_loop_config_t *config,
                              motor_state_t *motor_state,
                              motor_config_t *motor_config,
                              current_loop_state_t *current_loop);

/**
 * @brief  反初始化速度环控制器
 * @param  state: 速度环状态结构
 * @retval HAL状态
 */
hal_status_t speed_loop_deinit(speed_loop_state_t *state);

/* ==================== 控制函数 ==================== */
/**
 * @brief  使能速度环控制
 * @param  state: 速度环状态结构
 * @param  enable: true使能, false禁用
 * @retval HAL状态
 */
hal_status_t speed_loop_enable(speed_loop_state_t *state, bool enable);

/**
 * @brief  设置速度环模式
 * @param  state: 速度环状态结构
 * @param  mode: 控制模式
 * @retval HAL状态
 */
hal_status_t speed_loop_set_mode(speed_loop_state_t *state, speed_loop_mode_t mode);

/**
 * @brief  设置目标转速
 * @param  state: 速度环状态结构
 * @param  speed_rpm: 目标转速 (RPM)
 * @retval HAL状态
 */
hal_status_t speed_loop_set_speed(speed_loop_state_t *state, float speed_rpm);

/**
 * @brief  设置目标电流（力矩模式）
 * @param  state: 速度环状态结构
 * @param  current: 目标电流 (A)
 * @retval HAL状态
 */
hal_status_t speed_loop_set_current(speed_loop_state_t *state, float current);

/**
 * @brief  速度环主循环（定期调用，如1kHz）
 * @note   执行速度PI控制，输出电流设定值
 * @param  state: 速度环状态结构
 * @retval HAL状态
 */
hal_status_t speed_loop_run(speed_loop_state_t *state);

/**
 * @brief  重置速度环控制器
 * @param  state: 速度环状态结构
 * @retval HAL状态
 */
hal_status_t speed_loop_reset(speed_loop_state_t *state);

/* ==================== 辅助函数 ==================== */
/**
 * @brief  获取当前转速
 * @param  state: 速度环状态结构
 * @retval 转速 (RPM)
 */
float speed_loop_get_speed(const speed_loop_state_t *state);

/**
 * @brief  获取电流输出
 * @param  state: 速度环状态结构
 * @retval 电流 (A)
 */
float speed_loop_get_current(const speed_loop_state_t *state);

/**
 * @brief  速度斜坡函数
 * @param  current: 当前值
 * @param  target: 目标值
 * @param  ramp_rate: 斜坡速率 (单位/s)
 * @param  dt: 时间步长 (s)
 * @retval 斜坡后的值
 */
float speed_loop_ramp(float current, float target, float ramp_rate, float dt);

#ifdef __cplusplus
}
#endif

#endif /* __SPEED_LOOP_H */
