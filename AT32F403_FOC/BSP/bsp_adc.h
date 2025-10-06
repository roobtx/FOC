/**
 ******************************************************************************
 * @file    bsp_adc.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   ADC底层驱动接口（AT32F403 ADC1 + DMA）
 ******************************************************************************
 */

#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ==================== BSP ADC初始化 ==================== */
/**
 * @brief  初始化ADC
 * @param  None
 * @retval 0: 成功, -1: 失败
 */
int bsp_adc_init(void);

/**
 * @brief  反初始化ADC
 * @param  None
 * @retval 0: 成功
 */
int bsp_adc_deinit(void);

/* ==================== BSP ADC控制 ==================== */
/**
 * @brief  启动ADC转换
 * @param  None
 * @retval None
 */
void bsp_adc_start(void);

/**
 * @brief  停止ADC转换
 * @param  None
 * @retval None
 */
void bsp_adc_stop(void);

/* ==================== BSP ADC数据读取 ==================== */
/**
 * @brief  获取ADC原始值
 * @param  channel: 通道索引 (0-5)
 * @retval ADC原始值 (0-4095)
 */
uint16_t bsp_adc_get_raw(uint8_t channel);

/**
 * @brief  获取DMA缓冲区指针（直接访问）
 * @param  None
 * @retval DMA缓冲区指针
 */
volatile uint16_t* bsp_adc_get_dma_buffer(void);

/* ==================== BSP ADC偏置 ==================== */
/**
 * @brief  设置ADC偏置
 * @param  offset_u: U相偏置（ADC原始值）
 * @param  offset_v: V相偏置（ADC原始值）
 * @param  offset_w: W相偏置（ADC原始值）
 * @retval None
 */
void bsp_adc_set_offset(float offset_u, float offset_v, float offset_w);

/**
 * @brief  获取ADC偏置
 * @param  offset_u: U相偏置输出
 * @param  offset_v: V相偏置输出
 * @param  offset_w: W相偏置输出
 * @retval None
 */
void bsp_adc_get_offset(float *offset_u, float *offset_v, float *offset_w);

/* ==================== BSP ADC回调 ==================== */
/**
 * @brief  注册ADC转换完成回调函数
 * @param  callback: 回调函数指针
 * @retval None
 */
void bsp_adc_register_callback(void (*callback)(void));

/* ==================== BSP ADC状态 ==================== */
/**
 * @brief  检查ADC转换是否完成
 * @param  None
 * @retval true: 完成, false: 未完成
 */
bool bsp_adc_is_conversion_complete(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ADC_H */
