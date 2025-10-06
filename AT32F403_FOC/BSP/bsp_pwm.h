/**
 ******************************************************************************
 * @file    bsp_pwm.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   PWM底层驱动接口
 ******************************************************************************
 */

#ifndef __BSP_PWM_H
#define __BSP_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ==================== 初始化和反初始化 ==================== */
int bsp_pwm_init(uint32_t frequency, uint32_t deadtime_ns);
int bsp_pwm_deinit(void);

/* ==================== PWM控制 ==================== */
void bsp_pwm_set_duty(uint8_t channel, float duty);
void bsp_pwm_set_compare(uint8_t channel, uint32_t compare);
void bsp_pwm_enable(void);
void bsp_pwm_disable(void);
void bsp_pwm_emergency_brake(void);

/* ==================== 信息获取 ==================== */
uint32_t bsp_pwm_get_period(void);
uint32_t bsp_pwm_get_frequency(void);
bool bsp_pwm_is_enabled(void);

/* ==================== 配置 ==================== */
int bsp_pwm_set_frequency(uint32_t frequency);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_PWM_H */
