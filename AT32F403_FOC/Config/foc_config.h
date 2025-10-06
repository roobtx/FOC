/**
 ******************************************************************************
 * @file    foc_config.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   FOC算法配置
 ******************************************************************************
 */

#ifndef __FOC_CONFIG_H
#define __FOC_CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/* ==================== FOC控制参数 ==================== */
#define FOC_CONTROL_FREQUENCY   30000           // FOC控制频率 30kHz
#define FOC_CONTROL_PERIOD      (1.0f / FOC_CONTROL_FREQUENCY)  // 控制周期

// SVPWM参数
#define SVPWM_MAX_MODULATION    0.95f           // 最大调制深度
#define SVPWM_OVERMODULATION    1.0f            // 过调制系数

// 死区补偿
#define DEADTIME_COMPENSATION   1               // 使能死区补偿
#define DEADTIME_COMP_VALUE     0.02f           // 补偿值

/* ==================== 电流环参数 ==================== */
// PI控制器参数（初始值，需要根据电机调整）
#define CURRENT_LOOP_KP_D       0.1f            // d轴比例增益
#define CURRENT_LOOP_KI_D       50.0f           // d轴积分增益
#define CURRENT_LOOP_KP_Q       0.1f            // q轴比例增益
#define CURRENT_LOOP_KI_Q       50.0f           // q轴积分增益

// 电流限制
#define CURRENT_LOOP_MAX        60.0f           // 最大电流 60A
#define CURRENT_LOOP_MIN        -60.0f          // 最小电流 -60A

// 解耦控制
#define CURRENT_LOOP_DECOUPLING     1           // 使能解耦控制
#define CURRENT_LOOP_DECOUPLING_KP  0.8f        // 解耦系数

/* ==================== 速度环参数 ==================== */
#define SPEED_LOOP_KP           0.5f            // 比例增益
#define SPEED_LOOP_KI           1.0f            // 积分增益
#define SPEED_LOOP_KD           0.0f            // 微分增益

#define SPEED_LOOP_MAX_RPM      10000.0f        // 最大转速 10000RPM
#define SPEED_LOOP_MIN_RPM      100.0f          // 最小转速 100RPM

/* ==================== 位置环参数 ==================== */
#define POSITION_LOOP_KP        5.0f            // 比例增益
#define POSITION_LOOP_KI        0.1f            // 积分增益
#define POSITION_LOOP_KD        0.5f            // 微分增益
#define POSITION_LOOP_KD_PROC   0.2f            // 过程微分增益

/* ==================== 观测器参数 ==================== */
// 观测器类型选择
typedef enum {
    OBSERVER_TYPE_ORTEGA_ORIGINAL = 0,
    OBSERVER_TYPE_MXLEMMING,
    OBSERVER_TYPE_ORTEGA_LAMBDA_COMP,
    OBSERVER_TYPE_MXV
} observer_type_t;

#define OBSERVER_TYPE           OBSERVER_TYPE_MXLEMMING  // 使用MXLemming观测器

// 观测器增益
#define OBSERVER_GAIN           1000.0f         // 观测器增益
#define OBSERVER_GAIN_SLOW      0.3f            // 低速增益系数
#define OBSERVER_OFFSET         0.0f            // 观测器偏移补偿

// PLL参数
#define PLL_KP                  2000.0f         // PLL比例增益
#define PLL_KI                  100000.0f       // PLL积分增益

/* ==================== 无感启动参数 ==================== */
// 开环启动参数
#define OPENLOOP_START_CURRENT      5.0f        // 开环启动电流 5A
#define OPENLOOP_START_RPM          500.0f      // 开环启动转速 500RPM
#define OPENLOOP_RAMP_TIME          2.0f        // 开环加速时间 2s
#define OPENLOOP_HOLD_TIME          1.0f        // 开环保持时间 1s

// 切换到闭环的条件
#define OPENLOOP_TO_CLOSEDLOOP_RPM  800.0f      // 切换转速阈值 800RPM
#define OPENLOOP_HYST_RPM           50.0f       // 滞后范围 50RPM

/* ==================== HFI参数 ==================== */
#define HFI_ENABLE              1               // 使能HFI

// HFI类型选择
typedef enum {
    HFI_TYPE_V2 = 0,                            // D轴单脉冲
    HFI_TYPE_V3,                                // D轴双脉冲
    HFI_TYPE_V4,                                // 优化单脉冲
    HFI_TYPE_V5                                 // 优化双脉冲
} hfi_type_t;

#define HFI_TYPE                HFI_TYPE_V2     // 使用V2模式

// HFI参数
#define HFI_VOLTAGE             2.0f            // 注入电压 2V
#define HFI_FREQUENCY           1000.0f         // 注入频率 1kHz
#define HFI_SAMPLES             16              // FFT采样点数 16
#define HFI_GAIN                1.0f            // HFI增益

// HFI切换参数
#define HFI_TO_OBSERVER_RPM     300.0f          // 切换到观测器的转速 300RPM
#define HFI_START_SAMPLES       50              // 启动采样数

/* ==================== 弱磁控制参数 ==================== */
#define FIELD_WEAKENING_ENABLE      1           // 使能弱磁控制
#define FW_START_DUTY               0.85f       // 弱磁启动占空比
#define FW_MAX_CURRENT              20.0f       // 最大弱磁电流 20A
#define FW_RAMP_TIME                0.5f        // 弱磁斜坡时间 0.5s

/* ==================== 滤波参数 ==================== */
// 电流滤波
#define CURRENT_FILTER_ENABLE       1           // 使能电流滤波
#define CURRENT_FILTER_COEFF        0.1f        // 滤波系数 (0-1)

// 速度滤波
#define SPEED_FILTER_ENABLE         1           // 使能速度滤波
#define SPEED_FILTER_COEFF          0.05f       // 滤波系数 (0-1)

// 电压滤波
#define VOLTAGE_FILTER_ENABLE       1           // 使能电压滤波
#define VOLTAGE_FILTER_COEFF        0.01f       // 滤波系数 (0-1)

/* ==================== 安全参数 ==================== */
// 超时保护
#define SAFETY_TIMEOUT_MS           1000        // 通讯超时 1s
#define SAFETY_TIMEOUT_BRAKE        10.0f       // 超时制动电流 10A

// 启动保护
#define SAFETY_MAX_START_ATTEMPTS   3           // 最大启动尝试次数
#define SAFETY_START_RETRY_DELAY    2000        // 启动重试延时 2s

#endif /* __FOC_CONFIG_H */
