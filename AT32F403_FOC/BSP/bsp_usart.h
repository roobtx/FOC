/**
 ******************************************************************************
 * @file    bsp_usart.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   USART底层驱动接口
 ******************************************************************************
 */

#ifndef __BSP_USART_H
#define __BSP_USART_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ==================== USART初始化 ==================== */
/**
 * @brief  初始化USART1（主串口）
 * @param  baudrate: 波特率
 * @retval 0: 成功, -1: 失败
 */
int bsp_usart1_init(uint32_t baudrate);

/**
 * @brief  初始化USART2（蓝牙串口）
 * @param  baudrate: 波特率
 * @retval 0: 成功, -1: 失败
 */
int bsp_usart2_init(uint32_t baudrate);

/* ==================== 数据发送 ==================== */
/**
 * @brief  发送单个字节（USART1）
 * @param  data: 数据
 * @retval None
 */
void bsp_usart1_send_byte(uint8_t data);

/**
 * @brief  发送字符串（USART1）
 * @param  str: 字符串
 * @retval None
 */
void bsp_usart1_send_string(const char *str);

/**
 * @brief  发送数据（USART1）
 * @param  data: 数据指针
 * @param  len: 长度
 * @retval None
 */
void bsp_usart1_send_data(const uint8_t *data, uint32_t len);

/**
 * @brief  发送单个字节（USART2）
 * @param  data: 数据
 * @retval None
 */
void bsp_usart2_send_byte(uint8_t data);

/* ==================== 数据接收 ==================== */
/**
 * @brief  接收单个字节（USART1，阻塞）
 * @param  None
 * @retval 接收的字节
 */
uint8_t bsp_usart1_receive_byte(void);

/**
 * @brief  检查是否有数据可读（USART1）
 * @param  None
 * @retval true: 有数据, false: 无数据
 */
bool bsp_usart1_data_available(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_USART_H */
