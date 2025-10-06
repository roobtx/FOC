/**
 ******************************************************************************
 * @file    bsp_gpio.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   GPIO底层驱动实现
 ******************************************************************************
 */

#include "bsp_gpio.h"
#include "board_config.h"
#include "at32f403_periph.h"

/**
 * @brief  初始化GPIO（LED、按键等）
 * @param  None
 * @retval 0: 成功
 */
int bsp_gpio_init(void)
{
    gpio_init_type gpio_init_struct;

    // 使能GPIO时钟
    crm_periph_clock_enable(CRM_GPIOC_PERIPH_CLOCK, TRUE);

    // 配置LED引脚为推挽输出
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
    gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
    gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
    gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
    gpio_init_struct.gpio_pins = LED_STATUS_PIN | LED_ERROR_PIN;
    gpio_init(LED_STATUS_PORT, &gpio_init_struct);

    // 初始状态：LED熄灭
    gpio_bits_reset(LED_STATUS_PORT, LED_STATUS_PIN);
    gpio_bits_reset(LED_ERROR_PORT, LED_ERROR_PIN);

    // 配置按键引脚为输入（上拉）
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
    gpio_init_struct.gpio_pull = GPIO_PULL_UP;
    gpio_init_struct.gpio_pins = KEY_USER_PIN;
    gpio_init(KEY_USER_PORT, &gpio_init_struct);

    return 0;
}

/* ==================== LED控制 ==================== */

/**
 * @brief  设置状态LED
 * @param  state: true点亮, false熄灭
 * @retval None
 */
void bsp_led_status_set(bool state)
{
    if (state) {
        gpio_bits_set(LED_STATUS_PORT, LED_STATUS_PIN);
    } else {
        gpio_bits_reset(LED_STATUS_PORT, LED_STATUS_PIN);
    }
}

/**
 * @brief  切换状态LED
 * @param  None
 * @retval None
 */
void bsp_led_status_toggle(void)
{
    gpio_bits_toggle(LED_STATUS_PORT, LED_STATUS_PIN);
}

/**
 * @brief  设置错误LED
 * @param  state: true点亮, false熄灭
 * @retval None
 */
void bsp_led_error_set(bool state)
{
    if (state) {
        gpio_bits_set(LED_ERROR_PORT, LED_ERROR_PIN);
    } else {
        gpio_bits_reset(LED_ERROR_PORT, LED_ERROR_PIN);
    }
}

/**
 * @brief  切换错误LED
 * @param  None
 * @retval None
 */
void bsp_led_error_toggle(void)
{
    gpio_bits_toggle(LED_ERROR_PORT, LED_ERROR_PIN);
}

/* ==================== 按键读取 ==================== */

/**
 * @brief  读取用户按键状态
 * @param  None
 * @retval true: 按下, false: 释放
 */
bool bsp_key_user_read(void)
{
    // 按键按下时为低电平（上拉输入）
    return (gpio_input_data_bit_read(KEY_USER_PORT, KEY_USER_PIN) == RESET);
}
