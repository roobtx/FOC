/**
 ******************************************************************************
 * @file    motor_test.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   电机测试模式
 ******************************************************************************
 */

#ifndef __MOTOR_TEST_H
#define __MOTOR_TEST_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"
#include "foc_math.h"
#include "current_loop.h"
#include "speed_loop.h"

/* ==================== 测试模式 ==================== */
typedef enum {
    MOTOR_TEST_IDLE = 0,                // 空闲
    MOTOR_TEST_OPENLOOP,                // 开环测试
    MOTOR_TEST_CURRENT_STEP,            // 电流阶跃测试
    MOTOR_TEST_SPEED_STEP,              // 速度阶跃测试
    MOTOR_TEST_HALL_DETECT,             // 霍尔检测
    MOTOR_TEST_ENCODER_ALIGN,           // 编码器对齐
    MOTOR_TEST_RESISTANCE,              // 电阻测量
    MOTOR_TEST_INDUCTANCE,              // 电感测量
    MOTOR_TEST_FLUX_LINKAGE,            // 磁链测量
} motor_test_mode_t;

/* ==================== 测试状态 ==================== */
typedef enum {
    MOTOR_TEST_STATE_IDLE = 0,          // 空闲
    MOTOR_TEST_STATE_INIT,              // 初始化
    MOTOR_TEST_STATE_RUNNING,           // 运行中
    MOTOR_TEST_STATE_DONE,              // 完成
    MOTOR_TEST_STATE_ERROR,             // 错误
} motor_test_state_t;

/* ==================== 开环测试配置 ==================== */
typedef struct {
    float start_rpm;                    // 起始转速 (RPM)
    float target_rpm;                   // 目标转速 (RPM)
    float ramp_time;                    // 加速时间 (s)
    float hold_time;                    // 保持时间 (s)
    float current;                      // 测试电流 (A)
} openloop_test_config_t;

/* ==================== 电流阶跃测试配置 ==================== */
typedef struct {
    float current_start;                // 起始电流 (A)
    float current_step;                 // 阶跃电流 (A)
    float step_time;                    // 阶跃时间 (s)
    float sample_rate;                  // 采样率 (Hz)
} current_step_test_config_t;

/* ==================== 参数测量结果 ==================== */
typedef struct {
    float resistance;                   // 电阻 (Ω)
    float inductance;                   // 电感 (H)
    float flux_linkage;                 // 磁链 (Wb)
    float bemf_constant;                // 反电动势常数 (V/rad/s)
    float torque_constant;              // 力矩常数 (Nm/A)
    bool valid;                         // 结果有效
} motor_params_result_t;

/* ==================== 测试状态结构 ==================== */
typedef struct {
    // 模式和状态
    motor_test_mode_t mode;
    motor_test_state_t state;

    // 时间计数
    uint32_t tick_start;
    uint32_t tick_now;
    float time_elapsed;

    // 开环测试
    openloop_test_config_t openloop_config;
    float openloop_angle;               // 开环角度 (rad)
    float openloop_rpm_now;             // 当前开环转速 (RPM)

    // 电流阶跃测试
    current_step_test_config_t current_step_config;
    uint32_t current_step_samples;

    // 参数测量
    motor_params_result_t params;

    // 外部引用
    motor_state_t *motor_state;
    motor_config_t *motor_config;
    current_loop_state_t *current_loop;
    speed_loop_state_t *speed_loop;

    // 标志
    bool initialized;

} motor_test_t;

/* ==================== 初始化函数 ==================== */
/**
 * @brief  初始化电机测试模块
 * @param  test: 测试状态结构
 * @param  motor_state: 电机状态指针
 * @param  motor_config: 电机配置指针
 * @param  current_loop: 电流环指针
 * @param  speed_loop: 速度环指针
 * @retval HAL状态
 */
hal_status_t motor_test_init(motor_test_t *test,
                              motor_state_t *motor_state,
                              motor_config_t *motor_config,
                              current_loop_state_t *current_loop,
                              speed_loop_state_t *speed_loop);

/* ==================== 测试控制 ==================== */
/**
 * @brief  启动测试
 * @param  test: 测试状态结构
 * @param  mode: 测试模式
 * @retval HAL状态
 */
hal_status_t motor_test_start(motor_test_t *test, motor_test_mode_t mode);

/**
 * @brief  停止测试
 * @param  test: 测试状态结构
 * @retval HAL状态
 */
hal_status_t motor_test_stop(motor_test_t *test);

/**
 * @brief  测试主循环（定期调用）
 * @param  test: 测试状态结构
 * @retval HAL状态
 */
hal_status_t motor_test_run(motor_test_t *test);

/* ==================== 开环测试 ==================== */
/**
 * @brief  配置开环测试
 * @param  test: 测试状态结构
 * @param  config: 开环测试配置
 * @retval HAL状态
 */
hal_status_t motor_test_openloop_config(motor_test_t *test,
                                        const openloop_test_config_t *config);

/**
 * @brief  开环测试运行
 * @param  test: 测试状态结构
 * @retval HAL状态
 */
hal_status_t motor_test_openloop_run(motor_test_t *test);

/* ==================== 参数测量 ==================== */
/**
 * @brief  测量电机电阻
 * @param  test: 测试状态结构
 * @retval HAL状态
 */
hal_status_t motor_test_measure_resistance(motor_test_t *test);

/**
 * @brief  测量电机电感
 * @param  test: 测试状态结构
 * @retval HAL状态
 */
hal_status_t motor_test_measure_inductance(motor_test_t *test);

/**
 * @brief  测量磁链
 * @param  test: 测试状态结构
 * @retval HAL状态
 */
hal_status_t motor_test_measure_flux_linkage(motor_test_t *test);

/**
 * @brief  获取测量结果
 * @param  test: 测试状态结构
 * @param  result: 结果输出
 * @retval HAL状态
 */
hal_status_t motor_test_get_results(const motor_test_t *test,
                                    motor_params_result_t *result);

/* ==================== 辅助函数 ==================== */
/**
 * @brief  获取测试状态
 * @param  test: 测试状态结构
 * @retval 测试状态
 */
motor_test_state_t motor_test_get_state(const motor_test_t *test);

/**
 * @brief  获取测试进度（0-100%）
 * @param  test: 测试状态结构
 * @retval 进度百分比
 */
float motor_test_get_progress(const motor_test_t *test);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_TEST_H */
