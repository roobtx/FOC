/**
 ******************************************************************************
 * @file    bsp_gpio.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   GPIO底层驱动接口
 ******************************************************************************
 */

#ifndef __BSP_GPIO_H
#define __BSP_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ==================== GPIO初始化 ==================== */
/**
 * @brief  初始化GPIO（LED、按键等）
 * @param  None
 * @retval 0: 成功
 */
int bsp_gpio_init(void);

/* ==================== LED控制 ==================== */
/**
 * @brief  设置状态LED
 * @param  state: true点亮, false熄灭
 * @retval None
 */
void bsp_led_status_set(bool state);

/**
 * @brief  切换状态LED
 * @param  None
 * @retval None
 */
void bsp_led_status_toggle(void);

/**
 * @brief  设置错误LED
 * @param  state: true点亮, false熄灭
 * @retval None
 */
void bsp_led_error_set(bool state);

/**
 * @brief  切换错误LED
 * @param  None
 * @retval None
 */
void bsp_led_error_toggle(void);

/* ==================== 按键读取 ==================== */
/**
 * @brief  读取用户按键状态
 * @param  None
 * @retval true: 按下, false: 释放
 */
bool bsp_key_user_read(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_GPIO_H */
