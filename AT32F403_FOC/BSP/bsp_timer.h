/**
 ******************************************************************************
 * @file    bsp_timer.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   定时器底层驱动接口
 ******************************************************************************
 */

#ifndef __BSP_TIMER_H
#define __BSP_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ==================== 系统时钟 ==================== */
/**
 * @brief  初始化SysTick
 * @param  None
 * @retval 0: 成功
 */
int bsp_systick_init(void);

/**
 * @brief  获取系统时钟（毫秒）
 * @param  None
 * @retval 系统时钟 (ms)
 */
uint32_t bsp_get_tick(void);

/**
 * @brief  延时（毫秒）
 * @param  ms: 延时时间
 * @retval None
 */
void bsp_delay_ms(uint32_t ms);

/**
 * @brief  微秒延时
 * @param  us: 延时时间
 * @retval None
 */
void bsp_delay_us(uint32_t us);

/* ==================== TIM2 ADC触发 ==================== */
/**
 * @brief  初始化TIM2用于ADC触发
 * @param  frequency: PWM频率 (Hz)
 * @retval 0: 成功, -1: 失败
 */
int bsp_timer2_adc_trigger_init(uint32_t frequency);

/**
 * @brief  启动TIM2
 * @param  None
 * @retval None
 */
void bsp_timer2_start(void);

/**
 * @brief  停止TIM2
 * @param  None
 * @retval None
 */
void bsp_timer2_stop(void);

/* ==================== 通用定时器 ==================== */
/**
 * @brief  初始化通用定时器
 * @param  timer_num: 定时器编号 (2-4)
 * @param  frequency: 定时器频率 (Hz)
 * @param  enable_irq: 使能中断
 * @retval 0: 成功, -1: 失败
 */
int bsp_timer_init(uint8_t timer_num, uint32_t frequency, bool enable_irq);

/**
 * @brief  启动定时器
 * @param  timer_num: 定时器编号
 * @retval None
 */
void bsp_timer_start(uint8_t timer_num);

/**
 * @brief  停止定时器
 * @param  timer_num: 定时器编号
 * @retval None
 */
void bsp_timer_stop(uint8_t timer_num);

/**
 * @brief  获取定时器计数值
 * @param  timer_num: 定时器编号
 * @retval 计数值
 */
uint32_t bsp_timer_get_count(uint8_t timer_num);

/**
 * @brief  复位定时器计数
 * @param  timer_num: 定时器编号
 * @retval None
 */
void bsp_timer_reset_count(uint8_t timer_num);

/* ==================== 定时器回调 ==================== */
/**
 * @brief  注册定时器回调
 * @param  timer_num: 定时器编号
 * @param  callback: 回调函数
 * @retval None
 */
void bsp_timer_register_callback(uint8_t timer_num, void (*callback)(void));

#ifdef __cplusplus
}
#endif

#endif /* __BSP_TIMER_H */
