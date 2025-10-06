/**
 ******************************************************************************
 * @file    bsp_usart.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   USART底层驱动实现
 ******************************************************************************
 */

#include "bsp_usart.h"
#include "board_config.h"
#include "at32f403_periph.h"
#include <stdio.h>

/* ==================== USART初始化 ==================== */

/**
 * @brief  初始化USART1（主串口）
 * @param  baudrate: 波特率
 * @retval 0: 成功, -1: 失败
 */
int bsp_usart1_init(uint32_t baudrate)
{
    gpio_init_type gpio_init_struct;
    usart_init_type usart_init_struct;

    // 使能时钟
    crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_USART1_PERIPH_CLOCK, TRUE);

    // 配置GPIO
    // TX引脚：复用推挽输出
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
    gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
    gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
    gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
    gpio_init_struct.gpio_pins = USART_MAIN_TX_PIN;
    gpio_init(USART_MAIN_TX_PORT, &gpio_init_struct);

    // RX引脚：浮空输入
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
    gpio_init_struct.gpio_pull = GPIO_PULL_UP;
    gpio_init_struct.gpio_pins = USART_MAIN_RX_PIN;
    gpio_init(USART_MAIN_RX_PORT, &gpio_init_struct);

    // 配置USART
    usart_default_para_init(&usart_init_struct);
    usart_init_struct.baudrate = baudrate;
    usart_init_struct.data_bit_num = USART_DATA_8BITS;
    usart_init_struct.stop_bit_num = USART_STOP_1_BIT;
    usart_init_struct.parity = USART_PARITY_NONE;
    usart_init_struct.hardware_flow_control = USART_HARDWARE_FLOW_NONE;
    usart_init_struct.over_sample_method = USART_OVER_SAMPLE_16;
    usart_init(USART_MAIN, &usart_init_struct);

    // 使能USART
    usart_transmitter_enable(USART_MAIN, TRUE);
    usart_receiver_enable(USART_MAIN, TRUE);
    usart_enable(USART_MAIN, TRUE);

    return 0;
}

/**
 * @brief  初始化USART2（蓝牙串口）
 * @param  baudrate: 波特率
 * @retval 0: 成功, -1: 失败
 */
int bsp_usart2_init(uint32_t baudrate)
{
    gpio_init_type gpio_init_struct;
    usart_init_type usart_init_struct;

    // 使能时钟
    crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_USART2_PERIPH_CLOCK, TRUE);

    // 配置GPIO
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
    gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
    gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
    gpio_init_struct.gpio_pins = USART_BT_TX_PIN;
    gpio_init(USART_BT_TX_PORT, &gpio_init_struct);

    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
    gpio_init_struct.gpio_pull = GPIO_PULL_UP;
    gpio_init_struct.gpio_pins = USART_BT_RX_PIN;
    gpio_init(USART_BT_RX_PORT, &gpio_init_struct);

    // 配置USART
    usart_default_para_init(&usart_init_struct);
    usart_init_struct.baudrate = baudrate;
    usart_init_struct.data_bit_num = USART_DATA_8BITS;
    usart_init_struct.stop_bit_num = USART_STOP_1_BIT;
    usart_init_struct.parity = USART_PARITY_NONE;
    usart_init_struct.hardware_flow_control = USART_HARDWARE_FLOW_NONE;
    usart_init_struct.over_sample_method = USART_OVER_SAMPLE_16;
    usart_init(USART_BT, &usart_init_struct);

    // 使能USART
    usart_transmitter_enable(USART_BT, TRUE);
    usart_receiver_enable(USART_BT, TRUE);
    usart_enable(USART_BT, TRUE);

    return 0;
}

/* ==================== 数据发送 ==================== */

/**
 * @brief  发送单个字节（USART1）
 * @param  data: 数据
 * @retval None
 */
void bsp_usart1_send_byte(uint8_t data)
{
    // 等待发送完成
    while (usart_flag_get(USART_MAIN, USART_TDBE_FLAG) == RESET);
    usart_data_transmit(USART_MAIN, data);
}

/**
 * @brief  发送字符串（USART1）
 * @param  str: 字符串
 * @retval None
 */
void bsp_usart1_send_string(const char *str)
{
    while (*str) {
        bsp_usart1_send_byte(*str++);
    }
}

/**
 * @brief  发送数据（USART1）
 * @param  data: 数据指针
 * @param  len: 长度
 * @retval None
 */
void bsp_usart1_send_data(const uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) {
        bsp_usart1_send_byte(data[i]);
    }
}

/**
 * @brief  发送单个字节（USART2）
 * @param  data: 数据
 * @retval None
 */
void bsp_usart2_send_byte(uint8_t data)
{
    while (usart_flag_get(USART_BT, USART_TDBE_FLAG) == RESET);
    usart_data_transmit(USART_BT, data);
}

/* ==================== 数据接收 ==================== */

/**
 * @brief  接收单个字节（USART1，阻塞）
 * @param  None
 * @retval 接收的字节
 */
uint8_t bsp_usart1_receive_byte(void)
{
    // 等待接收完成
    while (usart_flag_get(USART_MAIN, USART_RDBF_FLAG) == RESET);
    return (uint8_t)usart_data_receive(USART_MAIN);
}

/**
 * @brief  检查是否有数据可读（USART1）
 * @param  None
 * @retval true: 有数据, false: 无数据
 */
bool bsp_usart1_data_available(void)
{
    return (usart_flag_get(USART_MAIN, USART_RDBF_FLAG) != RESET);
}

/* ==================== printf重定向 ==================== */

/**
 * @brief  重定向fputc到USART1
 * @param  ch: 字符
 * @param  f: 文件指针
 * @retval 字符
 */
int fputc(int ch, FILE *f)
{
    bsp_usart1_send_byte((uint8_t)ch);
    return ch;
}

/**
 * @brief  重定向fgetc到USART1
 * @param  f: 文件指针
 * @retval 字符
 */
int fgetc(FILE *f)
{
    return (int)bsp_usart1_receive_byte();
}
