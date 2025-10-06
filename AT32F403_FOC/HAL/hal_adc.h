/**
 ******************************************************************************
 * @file    hal_adc.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   ADC硬件抽象层接口
 ******************************************************************************
 */

#ifndef __HAL_ADC_H
#define __HAL_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/* ==================== ADC通道定义 ==================== */
typedef enum {
    ADC_CH_CURRENT_U = 0,       // U相电流
    ADC_CH_CURRENT_V,           // V相电流
    ADC_CH_CURRENT_W,           // W相电流
    ADC_CH_VBUS,                // 母线电压
    ADC_CH_TEMP_FET,            // MOSFET温度
    ADC_CH_TEMP_MOTOR,          // 电机温度
    ADC_CH_COUNT                // 通道数量
} adc_channel_t;

/* ==================== ADC触发模式 ==================== */
typedef enum {
    ADC_TRIGGER_SOFTWARE = 0,   // 软件触发
    ADC_TRIGGER_TIMER,          // 定时器触发
    ADC_TRIGGER_EXTERNAL        // 外部触发
} adc_trigger_mode_t;

/* ==================== ADC配置结构 ==================== */
typedef struct {
    adc_trigger_mode_t trigger_mode;    // 触发模式
    uint32_t sample_rate;               // 采样率 (Hz)
    bool use_dma;                       // 使用DMA
    bool continuous;                    // 连续转换模式
} adc_config_t;

/* ==================== 电流采样结果 ==================== */
typedef struct {
    float iu;                   // U相电流 (A)
    float iv;                   // V相电流 (A)
    float iw;                   // W相电流 (A)
    float vbus;                 // 母线电压 (V)
} adc_current_t;

/* ==================== ADC偏置校准 ==================== */
typedef struct {
    float offset_u;             // U相偏置
    float offset_v;             // V相偏置
    float offset_w;             // W相偏置
    bool calibrated;            // 校准完成标志
} adc_offset_t;

/* ==================== ADC初始化 ==================== */
/**
 * @brief  初始化ADC
 * @param  config: ADC配置参数
 * @retval HAL状态
 */
hal_status_t hal_adc_init(const adc_config_t *config);

/**
 * @brief  反初始化ADC
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_deinit(void);

/* ==================== ADC校准 ==================== */
/**
 * @brief  校准ADC偏置
 * @note   需要在电机静止、无PWM输出时调用
 * @param  samples: 校准采样次数 (建议1000次)
 * @retval HAL状态
 */
hal_status_t hal_adc_calibrate_offset(uint32_t samples);

/**
 * @brief  获取ADC偏置
 * @param  offset: 偏置结构体指针
 * @retval HAL状态
 */
hal_status_t hal_adc_get_offset(adc_offset_t *offset);

/**
 * @brief  设置ADC偏置
 * @param  offset: 偏置结构体指针
 * @retval HAL状态
 */
hal_status_t hal_adc_set_offset(const adc_offset_t *offset);

/* ==================== ADC数据读取 ==================== */
/**
 * @brief  获取ADC原始值
 * @param  channel: ADC通道
 * @retval ADC原始值 (0-4095)
 */
uint16_t hal_adc_get_raw(adc_channel_t channel);

/**
 * @brief  获取电流采样
 * @param  result: 电流采样结果指针
 * @retval HAL状态
 */
hal_status_t hal_adc_get_currents(adc_current_t *result);

/**
 * @brief  获取单相电流
 * @param  phase: PWM相位
 * @retval 电流值 (A)
 */
float hal_adc_get_current(pwm_phase_t phase);

/**
 * @brief  获取母线电压
 * @param  None
 * @retval 电压值 (V)
 */
float hal_adc_get_vbus(void);

/**
 * @brief  获取MOSFET温度
 * @param  None
 * @retval 温度 (°C)
 */
float hal_adc_get_temp_fet(void);

/**
 * @brief  获取电机温度
 * @param  None
 * @retval 温度 (°C)
 */
float hal_adc_get_temp_motor(void);

/* ==================== ADC转换控制 ==================== */
/**
 * @brief  启动ADC转换
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_start(void);

/**
 * @brief  停止ADC转换
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_stop(void);

/**
 * @brief  软件触发ADC转换
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_trigger(void);

/* ==================== ADC中断回调 ==================== */
/**
 * @brief  注册ADC转换完成回调函数
 * @param  callback: 回调函数指针
 * @retval HAL状态
 */
hal_status_t hal_adc_register_callback(void (*callback)(void));

/**
 * @brief  ADC转换完成回调（弱定义，用户可重载）
 * @param  None
 * @retval None
 */
void hal_adc_conversion_complete_callback(void) WEAK;

/* ==================== ADC DMA ==================== */
/**
 * @brief  使能ADC DMA
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_enable_dma(void);

/**
 * @brief  禁用ADC DMA
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_disable_dma(void);

/**
 * @brief  获取DMA缓冲区指针
 * @param  None
 * @retval DMA缓冲区指针
 */
uint16_t* hal_adc_get_dma_buffer(void);

/* ==================== ADC状态查询 ==================== */
/**
 * @brief  检查ADC是否忙碌
 * @param  None
 * @retval true: 忙碌, false: 空闲
 */
bool hal_adc_is_busy(void);

/**
 * @brief  检查ADC转换是否完成
 * @param  None
 * @retval true: 完成, false: 未完成
 */
bool hal_adc_is_conversion_complete(void);

/* ==================== ADC滤波 ==================== */
/**
 * @brief  设置ADC软件滤波系数
 * @param  channel: ADC通道
 * @param  coeff: 滤波系数 (0.0 - 1.0)
 * @retval HAL状态
 */
hal_status_t hal_adc_set_filter_coeff(adc_channel_t channel, float coeff);

/**
 * @brief  启用ADC滤波
 * @param  channel: ADC通道
 * @param  enable: true启用, false禁用
 * @retval HAL状态
 */
hal_status_t hal_adc_enable_filter(adc_channel_t channel, bool enable);

#ifdef __cplusplus
}
#endif

#endif /* __HAL_ADC_H */
