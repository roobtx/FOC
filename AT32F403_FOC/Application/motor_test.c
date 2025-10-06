/**
 ******************************************************************************
 * @file    motor_test.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   电机测试模式实现
 ******************************************************************************
 */

#include "motor_test.h"
#include "hal_timer.h"
#include <string.h>
#include <math.h>

/* ==================== 初始化函数 ==================== */

/**
 * @brief  初始化电机测试模块
 */
hal_status_t motor_test_init(motor_test_t *test,
                              motor_state_t *motor_state,
                              motor_config_t *motor_config,
                              current_loop_state_t *current_loop,
                              speed_loop_state_t *speed_loop)
{
    if (test == NULL || motor_state == NULL || motor_config == NULL ||
        current_loop == NULL || speed_loop == NULL) {
        return HAL_ERROR;
    }

    // 清零
    memset(test, 0, sizeof(motor_test_t));

    // 保存指针
    test->motor_state = motor_state;
    test->motor_config = motor_config;
    test->current_loop = current_loop;
    test->speed_loop = speed_loop;

    // 默认开环测试配置
    test->openloop_config.start_rpm = 100.0f;
    test->openloop_config.target_rpm = 500.0f;
    test->openloop_config.ramp_time = 2.0f;
    test->openloop_config.hold_time = 1.0f;
    test->openloop_config.current = 3.0f;

    test->mode = MOTOR_TEST_IDLE;
    test->state = MOTOR_TEST_STATE_IDLE;
    test->initialized = true;

    return HAL_OK;
}

/* ==================== 测试控制 ==================== */

/**
 * @brief  启动测试
 */
hal_status_t motor_test_start(motor_test_t *test, motor_test_mode_t mode)
{
    if (test == NULL || !test->initialized) {
        return HAL_ERROR;
    }

    test->mode = mode;
    test->state = MOTOR_TEST_STATE_INIT;
    test->tick_start = hal_get_tick();
    test->time_elapsed = 0.0f;

    // 根据模式初始化
    switch (mode) {
        case MOTOR_TEST_OPENLOOP:
            test->openloop_angle = 0.0f;
            test->openloop_rpm_now = test->openloop_config.start_rpm;

            // 设置电流环为开环模式
            current_loop_set_mode(test->current_loop, CURRENT_LOOP_DUTY);
            current_loop_enable(test->current_loop, true);
            break;

        case MOTOR_TEST_CURRENT_STEP:
            // 设置为电流闭环模式
            current_loop_set_mode(test->current_loop, CURRENT_LOOP_CURRENT);
            current_loop_enable(test->current_loop, true);
            test->current_step_samples = 0;
            break;

        case MOTOR_TEST_RESISTANCE:
        case MOTOR_TEST_INDUCTANCE:
        case MOTOR_TEST_FLUX_LINKAGE:
            // 参数测量初始化
            test->params.valid = false;
            break;

        default:
            break;
    }

    test->state = MOTOR_TEST_STATE_RUNNING;

    return HAL_OK;
}

/**
 * @brief  停止测试
 */
hal_status_t motor_test_stop(motor_test_t *test)
{
    if (test == NULL) {
        return HAL_ERROR;
    }

    // 停止电流输出
    current_loop_enable(test->current_loop, false);

    test->mode = MOTOR_TEST_IDLE;
    test->state = MOTOR_TEST_STATE_IDLE;

    return HAL_OK;
}

/**
 * @brief  测试主循环
 */
hal_status_t motor_test_run(motor_test_t *test)
{
    if (test == NULL || !test->initialized) {
        return HAL_ERROR;
    }

    if (test->state != MOTOR_TEST_STATE_RUNNING) {
        return HAL_OK;  // 不在运行状态
    }

    // 更新时间
    test->tick_now = hal_get_tick();
    test->time_elapsed = (test->tick_now - test->tick_start) / 1000.0f;

    // 根据模式执行
    switch (test->mode) {
        case MOTOR_TEST_OPENLOOP:
            motor_test_openloop_run(test);
            break;

        case MOTOR_TEST_CURRENT_STEP:
            // 电流阶跃测试
            // TODO: 实现数据采集和分析
            break;

        case MOTOR_TEST_RESISTANCE:
            motor_test_measure_resistance(test);
            break;

        case MOTOR_TEST_INDUCTANCE:
            motor_test_measure_inductance(test);
            break;

        case MOTOR_TEST_FLUX_LINKAGE:
            motor_test_measure_flux_linkage(test);
            break;

        default:
            break;
    }

    return HAL_OK;
}

/* ==================== 开环测试 ==================== */

/**
 * @brief  配置开环测试
 */
hal_status_t motor_test_openloop_config(motor_test_t *test,
                                        const openloop_test_config_t *config)
{
    if (test == NULL || config == NULL) {
        return HAL_ERROR;
    }

    memcpy(&test->openloop_config, config, sizeof(openloop_test_config_t));

    return HAL_OK;
}

