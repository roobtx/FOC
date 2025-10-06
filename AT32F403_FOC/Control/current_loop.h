/**
 ******************************************************************************
 * @file    current_loop.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   FOC电流环控制
 ******************************************************************************
 */

#ifndef __CURRENT_LOOP_H
#define __CURRENT_LOOP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"
#include "foc_math.h"

/* ==================== 电流环模式 ==================== */
typedef enum {
    CURRENT_LOOP_OPENLOOP = 0,      // 开环模式
    CURRENT_LOOP_CURRENT,           // 电流闭环模式
    CURRENT_LOOP_DUTY,              // 占空比模式
} current_loop_mode_t;

/* ==================== 电流环配置 ==================== */
typedef struct {
    // PI控制器参数
    float kp_d;                     // d轴比例增益
    float ki_d;                     // d轴积分增益
    float kp_q;                     // q轴比例增益
    float ki_q;                     // q轴积分增益

    // 解耦补偿
    bool enable_decoupling;         // 使能解耦

    // 电流限幅
    float current_max;              // 最大电流 (A)
    float current_max_brake;        // 最大制动电流 (A)

    // 电压限幅
    float voltage_max_ratio;        // 最大电压比例 (0-1)

    // 其他
    float dt;                       // 控制周期 (s)
} current_loop_config_t;

/* ==================== 电流环状态 ==================== */
typedef struct {
    // 模式
    current_loop_mode_t mode;

    // PI控制器
    pid_controller_t pid_d;
    pid_controller_t pid_q;

    // 电流设定值
    float id_target;                // d轴电流设定 (A)
    float iq_target;                // q轴电流设定 (A)

    // 电流反馈
    float id_measured;              // d轴电流测量 (A)
    float iq_measured;              // q轴电流测量 (A)

    // 电压输出
    float vd_output;                // d轴电压输出 (V)
    float vq_output;                // q轴电压输出 (V)

    // 占空比输出
    float duty_a;                   // A相占空比 (0-1)
    float duty_b;                   // B相占空比 (0-1)
    float duty_c;                   // C相占空比 (0-1)

    // 状态标志
    bool initialized;
    bool enabled;

    // 配置
    current_loop_config_t config;

    // 电机状态（外部传入）
    motor_state_t *motor_state;
    motor_config_t *motor_config;

} current_loop_state_t;

/* ==================== 初始化函数 ==================== */
/**
 * @brief  初始化电流环控制器
 * @param  state: 电流环状态结构
 * @param  config: 电流环配置
 * @param  motor_state: 电机状态指针
 * @param  motor_config: 电机配置指针
 * @retval HAL状态
 */
hal_status_t current_loop_init(current_loop_state_t *state,
                                const current_loop_config_t *config,
                                motor_state_t *motor_state,
                                motor_config_t *motor_config);

/**
 * @brief  反初始化电流环控制器
 * @param  state: 电流环状态结构
 * @retval HAL状态
 */
hal_status_t current_loop_deinit(current_loop_state_t *state);

/* ==================== 控制函数 ==================== */
/**
 * @brief  使能电流环控制
 * @param  state: 电流环状态结构
 * @param  enable: true使能, false禁用
 * @retval HAL状态
 */
hal_status_t current_loop_enable(current_loop_state_t *state, bool enable);

/**
 * @brief  设置电流环模式
 * @param  state: 电流环状态结构
 * @param  mode: 控制模式
 * @retval HAL状态
 */
hal_status_t current_loop_set_mode(current_loop_state_t *state, current_loop_mode_t mode);

/**
 * @brief  设置电流目标值
 * @param  state: 电流环状态结构
 * @param  id_target: d轴电流目标 (A)
 * @param  iq_target: q轴电流目标 (A)
 * @retval HAL状态
 */
hal_status_t current_loop_set_current(current_loop_state_t *state, float id_target, float iq_target);

/**
 * @brief  设置占空比（开环模式）
 * @param  state: 电流环状态结构
 * @param  duty: 占空比 (-1 到 1)
 * @param  angle: 电角度 (rad)
 * @retval HAL状态
 */
hal_status_t current_loop_set_duty(current_loop_state_t *state, float duty, float angle);

/**
 * @brief  电流环主循环（在FOC中断中调用）
 * @note   执行电流采样、坐标变换、PI控制、SVPWM
 * @param  state: 电流环状态结构
 * @param  vbus: 当前母线电压 (V)
 * @retval HAL状态
 */
hal_status_t current_loop_run(current_loop_state_t *state, float vbus);

/**
 * @brief  重置电流环控制器
 * @param  state: 电流环状态结构
 * @retval HAL状态
 */
hal_status_t current_loop_reset(current_loop_state_t *state);

/* ==================== 辅助函数 ==================== */
/**
 * @brief  获取当前电流
 * @param  state: 电流环状态结构
 * @param  id: d轴电流输出 (A)
 * @param  iq: q轴电流输出 (A)
 * @retval HAL状态
 */
hal_status_t current_loop_get_current(const current_loop_state_t *state, float *id, float *iq);

/**
 * @brief  获取电流幅值
 * @param  state: 电流环状态结构
 * @retval 电流幅值 (A)
 */
float current_loop_get_current_magnitude(const current_loop_state_t *state);

/**
 * @brief  获取占空比
 * @param  state: 电流环状态结构
 * @param  duty_a: A相占空比输出
 * @param  duty_b: B相占空比输出
 * @param  duty_c: C相占空比输出
 * @retval HAL状态
 */
hal_status_t current_loop_get_duty(const current_loop_state_t *state,
                                    float *duty_a, float *duty_b, float *duty_c);

/**
 * @brief  电流限幅（圆形限幅）
 * @param  id: d轴电流指针
 * @param  iq: q轴电流指针
 * @param  max_current: 最大电流
 * @retval 是否限幅
 */
bool current_loop_limit_current(float *id, float *iq, float max_current);

/**
 * @brief  电压限幅（圆形限幅）
 * @param  vd: d轴电压指针 (V)
 * @param  vq: q轴电压指针 (V)
 * @param  vbus: 母线电压 (V)
 * @param  max_ratio: 最大电压比例
 * @retval 是否限幅
 */
bool current_loop_limit_voltage(float *vd, float *vq, float vbus, float max_ratio);

#ifdef __cplusplus
}
#endif

#endif /* __CURRENT_LOOP_H */
