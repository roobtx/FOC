/**
 ******************************************************************************
 * @file    hal_timer.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   定时器硬件抽象层接口
 ******************************************************************************
 */

#ifndef __HAL_TIMER_H
#define __HAL_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/* ==================== 定时器通道 ==================== */
typedef enum {
    TIMER_TIM1 = 0,         // PWM定时器
    TIMER_TIM2,             // ADC触发定时器
    TIMER_TIM3,             // 通用定时器3
    TIMER_TIM4,             // 通用定时器4
    TIMER_COUNT
} timer_id_t;

/* ==================== 定时器配置 ==================== */
typedef struct {
    uint32_t frequency;     // 定时器频率 (Hz)
    bool auto_reload;       // 自动重载
    bool enable_interrupt;  // 使能中断
} timer_config_t;

/* ==================== 系统时钟 ==================== */
/**
 * @brief  初始化系统时钟（SysTick）
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_systick_init(void);

/**
 * @brief  获取系统时钟（毫秒）
 * @param  None
 * @retval 系统时钟 (ms)
 */
uint32_t hal_get_tick(void);

/**
 * @brief  延时（毫秒）
 * @param  ms: 延时时间 (ms)
 * @retval None
 */
void hal_delay(uint32_t ms);

/**
 * @brief  微秒延时
 * @param  us: 延时时间 (us)
 * @retval None
 */
void hal_delay_us(uint32_t us);

/* ==================== 定时器初始化 ==================== */
/**
 * @brief  初始化定时器
 * @param  timer: 定时器ID
 * @param  config: 定时器配置
 * @retval HAL状态
 */
hal_status_t hal_timer_init(timer_id_t timer, const timer_config_t *config);

/**
 * @brief  反初始化定时器
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_deinit(timer_id_t timer);

/* ==================== 定时器控制 ==================== */
/**
 * @brief  启动定时器
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_start(timer_id_t timer);

/**
 * @brief  停止定时器
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_stop(timer_id_t timer);

/**
 * @brief  复位定时器计数
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_reset(timer_id_t timer);

/**
 * @brief  设置定时器周期
 * @param  timer: 定时器ID
 * @param  period: 周期 (定时器计数值)
 * @retval HAL状态
 */
hal_status_t hal_timer_set_period(timer_id_t timer, uint32_t period);

/**
 * @brief  获取定时器计数值
 * @param  timer: 定时器ID
 * @retval 计数值
 */
uint32_t hal_timer_get_count(timer_id_t timer);

/* ==================== ADC触发定时器 ==================== */
/**
 * @brief  初始化ADC触发定时器（TIM2）
 * @note   TIM2用于在PWM中心点触发ADC采样
 * @param  pwm_frequency: PWM频率 (Hz)
 * @retval HAL状态
 */
hal_status_t hal_timer_adc_trigger_init(uint32_t pwm_frequency);

/**
 * @brief  启动ADC触发定时器
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_timer_adc_trigger_start(void);

/**
 * @brief  停止ADC触发定时器
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_timer_adc_trigger_stop(void);

/* ==================== 定时器中断回调 ==================== */
/**
 * @brief  注册定时器中断回调
 * @param  timer: 定时器ID
 * @param  callback: 回调函数
 * @retval HAL状态
 */
hal_status_t hal_timer_register_callback(timer_id_t timer, void (*callback)(void));

/**
 * @brief  定时器中断回调（弱定义，用户可重载）
 * @param  timer: 定时器ID
 * @retval None
 */
void hal_timer_callback(timer_id_t timer) WEAK;

/* ==================== 性能计数器 ==================== */
/**
 * @brief  初始化性能计数器（用于微秒级计时）
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_perf_counter_init(void);

/**
 * @brief  获取性能计数器值（微秒）
 * @param  None
 * @retval 计数值 (us)
 */
uint32_t hal_perf_counter_get_us(void);

/**
 * @brief  复位性能计数器
 * @param  None
 * @retval None
 */
void hal_perf_counter_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* __HAL_TIMER_H */