/**
 * @brief  开环测试运行
 */
hal_status_t motor_test_openloop_run(motor_test_t *test)
{
    if (test == NULL) {
        return HAL_ERROR;
    }

    const openloop_test_config_t *cfg = &test->openloop_config;
    float t = test->time_elapsed;

    // 计算当前目标转速（斜坡加速）
    if (t < cfg->ramp_time) {
        // 加速阶段
        float progress = t / cfg->ramp_time;
        test->openloop_rpm_now = cfg->start_rpm +
            (cfg->target_rpm - cfg->start_rpm) * progress;
    } else if (t < cfg->ramp_time + cfg->hold_time) {
        // 保持阶段
        test->openloop_rpm_now = cfg->target_rpm;
    } else {
        // 测试完成
        test->state = MOTOR_TEST_STATE_DONE;
        return HAL_OK;
    }

    // 更新开环角度
    float dt = 0.001f;  // 假设1ms更新一次
    foc_openloop_angle(test->openloop_rpm_now, dt,
                       &test->openloop_angle,
                       test->motor_config->pole_pairs);

    // 计算占空比（简单的V/F控制）
    float duty = cfg->current * 0.01f;  // 简化计算
    CLAMP(duty, 0.0f, 0.3f);  // 限制占空比

    // 设置电流环
    current_loop_set_duty(test->current_loop, duty, test->openloop_angle);

    return HAL_OK;
}

/* ==================== 参数测量 ==================== */

/**
 * @brief  测量电机电阻
 * @note   方法：施加已知直流电压，测量稳态电流
 */
hal_status_t motor_test_measure_resistance(motor_test_t *test)
{
    if (test == NULL) {
        return HAL_ERROR;
    }

    const float test_voltage = 2.0f;    // 测试电压 2V
    const float settle_time = 0.5f;     // 稳定时间 0.5s
    float t = test->time_elapsed;

    if (t < settle_time) {
        // 施加直流电压
        // TODO: 设置PWM固定占空比
        return HAL_OK;
    }

    // 读取稳态电流
    float current = test->motor_state->i_abs;

    if (current > 0.5f) {  // 电流足够大才测量
        // 计算电阻
        test->params.resistance = test_voltage / current;
        test->params.valid = true;
        test->state = MOTOR_TEST_STATE_DONE;
    }

    return HAL_OK;
}

/**
 * @brief  测量电机电感
 * @note   方法：电压阶跃，测量电流上升斜率
 */
hal_status_t motor_test_measure_inductance(motor_test_t *test)
{
    if (test == NULL) {
        return HAL_ERROR;
    }

    // TODO: 实现电感测量
    // 1. 施加电压阶跃
    // 2. 记录电流上升曲线
    // 3. 拟合求电感: L = V * dt / di

    test->params.inductance = 0.0001f;  // 默认100μH
    test->params.valid = true;
    test->state = MOTOR_TEST_STATE_DONE;

    return HAL_OK;
}

/**
 * @brief  测量磁链
 * @note   方法：开环旋转到已知转速，测量反电动势
 */
hal_status_t motor_test_measure_flux_linkage(motor_test_t *test)
{
    if (test == NULL) {
        return HAL_ERROR;
    }

    // TODO: 实现磁链测量
    // 1. 开环加速到测试转速（如1000RPM）
    // 2. 测量反电动势
    // 3. 计算磁链: λ = Vemf / ω

    test->params.flux_linkage = 0.005f;  // 默认5mWb
    test->params.valid = true;
    test->state = MOTOR_TEST_STATE_DONE;

    return HAL_OK;
}

/**
 * @brief  获取测量结果
 */
hal_status_t motor_test_get_results(const motor_test_t *test,
                                    motor_params_result_t *result)
{
    if (test == NULL || result == NULL) {
        return HAL_ERROR;
    }

    memcpy(result, &test->params, sizeof(motor_params_result_t));

    return HAL_OK;
}

/* ==================== 辅助函数 ==================== */

/**
 * @brief  获取测试状态
 */
motor_test_state_t motor_test_get_state(const motor_test_t *test)
{
    if (test == NULL) {
        return MOTOR_TEST_STATE_ERROR;
    }

    return test->state;
}

/**
 * @brief  获取测试进度
 */
float motor_test_get_progress(const motor_test_t *test)
{
    if (test == NULL) {
        return 0.0f;
    }

    if (test->state != MOTOR_TEST_STATE_RUNNING) {
        return (test->state == MOTOR_TEST_STATE_DONE) ? 100.0f : 0.0f;
    }

    // 根据模式计算进度
    switch (test->mode) {
        case MOTOR_TEST_OPENLOOP: {
            float total_time = test->openloop_config.ramp_time +
                             test->openloop_config.hold_time;
            float progress = (test->time_elapsed / total_time) * 100.0f;
            CLAMP(progress, 0.0f, 100.0f);
            return progress;
        }

        default:
            return 0.0f;
    }
}
