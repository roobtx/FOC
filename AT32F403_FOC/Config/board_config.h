/**
 ******************************************************************************
 * @file    board_config.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   板级硬件配置
 ******************************************************************************
 */

#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/* ==================== 系统配置 ==================== */
#define SYSTEM_CORE_CLOCK       240000000UL     // 240MHz
#define APB1_CLOCK              (SYSTEM_CORE_CLOCK / 2)  // 120MHz
#define APB2_CLOCK              (SYSTEM_CORE_CLOCK / 2)  // 120MHz

/* ==================== PWM配置 ==================== */
// PWM定时器
#define PWM_TIMER               TIM1
#define PWM_TIMER_RCC           RCC_APB2PERIPH_TMR1
#define PWM_FREQUENCY           30000           // 30kHz
#define PWM_DEADTIME_NS         400             // 400ns死区时间

// PWM引脚定义 (6路互补PWM)
// U相
#define PWM_U_HIGH_PORT         GPIOA
#define PWM_U_HIGH_PIN          GPIO_PINS_8     // TIM1_CH1
#define PWM_U_LOW_PORT          GPIOB
#define PWM_U_LOW_PIN           GPIO_PINS_13    // TIM1_CH1N

// V相
#define PWM_V_HIGH_PORT         GPIOA
#define PWM_V_HIGH_PIN          GPIO_PINS_9     // TIM1_CH2
#define PWM_V_LOW_PORT          GPIOB
#define PWM_V_LOW_PIN           GPIO_PINS_14    // TIM1_CH2N

// W相
#define PWM_W_HIGH_PORT         GPIOA
#define PWM_W_HIGH_PIN          GPIO_PINS_10    // TIM1_CH3
#define PWM_W_LOW_PORT          GPIOB
#define PWM_W_LOW_PIN           GPIO_PINS_15    // TIM1_CH3N

// 使能引脚（可选）
#define PWM_ENABLE_PORT         GPIOB
#define PWM_ENABLE_PIN          GPIO_PINS_12

/* ==================== ADC配置 ==================== */
// ADC触发定时器
#define ADC_TRIGGER_TIMER       TIM2
#define ADC_TRIGGER_TIMER_RCC   RCC_APB1PERIPH_TMR2

// 电流采样ADC
#define ADC_CURRENT             ADC1
#define ADC_CURRENT_RCC         RCC_APB2PERIPH_ADC1
#define ADC_CURRENT_DMA         DMA1
#define ADC_CURRENT_DMA_CHANNEL DMA1_CHANNEL1
#define ADC_CURRENT_DMA_RCC     RCC_AHBPERIPH_DMA1

// 电流采样引脚
#define ADC_CURRENT_U_PORT      GPIOA
#define ADC_CURRENT_U_PIN       GPIO_PINS_0     // ADC1_IN0
#define ADC_CURRENT_U_CHANNEL   0

#define ADC_CURRENT_V_PORT      GPIOA
#define ADC_CURRENT_V_PIN       GPIO_PINS_1     // ADC1_IN1
#define ADC_CURRENT_V_CHANNEL   1

#define ADC_CURRENT_W_PORT      GPIOA
#define ADC_CURRENT_W_PIN       GPIO_PINS_2     // ADC1_IN2
#define ADC_CURRENT_W_CHANNEL   2

// 母线电压采样
#define ADC_VBUS_PORT           GPIOA
#define ADC_VBUS_PIN            GPIO_PINS_3     // ADC1_IN3
#define ADC_VBUS_CHANNEL        3

// 温度采样
#define ADC_TEMP_FET_PORT       GPIOA
#define ADC_TEMP_FET_PIN        GPIO_PINS_4     // ADC1_IN4
#define ADC_TEMP_FET_CHANNEL    4

#define ADC_TEMP_MOTOR_PORT     GPIOA
#define ADC_TEMP_MOTOR_PIN      GPIO_PINS_5     // ADC1_IN5
#define ADC_TEMP_MOTOR_CHANNEL  5

// ADC参数
#define ADC_SAMPLE_CYCLES       ADC_SAMPLETIME_28_5  // 采样时间
#define ADC_RESOLUTION          4096                  // 12位ADC

/* ==================== CAN配置 ==================== */
#define CAN_PERIPH              CAN1
#define CAN_PERIPH_RCC          RCC_APB1PERIPH_CAN1

#define CAN_TX_PORT             GPIOB
#define CAN_TX_PIN              GPIO_PINS_9     // CAN1_TX
#define CAN_RX_PORT             GPIOB
#define CAN_RX_PIN              GPIO_PINS_8     // CAN1_RX

#define CAN_BAUDRATE            500000          // 500kbps

/* ==================== USART配置 ==================== */
// 主串口（调试/通讯）
#define USART_MAIN              USART1
#define USART_MAIN_RCC          RCC_APB2PERIPH_USART1
#define USART_MAIN_BAUDRATE     115200

#define USART_MAIN_TX_PORT      GPIOA
#define USART_MAIN_TX_PIN       GPIO_PINS_9     // USART1_TX
#define USART_MAIN_RX_PORT      GPIOA
#define USART_MAIN_RX_PIN       GPIO_PINS_10    // USART1_RX

// 蓝牙串口
#define USART_BT                USART2
#define USART_BT_RCC            RCC_APB1PERIPH_USART2
#define USART_BT_BAUDRATE       115200

#define USART_BT_TX_PORT        GPIOA
#define USART_BT_TX_PIN         GPIO_PINS_2     // USART2_TX
#define USART_BT_RX_PORT        GPIOA
#define USART_BT_RX_PIN         GPIO_PINS_3     // USART2_RX

/* ==================== GPIO配置 ==================== */
// LED指示灯
#define LED_STATUS_PORT         GPIOC
#define LED_STATUS_PIN          GPIO_PINS_13
#define LED_ERROR_PORT          GPIOC
#define LED_ERROR_PIN           GPIO_PINS_14

// 按键（可选）
#define KEY_USER_PORT           GPIOC
#define KEY_USER_PIN            GPIO_PINS_15

/* ==================== 硬件参数 ==================== */
// 电流采样参数
#define CURRENT_SHUNT_RES       0.001f          // 采样电阻 1mΩ
#define CURRENT_AMP_GAIN        20.0f           // 运放增益
#define CURRENT_VREF            3.3f            // ADC参考电压
#define CURRENT_MAX             60.0f           // 最大电流 60A

// 电压采样参数
#define VBUS_DIV_R1             100000.0f       // 分压电阻R1 100kΩ
#define VBUS_DIV_R2             10000.0f        // 分压电阻R2 10kΩ
#define VBUS_MAX                50.0f           // 最大母线电压 50V

// 温度采样参数（NTC热敏电阻）
#define TEMP_NTC_R0             10000.0f        // 25°C阻值 10kΩ
#define TEMP_NTC_B              3950.0f         // B值
#define TEMP_PULLUP_R           10000.0f        // 上拉电阻 10kΩ

/* ==================== 保护参数 ==================== */
#define VBUS_MAX_LIMIT          52.0f           // 过压保护 52V
#define VBUS_MIN_LIMIT          10.0f           // 欠压保护 10V
#define CURRENT_ABS_MAX         80.0f           // 绝对过流保护 80A
#define TEMP_FET_MAX            85.0f           // MOSFET最高温度 85°C
#define TEMP_MOTOR_MAX          120.0f          // 电机最高温度 120°C

#endif /* __BOARD_CONFIG_H */
